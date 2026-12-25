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

DEFINE_LOG_CATEGORY_STATIC(LogHarborTour, Log, All);

void FGalleryShowcase::HarborTestTick()
{
	if (S.bRequestExit || S.Step==EGalleryStep::Failed || FScreenshotRequest::IsScreenshotRequested()) return;
	if (!S.Input.IsValid() || !S.Player.IsValid()) { S.Failure(TEXT("Missing harbor input")); return; }
	const int32 At=Frame++;
	if (At==0)
	{
		Shots=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("HarborTour")/
			(FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+FGuid::NewGuid().ToString().Left(8)));
		if (!IFileManager::Get().MakeDirectory(*Shots,true)) { S.Failure(TEXT("Cannot save harbor images")); return; }
		UE_LOG(LogHarborTour,Display,TEXT("HARBOR TOUR BEGIN size=%dx%d lang=%s dir=%s"),
			S.Viewport.X,S.Viewport.Y,bChinese?TEXT("zh"):TEXT("en"),*Shots);
	}
	auto Check=[&](bool bPass,const TCHAR* Title)
	{
		++Assertions;
		if (!bPass && !S.bRequestExit) S.Failure(FString::Printf(TEXT("Harbor step %d: %s"),At,Title));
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
	if (At==90 && Harbor)
	{
#if WITH_EDITOR
		// Editor -game can still be compiling freshly authored materials. This wait
		// belongs to the capture, never to interactive play or the button benchmark.
		FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	}
	if (At==46 || At==61 || At==101 || At==132 || At==226 || At==250)
	{
		TArray<UDreamWidget*> Visible;
		if (Root) UDreamWidget::CollectChildrenWidgets(Root,Visible,true);
		if (Harbor) Harbor->Collect(Visible);
		TSet<UDreamUIFontData_FreeTypeRender*> Fonts;
		for (auto* Item : Visible)
			if (auto* Part=Cast<UDreamText>(Item->GetVisual()))
				if (auto* Font=Cast<UDreamUIFontData_FreeTypeRender>(Part->GetFont())) Fonts.Add(Font);
		for (auto* Font : Fonts) if (Font->GetPendingAsyncGlyphCount()) Font->WaitForAsyncGlyphs();
	}
	if (At==130 && Harbor)
	{
		for (auto& Pin : Harbor->Pins)
		{
			FVector2D Pos=FVector2D::ZeroVector;
			const FVector World=Pin.Button->GetWorldLocation();
			const auto* Canvas=Pin.Button->GetRootCanvas();
			S.Player->ProjectWorldLocationToScreen(World,Pos,false);
			UE_LOG(LogHarborTour,Display,TEXT("HARBOR PIN show=%d anchor=%s root=%s target=%s screen=%s reg=%d draws=%d"),
				Pin.bVisible,*Pin.Anchor->GetComponentLocation().ToString(),*Pin.Root->GetWorldLocation().ToString(),
				*World.ToString(),*Pos.ToString(),Pin.Button->HasRegistered(),Canvas?Canvas->GetCurrentDrawCalls().Num():-1);
		}
	}
	Shot(64,TEXT("Home.png"));
	Tap(66,Pixel(1660,196));
	if (At==81) Check(Page==EGalleryPage::Harbor && Harbor && Harbor->Faces>1000,TEXT("open 3D scene"));
	Shot(145,TEXT("Day.png"));
	auto Pick=[&](int32 Start,int32 I)
	{
		if (At<Start || At>Start+3 || S.bRequestExit) return;
		if (!Harbor || !Harbor->Pins[I].bVisible || !Harbor->Pins[I].Button) { Check(false,TEXT("missing world tag")); return; }
		FVector2D Pos;
		if (!S.Player->ProjectWorldLocationToScreen(Harbor->Pins[I].Button->GetWorldLocation(),Pos,false))
		{
			Check(false,TEXT("unprojectable world label"));
			return;
		}
		Tap(Start,FVector(Pos,0.));
	};
	Pick(146,0);
	if (At==151) Check(!Bay.bLamp,TEXT("toggle lamp through the world canvas"));
	Pick(154,0);
	Pick(161,1);
	Pick(169,2);
	if (At==179) Check(Bay.bLamp && !Bay.bWind && Bay.bSailing,TEXT("three world targets"));
	Tap(181,Pixel(1290,80));
	if (At==263) Check(Bay.bNight && Bay.Dusk>.99,TEXT("change time of day"));
	Shot(265,TEXT("Night.png"));
	Tap(274,Pixel(173,82));
	if (At==289)
	{
		Check(Page==EGalleryPage::Home && !Harbor && S.Camera->GetActorLocation().IsNearlyZero() &&
			S.Camera->GetCameraComponent()->FieldOfView==90.f,TEXT("restore the Gallery camera"));
		if (S.bRequestExit) return;
		S.Input->RetirePointer(Id);
		UE_LOG(LogHarborTour,Display,TEXT("HARBOR TOUR PASS assertions=%d dir=%s"),Assertions,*Shots);
		S.bRequestExit=true;
		S.ExitCountdown=4;
	}
}
