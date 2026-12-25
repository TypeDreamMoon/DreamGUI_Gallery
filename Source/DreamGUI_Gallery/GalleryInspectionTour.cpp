#include "GalleryShowcase.h"
#include "GallerySession.h"
#include "GalleryInspection.h"
#include "GalleryStudioMesh.h"
#include "Controls/DreamRingMenu.h"
#include "DreamXRPointerComponent.h"

#include "Camera/CameraActor.h"
#include "Core/Components/DreamCanvas.h"
#include "Core/DreamUIFontData_FreeTypeRender.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Camera/CameraComponent.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogLabTour, Log, All);

void FGalleryShowcase::LabTestTick()
{
	if (S.bRequestExit || S.Step==EGalleryStep::Failed || FScreenshotRequest::IsScreenshotRequested()) return;
	if (!S.Input.IsValid() || !S.Player.IsValid()) { S.Failure(TEXT("Missing lab input")); return; }
	if (bLabMovie && Frame>=100 && Frame<900)
	{
		// One output image for every two 60 Hz steps. Hold only stationary
		// gestures so changing a shot's duration cannot replay a click.
		struct FHold { int32 At, Length; };
		constexpr FHold Holds[]={{115,70},{165,60},{264,46},{335,60},{427,34},{645,36},{755,64},{883,30}};
		for (const auto& Mark : Holds)
		{
			if (Mark.At!=Frame) continue;
			if (HoldFrames<Mark.Length)
			{
				if (HoldFrames%2==0 && HoldFrames+1<Mark.Length)
					FScreenshotRequest::RequestScreenshot(Shots/FString::Printf(TEXT("Lab-%04d.png"),ReelFrames++),false,false);
				++HoldFrames;
				return;
			}
			HoldFrames=0;
			break;
		}
		if (Frame%2==0)
			FScreenshotRequest::RequestScreenshot(Shots/FString::Printf(TEXT("Lab-%04d.png"),ReelFrames++),false,false);
	}
	const int32 At=Frame++;
	if (At==0)
	{
		Shots=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("LabTour")/
			(FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+FGuid::NewGuid().ToString().Left(8)));
		if (!IFileManager::Get().MakeDirectory(*Shots,true)) { S.Failure(TEXT("Cannot save lab images")); return; }
		UE_LOG(LogLabTour,Display,TEXT("LAB TOUR BEGIN size=%dx%d lang=%s dir=%s"),
			S.Viewport.X,S.Viewport.Y,bChinese?TEXT("zh"):TEXT("en"),*Shots);
	}
	auto Check=[&](bool bPass,const TCHAR* Title)
	{
		++Assertions;
		if (!bPass && !S.bRequestExit) S.Failure(FString::Printf(TEXT("Lab step %d: %s"),At,Title));
	};
	auto Pixel=[&](double X,double Y)
	{
		const double K=GalleryLayout::Fit(S.Viewport);
		return FVector(S.Viewport.X*.5+(X-960.)*K,S.Viewport.Y*.5+(Y-540.)*K,0.);
	};
	constexpr int32 Id=7367;
	auto Tap=[&](int32 Start,FVector P)
	{
		if (At==Start) S.Input->MovePointer(Id,P);
		if (At==Start+1 || At==Start+2) S.Input->QueuePointerButton(Id,P,At==Start+1,EDreamUIMouseButtonType::Left,false);
		if (At==Start+3) S.Input->MovePointer(Id,FVector(-500.,-500.,0.));
	};
	auto Shot=[&](int32 Start,const TCHAR* Name)
	{
		const int32 When=bLabMovie && Start>=100 && Start<900 && Start%2==0 ? Start+1:Start;
		if (At==When && !S.bRequestExit) FScreenshotRequest::RequestScreenshot(Shots/Name,false,false);
	};
	if (At==90 && Studio)
	{
#if WITH_EDITOR
		// Editor -game can still be compiling freshly authored materials. This wait
		// belongs to the capture, never to interactive play or the button benchmark.
		FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	}
	if (At%48==24 || At==111 || At==154 || At==422 || At==594 || At==621)
	{
		TArray<UDreamWidget*> Visible;
		if (Root) UDreamWidget::CollectChildrenWidgets(Root,Visible,true);
		if (Studio) Studio->Collect(Visible);
		if (Inspection) Inspection->Collect(Visible);
		TSet<UDreamUIFontData_FreeTypeRender*> Fonts;
		for (auto* Item : Visible)
			if (auto* Part=Cast<UDreamText>(Item->GetVisual()))
				if (auto* Font=Cast<UDreamUIFontData_FreeTypeRender>(Part->GetFont())) Fonts.Add(Font);
		for (auto* Font : Fonts) if (Font->GetPendingAsyncGlyphCount()) Font->WaitForAsyncGlyphs();
	}
	using E=FGalleryStudioScene;
	auto Project=[&](FVector Target)
	{
		FVector2D Pos;
		if (!S.Player->ProjectWorldLocationToScreen(Target,Pos,false)) { Check(false,TEXT("projection")); return FVector(-1,-1,0); }
		return FVector(Pos,0.);
	};
	auto ClickObject=[&](int32 When,int32 Part,FVector Local,bool bTouch)
	{
		if (At<When || At>When+3 || !Studio) return;
		const FVector Target=Project(Studio->PartPose(Part).TransformPosition(Local));
		if (!bTouch) Tap(When,Target);
		else
		{
			if (At==When) S.Input->MovePointer(7368,Target);
			if (At==When+1 || At==When+2) S.Input->QueuePointerButton(7368,Target,At==When+1,EDreamUIMouseButtonType::Left,true);
			if (At==When+3) S.Input->RetirePointer(7368);
		}
	};
	auto HitControl=[&](int32 When, UDreamWidget* Widget)
	{
		if (At<When || At>When+3) return;
		if (!IsValid(Widget) || !Widget->GetRootCanvas() || Widget->GetRootCanvas()->GetCurrentDrawCalls().IsEmpty())
		{
			Check(false,TEXT("visible control"));
			return;
		}
		Tap(When,Project(Widget->GetWorldLocation()));
	};
	auto Sector=[&](int32 I)
	{
		const double A=FMath::DegreesToRadians(Inspection->Wheel->GetItemMidAngle(I));
		return Inspection->Wheel->GetWorldTransform().TransformPosition({0.,89.*FMath::Sin(A),89.*FMath::Cos(A)});
	};
	auto Pick=[&](int32 Start,int32 Index)
	{
		if (At>=Start && At<=Start+3 && Inspection) Tap(Start,Project(Sector(Index)));
	};
	Shot(56,TEXT("Home.png"));
	Tap(63,Pixel(617,194));
	if (At==87)
	{
		Check(Studio && Inspection && Inspection->Wheel && Car.bLab && Car.Color==1,TEXT("interactive entrance"));
		if (!Studio || !Inspection) return;
		for (int32 I=0; I<E::PartCount; ++I) Check(Studio->Parts[I].Picker.Num()>0,TEXT("snapshot for each moving part"));
	}
	if (At>=90 && At<843 && (!Studio || !Inspection || !Inspection->Wheel)) { Check(false,TEXT("lab lifetime")); return; }
	Shot(115,TEXT("Lab.png"));
	ClickObject(123,E::Bonnet,{-160.,0.,62.},false);
	if (At==137)
	{
		Check(Inspection->bOpen && Inspection->Contact.Part==E::Bonnet && Inspection->Phase>.24 && Inspection->Phase<1.,
			TEXT("open at the picked bonnet triangle"));
	}
	Shot(134,TEXT("Reveal.png"));
	if (At==150)
	{
		Check(Inspection->Phase>=.999 && Inspection->Radial.Root->GetRaycastableInHierarchy(),TEXT("select only after reveal"));
		S.Input->MovePointer(Id,Project(Sector(2)));
	}
	if (At==161) Check(Inspection->Wheel->GetHighlightedIndex()==2,TEXT("hover the blue wedge"));
	Shot(165,TEXT("Wheel.png"));
	Pick(170,2);
	if (At==181) Check(Inspection->bSelecting && !Inspection->bOpen && Inspection->Phase>0.,TEXT("keep last choice while closing"));
	Shot(184,TEXT("Closing.png"));
	if (At==199) Check(Car.bWave && Car.WaveOrigin.X<-140. && Car.Color==2,TEXT("launch a surface-local wave"));
	Shot(204,TEXT("FrontWave.png"));
	Shot(225,TEXT("FrontSpread.png"));
	if (At==259) Check(!Car.bWave && !Inspection->bOpen && Car.Color==2,TEXT("finish the blue coat"));
	Shot(264,TEXT("Blue.png"));

	if (At==270) S.Input->MovePointer(Id,Pixel(1295,534));
	if (At==271) S.Input->QueuePointerButton(Id,Pixel(1295,534),true,EDreamUIMouseButtonType::Left,false);
	if (At>=272 && At<=287) S.Input->MovePointer(Id,Pixel(1295.-(At-271)*21.5,534.+(At-271)*7.));
	if (At==288) S.Input->QueuePointerButton(Id,Pixel(951,646),false,EDreamUIMouseButtonType::Left,false);
	if (At==299) Check(!Inspection->bOpen && FMath::IsNearlyEqual(Car.Angle,132.,5.),TEXT("drag orbits without opening the ring"));
	Shot(300,TEXT("Rear.png"));
	ClickObject(304,E::Chassis,{224.,56.,49.},true);
	if (At==333) Check(Inspection->bOpen && Inspection->Contact.Hit.LocalPoint.X>180.,TEXT("touch from the rear"));
	Shot(335,TEXT("RearWheel.png"));
	Pick(340,3);
	if (At==378) Check(Car.Color==3 && Car.bWave && Car.WaveOrigin.X>180.,TEXT("wave reverses direction"));
	Shot(381,TEXT("RearWave.png"));
	Shot(427,TEXT("Jade.png"));
	Tap(433,Pixel(1496,69));
	if (At==444) Check(Inspection && Car.bLab && Car.Angle==41.,TEXT("reset stays in inspection mode"));

	// Use the plugin's tracked component with a supplied pose, including its
	// actual button queue, rather than calling the menu's selection callback.
	auto XR=[&](int32 Start,FVector Point)
	{
		if (At<Start || At>Start+9) return;
		if (!Inspection->AimOverride.IsValid() || !Inspection->Pointers[1].IsValid())
		{
			Check(false,TEXT("controller pose unavailable"));
			return;
		}
		Inspection->AimOverride->SetWorldLocationAndRotation(Studio->Viewer,(Point-Studio->Viewer).Rotation());
		if (At==Start+5 || At==Start+8)
			Check(Inspection->TriggerXR(1,At==Start+5),TEXT("trigger edge accepted"));
	};
	if (At>=451 && At<=460)
		XR(451,Studio->PartPose(E::Bonnet).TransformPosition({-149.,0.,64.}));
	if (At==486) Check(Inspection->bOpen,TEXT("controller opened a world menu"));
	if (At>=491 && At<=500) XR(491,Sector(4));
	if (At==528) Check(Car.Color==4 && Car.bWave,TEXT("controller selected pearl"));
	if (At==531) Inspection->AimOverride->SetWorldRotation(FVector::UpVector.Rotation());
	if (Inspection)
	{
		HitControl(571,Inspection->Actions[0]);
		HitControl(581,Inspection->Actions[1]);
	}
	if (At==639) Check(!Car.bLights && Car.Open>.99,TEXT("direct lamps and doors"));
	Shot(645,TEXT("Doors.png"));
	if (Inspection) HitControl(649,Inspection->Actions[2]);
	Shot(674,TEXT("Separating.png"));
	if (At==726)
	{
		Check(Car.bExplode && Car.Separation>.999,TEXT("separate all components"));
		Check(Studio->PartPose(E::FrontR).GetLocation().Y>82.,TEXT("right front wheel travels out"));
		Check(Studio->PartPose(E::Wing).GetLocation().Z>96.,TEXT("wing lifts"));
	}
	if (Inspection) HitControl(732,Inspection->TagTarget[2]);
	if (At==745) Check(Inspection->Selected==E::FrontR,TEXT("wheel specification"));
	Shot(755,TEXT("Exploded.png"));
	if (Inspection) HitControl(760,Inspection->Actions[2]);
	if (At==840) Check(!Car.bExplode && Car.Separation<.001 && Studio->PartPose(E::FrontR).GetLocation().IsNearlyZero(),
		TEXT("return to rest pose"));
	Tap(845,Pixel(1331,70));
	if (At==859) Check(Studio && !Inspection && !Car.bLab && Studio->Paint.Root.IsValid() && Car.Color==4,
		TEXT("preserve choice in the original showroom"));
	Shot(883,TEXT("Showroom.png"));
	Tap(889,Pixel(851,79));
	if (At==901) Check(Inspection && Car.bLab && Car.Color==4,TEXT("return from the showroom"));
	// A window occludes the paint behind it. Never accept the next paintable
	// triangle when the nearest visible material is glass.
	if (At==904 && Studio)
	{
		E::FContact Found;
		const FVector Pane=Studio->PartPose(E::Chassis).TransformPosition(GalleryStudio::Roof(-40.,0.));
		Check(Studio->Trace(Studio->Viewer,Pane-Studio->Viewer,Found) && !Found.IsPaint() && Found.Hit.Tag==GalleryStudio::Glass,
			TEXT("windshield shields the bodywork"));
	}
	ClickObject(909,E::Chassis,GalleryStudio::Roof(-40.,0.),false);
	if (At==919) Check(Inspection && !Inspection->bOpen && !Car.bWave,TEXT("window does not open the menu"));
	ClickObject(926,E::FrontR,{-143.,97.,35.},false);
	if (At==940) Check(!Inspection->bOpen && Car.bBronze,TEXT("select a physical wheel"));
	ClickObject(946,E::Bonnet,{-158.,0.,62.},true);
	if (At==974) Check(Inspection && Inspection->bOpen,TEXT("touch opens another wheel"));
	if (Inspection) HitControl(980,Inspection->Hub);
	if (At==1010) Check(Inspection && !Inspection->bOpen && Inspection->Phase<=0. && !Car.bWave && Car.Color==4,
		TEXT("centre cancels without changing paint"));
	if (At==1015) SaveStudioPhoto();
	if (At==1042) Check(Studio && Studio->bSaved && !Car.bPhoto && Inspection && Inspection->Wheel,TEXT("save clean photo and restore controls"));
	Tap(1054,Pixel(108,74));
	if (At==1073)
	{
		Check(Page==EGalleryPage::Home && !Inspection && !Studio && !SceneSmoothing,TEXT("release all world roots"));
		if (S.bRequestExit) return;
		if (bLabMovie)
		{
			Check(ReelFrames==600,TEXT("twenty second inspection clip"));
			if (S.bRequestExit) return;
			UE_LOG(LogLabTour,Display,TEXT("LAB REEL frames=%d rate=30"),ReelFrames);
		}
		S.Input->RetirePointer(Id);
		UE_LOG(LogLabTour,Display,TEXT("LAB TOUR PASS assertions=%d dir=%s"),Assertions,*Shots);
		S.bRequestExit=true;
		S.ExitCountdown=4;
	}
}
