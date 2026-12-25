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
	if (At==46 || At==61 || At==101 || At==132 || At==181 || At==208 || At==226 || At==301)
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
	Tap(667,Pixel(173,82));
	if (At==682)
	{
		Check(Page==EGalleryPage::Home && !Studio && S.Camera->GetActorLocation().IsNearlyZero() &&
			S.Camera->GetCameraComponent()->FieldOfView==90.f,TEXT("restore the Gallery camera"));
		if (S.bRequestExit) return;
		S.Input->RetirePointer(Id);
		UE_LOG(LogStudioTour,Display,TEXT("STUDIO TOUR PASS assertions=%d dir=%s"),Assertions,*Shots);
		S.bRequestExit=true;
		S.ExitCountdown=4;
	}
}
