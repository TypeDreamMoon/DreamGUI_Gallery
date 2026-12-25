#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Algo/Count.h"
#include "Controls/DreamSlider.h"
#include "Controls/DreamTextInput.h"
#include "Core/DreamUIFontData_FreeTypeRender.h"
#include "Event/DreamUIInputUser.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Extensions/DreamWorldBatch.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Interaction/UITextInput.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogExhibitTour, Log, All);

void FGalleryShowcase::TestTick()
{
	if (S.bRequestExit || S.Step == EGalleryStep::Failed || FScreenshotRequest::IsScreenshotRequested()) return;
	if (!S.Input.IsValid() || !S.Player.IsValid()) { S.Failure(TEXT("Exhibit input is missing")); return; }
	if (Frame == 0)
	{
		Shots = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("ExhibitTour") /
			(FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT("-") + FGuid::NewGuid().ToString().Left(8)));
		if (!IFileManager::Get().MakeDirectory(*Shots, true)) { S.Failure(TEXT("Exhibit output unavailable")); return; }
		UE_LOG(LogExhibitTour, Display, TEXT("EXHIBIT TOUR BEGIN size=%dx%d lang=%s dir=%s"),
			S.Viewport.X, S.Viewport.Y, bChinese ? TEXT("zh") : TEXT("en"), *Shots);
	}

	if (bReel)
	{
		// Capture only the launcher and its five new exhibits. No timed benchmark
		// or inspector reading is included. Do not issue the same gesture twice
		// while holding a shot. The scene's 30 Hz simulation keeps advancing.
		struct FClip { int32 Begin, End, Duration; };
		constexpr FClip Clips[] = {
			{39,39,90}, {140,249,120}, {309,368,90}, {386,429,90}, {468,523,90}, {565,671,120}
		};
		for (const FClip& Clip : Clips)
		{
			if (Frame < Clip.Begin || Frame > Clip.End) continue;
			FScreenshotRequest::RequestScreenshot(Shots / FString::Printf(TEXT("Scene-%04d.png"), ReelFrames++), false, false);
			if (Frame == Clip.End && HoldFrames++ < Clip.Duration - (Clip.End - Clip.Begin + 1)) return;
			HoldFrames = 0;
			break;
		}
	}
	const int32 At = Frame++;
	constexpr int32 Pointer = 7367;
	const double K = GalleryLayout::Fit(S.Viewport);
	auto Pixel = [&](double X, double Y)
	{
		return FVector(S.Viewport.X*.5 + (X-960)*K, S.Viewport.Y*.5 + (Y-540)*K, 0.);
	};
	auto Action = [&](int32 First, FVector Position, FVector End, bool bDrag)
	{
		const int32 N = At - First;
		const int32 Up = bDrag ? 9 : 2;
		if (N == 0) S.Input->MovePointer(Pointer, Position);
		else if (N == 1) S.Input->QueuePointerButton(Pointer, Position, true, EDreamUIMouseButtonType::Left, false);
		else if (N >= 2 && N < Up) S.Input->MovePointer(Pointer, FMath::Lerp(Position, End, (N-1)/7.));
		else if (N == Up) S.Input->QueuePointerButton(Pointer, End, false, EDreamUIMouseButtonType::Left, false);
		else if (N == Up+1) S.Input->MovePointer(Pointer, FVector(-500., -500., 0.));
	};
	auto Tap = [&](int32 First, double X, double Y)
	{
		if (At >= First && At <= First+3) Action(First, Pixel(X,Y), Pixel(X,Y), false);
	};
	auto Drag = [&](int32 First, double X, double Y, double X2, double Y2)
	{
		if (At >= First && At <= First+10) Action(First, Pixel(X,Y), Pixel(X2,Y2), true);
	};
	auto Check = [&](bool bCondition, const TCHAR* Label)
	{
		++Assertions;
		if (!bCondition && !S.bRequestExit)
			S.Failure(FString::Printf(TEXT("Exhibit step %d on page %d: %s"), At, int32(Page), Label));
	};
	auto Capture = [&](int32 When, const TCHAR* File)
	{
		// An uncapped tour can advance dozens of frames before the first CJK
		// raster jobs complete. Drain only the fonts in the visible test scene,
		// leaving frames for layout, atlas upload and the render thread.
		if (At == When - 8 || At == When - 4 || (bReel && When == 38 &&
			(At == 137 || At == 302 || At == 381 || At == 464 || At == 561)))
		{
			TArray<UDreamWidget*> Visible;
			UDreamWidget::CollectChildrenWidgets(Root ? Root : S.Owner.Overlay.Get(), Visible, true);
			if (WorldDisplay.IsValid()) UDreamWidget::CollectChildrenWidgets(WorldDisplay.Get(), Visible, true);
			TSet<UDreamUIFontData_FreeTypeRender*> Fonts;
			for (auto* Widget : Visible)
				if (auto* TextPart = Cast<UDreamText>(Widget->GetVisual()))
					if (auto* Font = Cast<UDreamUIFontData_FreeTypeRender>(TextPart->GetFont())) Fonts.Add(Font);
			for (auto* Font : Fonts)
				if (Font->GetPendingAsyncGlyphCount()) Font->WaitForAsyncGlyphs();
		}
		if (At == When && !S.bRequestExit) FScreenshotRequest::RequestScreenshot(Shots / File, false, false);
	};

	if (At == 25) Check(Page == EGalleryPage::Home && Root && S.Tiles.IsEmpty(), TEXT("initial menu"));
	Capture(38, TEXT("00-Gallery.png"));
	Tap(43, 1556, 60);
	if (At == 51) Check(bHelp, TEXT("open guide"));
	Capture(72, TEXT("00-Guide.png"));
	Tap(74, 1556, 60);
	Tap(84, 1750, 58);
	if (At == 91) Check(!bHelp && HanFont.IsValid(), TEXT("language available"));
	Capture(117, TEXT("00-Alternate.png"));
	Tap(120, 1750, 58);
	Tap(130, 950, 410);
	if (At == 140) Check(Page == EGalleryPage::Flight && Faders[0] && Faders[1] && Gauge && Switch, TEXT("native flight controls"));
	Drag(145, 1620, 402, 1772, 402);
	if (At == 160) Check(Flight.Power > .84f, TEXT("native throttle"));
	Tap(166, 1785, 634);
	if (At == 173) Check(!Flight.bStars, TEXT("switch trails off"));
	Tap(178, 1785, 634);
	Tap(186, 1574, 781);
	if (At == 194) Check(Flight.Hull == 1 && Flight.bStars, TEXT("paint and trails"));
	Tap(199, 1550, 889);
	if (At == 209) Check(Flight.Launches == 1 && Flight.Boost > .8, TEXT("ignite"));
	Capture(250, TEXT("02-Flight.png"));
	Tap(254, 582, 58);
	if (At == 261) Check(Page == EGalleryPage::Home && !Faders[0], TEXT("return without retained controls"));
	Tap(266, 944, 394);
	if (At == 275) Check(Flight.Launches == 1 && Flight.Power > .84f && Flight.Hull == 1, TEXT("restore flight state"));
	Tap(281, 1181, 60);
	if (At == 290) Check(Flight.Hull == 0 && Flight.Launches == 0 && FMath::IsNearlyEqual(Flight.Power, .66f), TEXT("reset this scene"));
	Tap(296, 1548, 60);
	if (At == 304) Check(Page == EGalleryPage::Motion, TEXT("next scene"));
	Tap(310, 1656, 450);
	Tap(318, 1711, 613);
	Drag(328, 328, 517, 722, 447);
	if (At == 344) Check(Motion.Curve == 3 && Motion.Rate == 2 && !Motion.bPlaying && FMath::Abs(Motion.Progress-.54) < .025, TEXT("scrub an easing curve"));
	Tap(349, 1452, 885);
	if (At == 357) Check(Motion.bPlaying, TEXT("resume playback"));
	Capture(369, TEXT("03-Motion.png"));
	Tap(373, 1547, 60);
	if (At == 383) Check(Page == EGalleryPage::Signals && Batch && Batch->GetBatchStats().ItemCount == 2053, TEXT("world batch"));
	if (At >= 392 && At <= 395 && Beacons[1])
	{
		FVector2D Target;
		if (S.Player->ProjectWorldLocationToScreen(Beacons[1]->GetWorldLocation(), Target, false))
			Action(392, FVector(Target,0), FVector(Target,0), false);
	}
	if (At == 401) Check(Signals.Focus == 1, TEXT("projected world hit"));
	Tap(405, 1575, 880);
	if (At == 414)
	{
		FDreamWorldBatchItem Current, Other;
		const bool bRead = Batch && Batch->GetItem(2, Current) && Batch->GetItem(3, Other);
		UE_LOG(LogExhibitTour, Display, TEXT("EXHIBIT CHARGE pulses=%d target=%.9f neighbour=%.9f"), Signals.Pings, Current.Progress, Other.Progress);
		Check(Signals.Pings == 1 && bRead && FMath::IsNearlyEqual(Current.Progress, .98f, .00001f)
			&& FMath::IsNearlyEqual(Other.Progress, .36f, .00001f),
			TEXT("update only the selected charge"));
	}
	Capture(430, TEXT("04-Signals.png"));
	Tap(435, 1430, 644);
	Tap(443, 1690, 638);
	if (At == 452) Check(!Signals.bTilt && !Signals.bLive, TEXT("front view and freeze"));
	Tap(456, 1548, 60);
	if (At == 463) Check(Page == EGalleryPage::Type && Field && !WorldDisplay.IsValid(), TEXT("open type studio and retire world root"));
	Tap(472, 1457, 354);
	if (At == 482)
	{
		auto* Edit = Cast<UUITextInput>(S.Input->GetTextTarget());
		Check(Edit && Edit->IsTextInputActive(), TEXT("keyboard focus"));
		if (Edit && Field)
		{
			Field->SetText(FString());
			Edit->HandleCharacterInputString(TEXT("LUMEN"));
		}
	}
	if (At == 489) Check(Print.Headline == TEXT("LUMEN"), TEXT("real character path"));
	Tap(496, 1724, 777);
	Drag(506, 1480, 500, 1655, 500);
	if (At == 520) Check(Print.Palette == 2 && Print.Size > 140.f && Print.Headline == TEXT("LUMEN"), TEXT("typographic controls"));
	Tap(524, 1695, 876);
	if (At == 545) Check(bPrintSaved && !PrintFile.IsEmpty(), TEXT("export only the poster"));
	Capture(550, TEXT("05-Type.png"));
	Tap(555, 1547, 60);
	if (At == 563) Check(Page == EGalleryPage::Cargo && !Field, TEXT("open inventory"));
	Drag(568, 223, 391, 1112, 390);
	if (At == 584) Check(Cargo.Items[9] == 0 && Cargo.Items[0] == -1, TEXT("drop in empty equipment slot"));
	Tap(589, 485, 391);
	Tap(599, 734, 391);
	if (At == 609) Check(Cargo.Items[1] == 2 && Cargo.Items[2] == 1, TEXT("two-tap swap"));
	Drag(615, 484, 391, 1276, 746);
	if (At == 630) Check(Cargo.Items[1] == 2 && Cargo.Selected == INDEX_NONE && Cargo.Drag == INDEX_NONE, TEXT("cancel outside grid"));
	Tap(635, 1704, 864);
	if (At == 644)
	{
		Check(Cargo.Items[9] == 4 && Cargo.Items[10] == 7 && Cargo.Items[11] == 2, TEXT("auto equip"));
		for (int32 I=0; I<9; ++I) Check(Algo::Count(Cargo.Items, I) == 1, TEXT("item conservation"));
	}
	Capture(672, TEXT("06-Cargo.png"));
	Tap(678, 577, 62);
	Tap(690, 341, 390);
	if (At == 705) Check(Page == EGalleryPage::Buttons && S.bFieldBuilt && S.VerifyPopulation() == 10000, TEXT("open the original benchmark"));
	if (At >= 710 && At <= 713)
	{
		const FVector Location = GalleryLayout::Pixel(5062, S.Viewport);
		Action(710, Location, Location, false);
	}
	if (At == 718) Check(S.Clicks == 1 && S.LastHit == 5062, TEXT("benchmark click"));
	Capture(762, TEXT("01-Buttons.png"));
	Tap(769, 145, 47);
	if (At == 778) Check(Page == EGalleryPage::Home && S.Tiles.IsEmpty() && !S.bFieldBuilt, TEXT("unload benchmark"));
	Tap(786, 947, 774);
	if (At == 801) Check(Page == EGalleryPage::Type && Print.Headline == TEXT("LUMEN"), TEXT("return to poster"));
	Tap(806, 1365, 59);
	if (At == 822) Check(Page == EGalleryPage::Signals && Signals.Focus == 1 && Signals.Pings == 1, TEXT("previous scene and signal state"));
	Tap(828, 584, 58);
	Tap(838, 1132, 61);
	if (At == 846) Check(bInspect && InspectedNodes > 100 && InfoLeft && InfoRight, TEXT("enable inspector on launcher"));
	Tap(854, 948, 379);
	if (At == 863) Check(bInspect && Page == EGalleryPage::Flight && InspectedNodes > 100, TEXT("inspection survives navigation"));
	if (At == 868) S.Input->MovePointer(Pointer, Pixel(1480, 400));
	if (At == 879) Check(InfoRight && InfoRight->GetText().ToString().Contains(TEXT("DreamSlider")), TEXT("inspect a native slider"));
	if (At == 904) Check(InfoLeft && InfoLeft->GetText().ToString().Contains(TEXT("ms")), TEXT("inspector sampled frame times"));
	Capture(906, TEXT("07-Inspector.png"));
	Tap(912, 936, 57);
	if (At == 925) Check(!bInspect && !InfoLeft && !InfoRight && !InspectedNodes, TEXT("release inspector"));
	Tap(930, 585, 57);
	// Also exercise the retained Blueprint entry points and a synthetic touch.
	if (At == 943) S.Owner.ShowExhibit(EGalleryPage::Cargo);
	if (At == 952)
	{
		Check(S.Owner.GetCurrentExhibit() == EGalleryPage::Cargo && Cargo.Items[9] == 4, TEXT("Blueprint navigation restores inventory"));
		S.Input->QueuePointerButton(7368, Pixel(1101, 391), true, EDreamUIMouseButtonType::Left, true);
	}
	if (At == 954) S.Input->QueuePointerButton(7368, Pixel(1101, 391), false, EDreamUIMouseButtonType::Left, true);
	if (At == 963)
	{
		Check(Cargo.Selected == 9, TEXT("touch selects equipment"));
		S.Input->RetirePointer(7368);
		S.Owner.SelectSpace(EGallerySpace::World);
		S.Owner.SelectMotion(EGalleryMotion::Spin);
	}
	if (At == 978)
	{
		Check(Page == EGalleryPage::Buttons && S.Space == EGallerySpace::World && S.Motion == EGalleryMotion::Spin &&
			S.Owner.GetButtonCount() == 10000 && S.VerifyDrawnFaces() == 10000, TEXT("legacy Blueprint layout and motion"));
		S.Owner.ShowExhibit(EGalleryPage::Home);
	}
	auto PressKey = [&](int32 When, const FKey& Code)
	{
		if (At != When && At != When+1) return;
		auto* Client = S.Owner.GetWorld()->GetGameViewport();
		if (!Client || !Client->Viewport) { S.Failure(TEXT("Missing game viewport")); return; }
		const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
		Client->InputKey(FInputKeyEventArgs(Client->Viewport, Device, Code, At == When ? IE_Pressed : IE_Released,
			At == When ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
	};
	PressKey(990, EKeys::Right);
	if (At == 996) Check(KeyCard == 1, TEXT("arrow focus from the previous wall"));
	PressKey(998, EKeys::Enter);
	if (At == 1006) Check(Page == EGalleryPage::Flight, TEXT("confirm a highlighted card"));
	PressKey(1010, EKeys::PageDown);
	if (At == 1019) Check(Page == EGalleryPage::Motion, TEXT("jump to next exhibit"));
	PressKey(1023, EKeys::G);
	if (At == 1032)
	{
		Check(Page == EGalleryPage::Home && !WorldDisplay.IsValid() && !S.Input->GetTextTarget(), TEXT("clean exit to home"));
		if (S.bRequestExit) return;
		if (bReel)
		{
			Check(ReelFrames == 600, TEXT("all 20 seconds of the exhibit reel"));
			if (S.bRequestExit) return;
			UE_LOG(LogExhibitTour, Display, TEXT("EXHIBIT REEL frames=%d rate=30"), ReelFrames);
		}
		S.Input->RetirePointer(Pointer);
		UE_LOG(LogExhibitTour, Display, TEXT("EXHIBIT TOUR PASS assertions=%d shots=11 dir=%s"), Assertions, *Shots);
		S.bRequestExit = true;
		S.ExitCountdown = 4;
	}
}
