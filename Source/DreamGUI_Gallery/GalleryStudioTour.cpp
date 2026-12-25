#include "GalleryShowcase.h"
#include "GallerySession.h"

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

DEFINE_LOG_CATEGORY_STATIC(LogStudioTour, Log, All);

void FGalleryShowcase::StudioTestTick()
{
	if (S.bRequestExit || S.Step==EGalleryStep::Failed || FScreenshotRequest::IsScreenshotRequested()) return;
	if (!S.Input.IsValid() || !S.Player.IsValid()) { S.Failure(TEXT("Missing studio input")); return; }
	if (bReel && Frame==1006 && ReelFrames<600)
	{
		FScreenshotRequest::RequestScreenshot(Shots/FString::Printf(TEXT("Car-%04d.png"),ReelFrames++),false,false);
		return;
	}
	const int32 At=Frame++;
	if (At==0)
	{
		Shots=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("StudioTour")/
			(FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+FGuid::NewGuid().ToString().Left(8)));
		if (!IFileManager::Get().MakeDirectory(*Shots,true)) { S.Failure(TEXT("Cannot save studio images")); return; }
		UE_LOG(LogStudioTour,Display,TEXT("STUDIO TOUR BEGIN size=%dx%d lang=%s dir=%s"),
			S.Viewport.X,S.Viewport.Y,bChinese?TEXT("zh"):TEXT("en"),*Shots);
	}
	auto Check=[&](bool bPass,const TCHAR* Title)
	{
		++Assertions;
		if (!bPass && !S.bRequestExit) S.Failure(FString::Printf(TEXT("Studio step %d: %s"),At,Title));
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
		if (At==Start && !S.bRequestExit) FScreenshotRequest::RequestScreenshot(Shots/Name,false,false);
	};
	if (At==90 && Studio)
	{
#if WITH_EDITOR
		// Editor -game can still be compiling freshly authored materials. This wait
		// belongs to the capture, never to interactive play or the button benchmark.
		FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	}
	if (At==46 || At==61 || At==101 || At==132 || At==181 || At==208 || At==226 || At==301 || At==820 || At==862 || At==923 || At==942)
	{
		TArray<UDreamWidget*> Visible;
		if (Root) UDreamWidget::CollectChildrenWidgets(Root,Visible,true);
		if (Studio) Studio->Collect(Visible);
		TSet<UDreamUIFontData_FreeTypeRender*> Fonts;
		for (auto* Item : Visible)
			if (auto* Part=Cast<UDreamText>(Item->GetVisual()))
				if (auto* Font=Cast<UDreamUIFontData_FreeTypeRender>(Part->GetFont())) Fonts.Add(Font);
		for (auto* Font : Fonts) if (Font->GetPendingAsyncGlyphCount()) Font->WaitForAsyncGlyphs();
	}
	auto Press=[&](int32 When,UDreamWidget* Widget)
	{
		if (At<When || At>When+3) return;
		FVector2D Location;
		const auto* Canvas=IsValid(Widget) ? Widget->GetRootCanvas() : nullptr;
		if (!Canvas || Canvas->GetActualRenderMode()!=EDreamRenderMode::WorldSpace_DreamUI ||
			Canvas->GetCurrentDrawCalls().IsEmpty() ||
			!S.Player->ProjectWorldLocationToScreen(Widget->GetWorldLocation(),Location,false))
		{
			Check(false,TEXT("missing world-space control"));
			return;
		}
		Tap(When,FVector(Location,0.));
	};
	Shot(64,TEXT("Home.png"));
	Tap(66,Pixel(620,196));
	if (At==81) Check(Page==EGalleryPage::Studio && Studio && Studio->Triangles>10000,TEXT("open the showroom"));
	Shot(145,TEXT("Orange.png"));
	if (Studio) Press(154,Studio->Swatches[2]);
	if (At==172) Check(Car.Color==2,TEXT("apply blue paint"));
	Shot(192,TEXT("Blue.png"));
	if (Studio)
	{
		Press(196,Studio->Finish[1]);
		Press(221,Studio->Wheels);
		Press(229,Studio->Lights);
		Press(237,Studio->DoorSwitch);
		Press(321,Studio->DoorSwitch);
		Press(336,Studio->Lights);
		Press(344,Studio->Finish[0]);
		Press(355,Studio->Angles[0]);
		Press(431,Studio->Angles[1]);
		Press(512,Studio->Angles[2]);
		Press(598,Studio->Spin);
		Press(652,Studio->Spin);
	}
	if (At==207) Check(Car.bSatin,TEXT("switch to satin"));
	Shot(215,TEXT("Satin.png"));
	if (At==304)
	{
		Check(Car.bDoors && Car.Open>.99,TEXT("open both doors"));
		Check(!Car.bLights && Car.bBronze && Car.bSatin,TEXT("independent wheel and lamp choices"));
	}
	Shot(312,TEXT("Doors.png"));
	if (At==423) Check(FMath::Abs(Car.Angle)<.18 && Car.Open<.01 && Car.bLights,TEXT("face front with doors closed"));
	Shot(425,TEXT("Front.png"));
	if (At==504) Check(FMath::Abs(Car.Angle-90.)<.18,TEXT("side preset"));
	Shot(505,TEXT("Side.png"));
	if (At==591) Check(FMath::Abs(Car.Angle-180.)<.18,TEXT("rear preset"));
	Shot(592,TEXT("Rear.png"));
	if (At==642) Check(Car.bSpin && Car.Angle>185.,TEXT("turntable advances"));
	if (At==660) Check(!Car.bSpin,TEXT("stop rotation"));
	// Choose every finish through projected world hits. No synthetic state writes.
	for (int32 J=0; J<8; ++J)
	{
		const int32 First=669+J*14;
		if (Studio) Press(First,Studio->Swatches[J]);
		if (At==First+9) Check(Car.Color==J && Car.PaintColor()==GalleryStudio::Finishes[J].Color,
			TEXT("all paint chips"));
	}
	auto Drag=[&](int32 First,FVector A,FVector B,bool bTouch)
	{
		const int32 TestId=bTouch ? 7368 : Id;
		if (At==First) S.Input->MovePointer(TestId,A);
		if (At==First+1) S.Input->QueuePointerButton(TestId,A,true,EDreamUIMouseButtonType::Left,bTouch);
		if (At>=First+2 && At<=First+14) S.Input->MovePointer(TestId,FMath::Lerp(A,B,(At-First-1)/13.));
		if (At==First+15) S.Input->QueuePointerButton(TestId,B,false,EDreamUIMouseButtonType::Left,bTouch);
		if (At==First+17 && bTouch) S.Input->RetirePointer(TestId);
	};
	if (At>=786 && At<=804 && Studio && Studio->HueBar)
	{
		FVector2D A,B;
		const auto& M=Studio->HueBar->GetWorldTransform();
		if (!S.Player->ProjectWorldLocationToScreen(M.TransformPosition({0,-113.,0}),A,false) ||
			!S.Player->ProjectWorldLocationToScreen(M.TransformPosition({0,116.,0}),B,false))
		{
			Check(false,TEXT("project colour strip"));
			return;
		}
		Drag(786,FVector(A,0.),FVector(B,0.),false);
	}
	if (At==809)
	{
		UE_LOG(LogStudioTour,Display,TEXT("STUDIO PICK hue=%.3f color=%s angle=%.2f"),Car.Hue,*Car.PaintColor().ToHex(),Car.Angle);
		Check(Car.Color==INDEX_NONE && FMath::Abs(Car.Hue-.887)<.026,TEXT("drag colour picker on the tilted panel"));
		Check(Car.Angle>184. && Car.Angle<205.,TEXT("paint drag does not rotate the vehicle"));
	}
	Drag(812,Pixel(385,548),Pixel(947,672),true);
	if (At==840)
	{
		UE_LOG(LogStudioTour,Display,TEXT("STUDIO ORBIT yaw=%.2f pitch=%.2f"),Car.Angle,Car.Elevation);
		Check(Car.Angle<85. && Car.Elevation>12.,TEXT("touch drag rotates the car and lifts the camera"));
	}
	Shot(871,TEXT("Custom.png"));
	Tap(875,Pixel(1083,77));
	if (At==898) Check(Studio && Studio->bSaved && !Car.bPhoto && Studio->Paint.Root.IsValid(),
		TEXT("export a clean car image and restore the console"));
	Tap(901,Pixel(1289,74));
	if (At==914) Check(Studio && bInspect && InspectedNodes>50,TEXT("inspect world control trees"));
	if (Studio && At==916)
	{
		FVector2D P;
		if (S.Player->ProjectWorldLocationToScreen(Studio->Swatches[4]->GetWorldLocation(),P,false))
			S.Input->MovePointer(Id,FVector(P,0.));
	}
	if (At==934) Check(InfoRight && InfoRight->GetText().ToString().Contains(TEXT("WORLD")),TEXT("world inspector hit"));
	Shot(949,TEXT("Inspect.png"));
	Tap(951,Pixel(1289,74));
	Tap(962,Pixel(173,82));
	if (At==972) Check(Page==EGalleryPage::Home && !Studio && !SceneSmoothing,TEXT("detach the 3D view"));
	if (At==975) S.Owner.ShowExhibit(EGalleryPage::Studio);
	if (At==987) Check(Studio && Car.Color==INDEX_NONE && Car.bBronze && Car.Elevation>12.,TEXT("restore the custom configuration"));
	Tap(990,Pixel(1611,82));
	if (At==1002) Check(Car.Color==0 && !Car.bBronze && !Car.bDoors && Car.Angle==41.,TEXT("restore showroom defaults"));
	if (bReel && At==1006) S.Owner.ShowExhibit(EGalleryPage::Home);
	else if (!bReel) Tap(1006,Pixel(173,82));
	if (At==1021)
	{
		Check(Page==EGalleryPage::Home && !Studio && S.Camera->GetActorLocation().IsNearlyZero() &&
			S.Camera->GetCameraComponent()->FieldOfView==90.f,TEXT("restore the Gallery camera"));
		if (S.bRequestExit) return;
		if (bReel)
		{
			Check(ReelFrames==600,TEXT("record a complete studio orbit"));
			if (S.bRequestExit) return;
			UE_LOG(LogStudioTour,Display,TEXT("STUDIO REEL frames=%d rate=30"),ReelFrames);
		}
		S.Input->RetirePointer(Id);
		UE_LOG(LogStudioTour,Display,TEXT("STUDIO TOUR PASS assertions=%d dir=%s"),Assertions,*Shots);
		S.bRequestExit=true;
		S.ExitCountdown=4;
	}
}

// A deterministic 20-second product orbit for the optional capture. Reuse the
// actual turntable, material instances and door hinges. No viewport capture or
// scripted animation runs during ordinary play.
void FGalleryShowcase::StudioReel()
{
	const int32 N=ReelFrames;
	auto Ease=[](double X){return FMath::SmoothStep(0.,1.,X);};
	Car.bSpin=false;
	Car.bDoors=N>=108 && N<165;
	Car.bSatin=N>=72 && N<108;
	Car.bBronze=N>=128 && N<349;
	Car.bLights=N<77 || N>=99;
	if (N<210)
	{
		Car.Color=N<38 ? 0 : N<89 ? 2 : N<132 ? 3 : 4;
		Car.Angle=Car.TargetAngle=41.+17.*Ease(N/84.)-36.*Ease((N-113.)/90.);
		Car.Elevation=8.2+3.5*Ease(N/92.)-4.3*Ease((N-108.)/93.);
	}
	else
	{
		if (!Car.bPhoto) { Car.bPhoto=true; bRebuild=true; }
		const double T=Ease((N-210.)/363.);
		Car.Color=N<333?2:N<458?1:N<533?6:0;
		Car.Angle=Car.TargetAngle=41.+360.*T;
		Car.Elevation=7.+5.1*FMath::Square(FMath::Sin(T*UE_TWO_PI));
		Car.Range=Car.TargetRange=814.-69.*FMath::Square(FMath::Sin(T*UE_PI));
	}
}
