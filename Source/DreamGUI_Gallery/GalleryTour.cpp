#include "GallerySession.h"

#include "Core/Components/DreamWidget.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Event/DreamBaseEventData.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "RenderingThread.h"

DEFINE_LOG_CATEGORY_STATIC(LogGalleryTour, Log, All);

bool FGallerySession::IsRecording() const
{
	return bMovie && ((TourFrame >= 86 && TourFrame < 206) || (TourFrame >= 318 && TourFrame < 438));
}

void FGallerySession::DriveTour()
{
	// All actions go through DreamGUI's pointer route. No controller, OS cursor or hardware
	// input is needed to verify clicking the HUD, tilted geometry and the real run button.
	if (!Input.IsValid() || !Player.IsValid()) { Failure(TEXT("Viewer input unavailable")); return; }
	if (TourFrame == 0)
	{
		TourDirectory = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("GalleryTour") /
			(FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT("-") + FGuid::NewGuid().ToString().Left(8)));
		if (!IFileManager::Get().MakeDirectory(*TourDirectory, true)) { Failure(TEXT("Capture directory unavailable")); return; }
		UE_LOG(LogGalleryTour, Display, TEXT("GALLERY TOUR BEGIN %s"), *TourDirectory);
	}

	constexpr int32 ID = 7361;
	const int32 Frame = TourFrame;
	auto Point = [&](int32 At, FVector Position)
	{
		if (Frame == At) Input->MovePointer(ID, Position);
		else if (Frame == At+1 || Frame == At+2)
			Input->QueuePointerButton(ID, Position, Frame == At+1, EDreamUIMouseButtonType::Left, false);
		else if (Frame == At+3) Input->MovePointer(ID, FVector(-500, -500, 0));
	};
	auto Control = [&](int32 At, double X, double Y)
	{
		const double K = GalleryLayout::Fit(Viewport);
		Point(At, FVector(Viewport.X*.5 + (X-960)*K, Viewport.Y*.5 + (Y-540)*K, 0));
	};
	auto Tile = [&](int32 At, int32 Index)
	{
		if (Frame < At || Frame > At+3 || !Tiles.IsValidIndex(Index)) return;
		FVector2D Pixel;
		if (Space == EGallerySpace::Screen)
		{
			Point(At, GalleryLayout::Pixel(Index, Viewport));
		}
		else if (Player->ProjectWorldLocationToScreen(Tiles[Index].Widget->GetWorldLocation(), Pixel, false))
		{
			Point(At, FVector(Pixel.X, Pixel.Y, 0));
		}
	};
	auto Expect = [&](int32 When, bool bOK, const TCHAR* What)
	{
		if (Frame == When && !bOK) Failure(FString::Printf(TEXT("Tour step %d: %s"), When, What));
	};
	auto Shot = [&](const FString& Name)
	{
		if (FScreenshotRequest::IsScreenshotRequested())
		{
			Failure(TEXT("A previous screenshot has not completed"));
			return;
		}
		FScreenshotRequest::RequestScreenshot(TourDirectory / Name, false, false);
	};

	// The video has a deterministic clock. The meter is explicitly frozen at the live,
	// pre-capture sample so that GPU reads and PNG compression never pretend to be gameplay.
	// Accumulate a fresh 64-frame interactive window for each clip. Take the still
	// only after freezing its statistics so that no screenshot readback enters that window.
	if (Frame == 21 || Frame == 253)
	{
		LiveFrames.Reset();
		HudStats = DreamUIRenderStats::TakeSnapshot(false);
		NextHud = FPlatformTime::Seconds() + 60.;
	}
	if (Frame == 85 || Frame == 317)
	{
		UpdateOverlay(true);
		Shot(Frame == 85 ? TEXT("Screen.png") : TEXT("World.png"));
	}
	if (IsRecording())
	{
		SetLabel(TEXT("Status"), TEXT("PRE-CAPTURE SAMPLE"));
		SetLabel(TEXT("Clicks"), FString::Printf(TEXT("%d %s"), Clicks, Clicks == 1 ? TEXT("click") : TEXT("clicks")));
		SetLabel(TEXT("Info"), TEXT("30 fps replay     /     live stats held"));
		Shot(FString::Printf(TEXT("Field-%04d.png"), MovieFrame++));
	}
	Tile(105, 5030);
	Expect(110, LastHit == 5030 && Clicks == 1, TEXT("screen button"));
	Control(208, 1649, 781); // spin
	Expect(213, Motion == EGalleryMotion::Spin, TEXT("spin control"));
	Control(214, 1590, 851); // pause
	Expect(219, bPaused, TEXT("pause"));
	Control(220, 1590, 851);
	Expect(225, !bPaused, TEXT("resume"));
	Control(226, 1746, 782); // colour
	Expect(231, Motion == EGalleryMotion::Color, TEXT("colour control"));
	Control(232, 1699, 661); // world
	Expect(237, Space == EGallerySpace::World, TEXT("world switch"));
	Control(238, 1555, 782); // wave
	Control(244, 1790, 851); // tilt
	Expect(249, bTilt && Motion == EGalleryMotion::Wave, TEXT("tilted wave"));
	Tile(335, 7340);
	Expect(340, LastHit == 7340 && Clicks == 2, TEXT("projected tilted world button"));

	Control(440, 919, 48); // switch row policy twice
	Expect(445, !bBatchRows, TEXT("immediate uploads"));
	Control(446, 919, 48);
	Expect(451, bBatchRows, TEXT("batched uploads"));
	Control(452, 1690, 935); // run a real 10-case comparison
	Expect(457, Step == EGalleryStep::Done && Results.Num() == 10 && Scorecard && bTilt, TEXT("comparison and restored tilt"));
	// At high frame rates the first few frames can arrive before the font worker
	// finishes glyphs used only by the scorecard. Wait in the viewer, outside the run.
	if (Frame == 458) ResultsCaptureTime = FPlatformTime::Seconds() + .35;
	if (Frame == 459)
	{
		if (FPlatformTime::Seconds() < ResultsCaptureTime) return;
		Shot(TEXT("Results.png"));
	}
	Control(461, 760, 530); // close the scorecard
	Expect(466, !Scorecard, TEXT("dismiss results"));
	Control(467, 1845, 781); // static before switching to the heavy layout
	Expect(472, Motion == EGalleryMotion::Still, TEXT("still"));
	Control(473, 1820, 660); // split
	Expect(478, Space == EGallerySpace::Split && CanvasCount() == GalleryLayout::Count, TEXT("separate canvas count"));
	Tile(481, 4291);
	Expect(486, LastHit == 4291, TEXT("split world click"));
	Control(488, 1560, 660); // screen
	Expect(497, Space == EGallerySpace::Screen && VerifyDrawnFaces() == GalleryLayout::Count, TEXT("back to one canvas"));

	// Route shortcuts through the viewport after the mouse test. This also guards input
	// focus on a freshly revealed grid and checks that the probes did not count as player clicks.
	auto Key = [&](int32 At, const FKey& Code)
	{
		if (Frame != At && Frame != At+1) return;
		auto* Client = Owner.GetWorld()->GetGameViewport();
		if (!Client || !Client->Viewport) { Failure(TEXT("No game viewport")); return; }
		const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
		Client->InputKey(FInputKeyEventArgs(Client->Viewport, Device, Code,
			Frame == At ? IE_Pressed : IE_Released, Frame == At ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
	};
	Expect(498, Clicks == 3, TEXT("workload probes excluded from viewer clicks"));
	Key(499, EKeys::H);
	Expect(503, !bHudVisible, TEXT("hide HUD shortcut"));
	Key(504, EKeys::H);
	Expect(509, bHudVisible, TEXT("restore HUD shortcut"));
	Key(510, EKeys::SpaceBar);
	Expect(514, Motion == EGalleryMotion::Wave && !bPaused, TEXT("resume from still shortcut"));
	Key(515, EKeys::SpaceBar);
	Expect(519, bPaused, TEXT("pause shortcut"));
	Key(520, EKeys::T);
	Expect(525, bTilt && Space == EGallerySpace::World, TEXT("tilt from screen shortcut"));

	// Reuse the live button tree. The switch must change what actually reaches the hardware.
	if (Frame == 526) TourRenderer = Renderer;
	Control(527, 1075, 48);
	Expect(534, Renderer != TourRenderer, TEXT("renderer control"));
	Key(544, EKeys::I);
	Key(561, EKeys::I);
	if (Frame == 535 || Frame == 552 || Frame == 569)
	{
		FlushRenderingCommands();
		StartStats = DreamUIRenderStats::TakeSnapshot(false);
	}
	if (Frame == 540 || Frame == 557 || Frame == 574)
	{
		FlushRenderingCommands();
		const auto Last = DreamUIRenderStats::TakeSnapshot(false);
		constexpr int32 Slot = int32(DreamUIRenderStats::ECounter::RectInstances);
		const int64 Drawn = Last.Counters[Slot] - StartStats.Counters[Slot];
		constexpr int32 AnimatedSlot = int32(DreamUIRenderStats::ECounter::RectAnimatedInstances);
		const int64 Animated = Last.Counters[AnimatedSlot] - StartStats.Counters[AnimatedSlot];
		Expect(Frame, Renderer == EGalleryRenderer::Gpu ? Animated >= GalleryLayout::Count : Animated == 0,
			TEXT("GPU animation follows the selected path"));
		Expect(Frame, Renderer == EGalleryRenderer::Mesh ? Drawn == 0 : Drawn >= GalleryLayout::Count,
			TEXT("the selected renderer actually drew the wall"));
	}
	Expect(575, Renderer == TourRenderer, TEXT("renderer round trip"));
	Tile(576, 5062);
	Expect(582, LastHit == 5062 && Clicks == 4, TEXT("tilted hit after changing renderer"));

	if (Frame == 584 && Error.IsEmpty())
	{
		RetireProbe();
		if (bMovie && MovieFrame != 240) { Failure(TEXT("Incomplete movie capture")); return; }
		UE_LOG(LogGalleryTour, Display, TEXT("GALLERY TOUR PASS shots=3 movie=%d dir=%s"), MovieFrame, *TourDirectory);
		bTour = false;
		bRequestExit = bExit;
		ExitCountdown = 3;
	}
	if (!bMovie && (Frame == 114 || Frame == 344)) TourFrame += 89;
	else ++TourFrame;
}
