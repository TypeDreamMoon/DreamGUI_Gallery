#include "GallerySession.h"
#include "GalleryShowcase.h"

#include "Core/Components/DreamWidget.h"
#include "Core/DreamUIManager.h"
#include "Engine/World.h"
#include "Event/DreamBaseEventData.h"
#include "Event/DreamPointerEventData.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "UnrealClient.h"
#include "RenderingThread.h"
#include "ProfilingDebugging/MiscTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogGalleryRun, Log, All);

namespace GalleryRun
{
	constexpr int32 TestPointer = 7361;
	constexpr int32 Targets[] = { 0, GalleryLayout::Columns - 1, GalleryLayout::Count / 2 + 62,
		GalleryLayout::Count - GalleryLayout::Columns, GalleryLayout::Count - 1 };

	FString NewOutput()
	{
		const FString Stamp = FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT("-") +
			FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Benchmarks") / Stamp);
	}
}

void FGallerySession::Queue(EGalleryAction Action)
{
	// Input callbacks can still be walking a tree that this action will replace.
	if (bSpatial || (Running() && Action != EGalleryAction::Compare)) return;
	// The original Blueprint API can also enter the benchmark from an exhibit.
	if (Showcase && Showcase->Page != EGalleryPage::Buttons)
	{
		Showcase->bHelp = false;
		Showcase->Go(EGalleryPage::Buttons);
		if (Action <= EGalleryAction::Split) { Space = EGallerySpace(Action); return; }
		if (Action >= EGalleryAction::Wave && Action <= EGalleryAction::Color)
		{
			SelectMotion(EGalleryMotion(int32(Action) - int32(EGalleryAction::Wave)));
			return;
		}
	}
	PendingAction = Action;
	bAction = true;
}

void FGallerySession::HandleControls()
{
	if (!Player.IsValid() || (bCommandLine && bExit)) return;
	auto Key = [&](FKey Button) { return Player->WasInputKeyJustPressed(Button); };
	if (Key(EKeys::B)) Queue(EGalleryAction::Compare);
	else if (Key(EKeys::R)) Queue(EGalleryAction::Results);
	else if (Key(EKeys::One)) Queue(EGalleryAction::Screen);
	else if (Key(EKeys::Two)) Queue(EGalleryAction::World);
	else if (Key(EKeys::Three)) Queue(EGalleryAction::Split);
	else if (Key(EKeys::SpaceBar)) Queue(EGalleryAction::Pause);
	else if (Key(EKeys::W)) Queue(EGalleryAction::Wave);
	else if (Key(EKeys::S)) Queue(EGalleryAction::Spin);
	else if (Key(EKeys::C)) Queue(EGalleryAction::Color);
	else if (Key(EKeys::U)) Queue(EGalleryAction::RowWrites);
	else if (Key(EKeys::I)) Queue(EGalleryAction::Renderer);
	else if (Key(EKeys::T)) Queue(EGalleryAction::Tilt);
	else if (Key(EKeys::H) && !Running())
	{
		bHudVisible = !bHudVisible;
		Owner.Overlay->SetShown(bHudVisible);
	}
	if (!bAction) return;
	bAction = false;
	if (PendingAction == EGalleryAction::Results)
	{
		if (Scorecard) ClearScores();
		else if (Step == EGalleryStep::Done && bHudVisible) ShowScores();
		return;
	}
	if (PendingAction == EGalleryAction::Compare)
	{
		if (Running())
		{
			CloseRegion();
			RetireProbe();
			Step = EGalleryStep::Interactive;
			Cases.Reset();
			Samples.Reset();
			bTilt = bRestoreTilt;
			if (Space != StartSpace) SelectSpace(StartSpace);
			else Resize(Viewport);
			SelectMotion(StartMotion);
			bPaused = bRestorePause;
		}
		else BeginComparison();
		UpdateOverlay(true);
		return;
	}
	if (Running()) return;
	ClearScores();
	Step = EGalleryStep::Interactive;
	switch (PendingAction)
	{
	case EGalleryAction::Screen: case EGalleryAction::World: case EGalleryAction::Split:
		if (Space != static_cast<EGallerySpace>(PendingAction)) SelectSpace(static_cast<EGallerySpace>(PendingAction));
		break;
	case EGalleryAction::Wave: SelectMotion(EGalleryMotion::Wave); break;
	case EGalleryAction::Spin: SelectMotion(EGalleryMotion::Spin); break;
	case EGalleryAction::Still: SelectMotion(EGalleryMotion::Still); break;
	case EGalleryAction::Color: SelectMotion(EGalleryMotion::Color); break;
	case EGalleryAction::Pause:
		if (Motion == EGalleryMotion::Still) SelectMotion(EGalleryMotion::Wave);
		else bPaused = !bPaused;
		break;
	case EGalleryAction::Renderer: CycleRenderer(); break;
	case EGalleryAction::RowWrites:
		if (Manager.IsValid())
		{
			bBatchRows = !bBatchRows;
			Manager->SetRectRowBatchingOverride(bBatchRows);
			Plot.Reset();
			LiveFrames.Reset();
			UE_LOG(LogGalleryRun, Display, TEXT("Row uploads: %s"), bBatchRows ? TEXT("Batched") : TEXT("Immediate"));
		}
		break;
	case EGalleryAction::Tilt:
		if (Space == EGallerySpace::Screen)
		{
			bTilt = true;
			SelectSpace(EGallerySpace::World);
		}
		else
		{
			bTilt = !bTilt;
			Resize(Viewport);
		}
		break;
	default: break;
	}
	UpdateOverlay(true);
}

bool FGallerySession::Running() const
{
	return Step == EGalleryStep::Switch || Step == EGalleryStep::Check ||
		Step == EGalleryStep::Warmup || Step == EGalleryStep::Measure || Step == EGalleryStep::Save;
}

void FGallerySession::RetireProbe()
{
	if (Input.IsValid() && Input->FindPointerEventData(GalleryRun::TestPointer))
		Input->RetirePointer(GalleryRun::TestPointer);
	LastAutoIndex = INDEX_NONE;
}

void FGallerySession::BeginComparison()
{
	ClearScores();
	StartSpace = Space;
	StartMotion = Motion;
	bRestoreTilt = bTilt;
	bRestorePause = bPaused;
	RunSize = Viewport;
	OutputFolder = GalleryRun::NewOutput();
	Results.Reset();
	Samples.Reset();
	Cases.Reset();
	CaseIndex = 0;
	CapturedCase = INDEX_NONE;
	CheckClicks = 0;
	Time = 0;
	RippleAge = 99;
	bPaused = bTilt = false;
	Error.Reset();
	StartSeconds = FPlatformTime::Seconds();
	Step = EGalleryStep::Switch;
	TArray<EGallerySpace> Modes;
	if (!bCommandLine || OnlyMode.IsEmpty() || OnlyMode == TEXT("both") || OnlyMode == TEXT("all"))
	{
		Modes.Add(EGallerySpace::Screen);
		Modes.Add(EGallerySpace::World);
		if (OnlyMode == TEXT("all") || (!bCommandLine && StartSpace == EGallerySpace::Split)) Modes.Add(EGallerySpace::Split);
	}
	else if (OnlyMode == TEXT("screen") || OnlyMode == TEXT("world") || OnlyMode == TEXT("split")) Modes.Add(Space);
	else { Failure(TEXT("GalleryMode must be both, screen, world, split or all")); return; }

	for (int32 Round = 1; Round <= TotalRounds; ++Round)
	{
		// Reverse order every other round to expose run-order effects.
		for (int32 I = 0; I < Modes.Num(); ++I)
		{
			const EGallerySpace Mode = Modes[(Round % 2) ? I : Modes.Num() - I - 1];
			Cases.Add({ Mode, EGalleryMotion::Still, false, Round });
			Cases.Add({ Mode, EGalleryMotion::Color, false, Round });
			Cases.Add({ Mode, EGalleryMotion::Wave, false, Round });
			Cases.Add({ Mode, EGalleryMotion::Spin, false, Round });
			Cases.Add({ Mode, EGalleryMotion::Wave, true, Round });
		}
	}
	UE_LOG(LogGalleryRun, Display, TEXT("GALLERY BEGIN size=%dx%d cases=%d warmup=%d frames=%d batchRows=%d dir=%s"),
		RunSize.X, RunSize.Y, Cases.Num(), WarmFrames, PerCaseFrames, int32(bBatchRows), *OutputFolder);
}

void FGallerySession::CloseRegion()
{
	if (Region.IsEmpty()) return;
	TRACE_END_REGION(*Region);
	Region.Reset();
}

void FGallerySession::Failure(const FString& Reason)
{
	CloseRegion();
	Error = Reason;
	Step = EGalleryStep::Failed;
	RetireProbe();
	UE_LOG(LogGalleryRun, Error, TEXT("GALLERY FAIL %s"), *Error);
	if (!OutputFolder.IsEmpty()) GalleryTiming::Write(OutputFolder, Results, RunSize, WarmFrames, PerCaseFrames, bHudVisible, Error);
	bRequestExit = bExit;
	ExitCountdown = 3;
}

void FGallerySession::Complete()
{
	RetireProbe();
	if (Results.Num() != Cases.Num() || !GalleryTiming::Write(OutputFolder, Results, RunSize,
		WarmFrames, PerCaseFrames, bHudVisible, FString()))
	{
		Failure(TEXT("Could not save all benchmark cases"));
		return;
	}
	Step = EGalleryStep::Done;
	UE_LOG(LogGalleryRun, Display, TEXT("GALLERY PASS cases=%d duration=%.2fs dir=%s"),
		Results.Num(), FPlatformTime::Seconds() - StartSeconds, *OutputFolder);
	bRequestExit = bExit && !bTour;
	ExitCountdown = 4;
	if (!bRequestExit)
	{
		bTilt = bRestoreTilt;
		if (Space != StartSpace) SelectSpace(StartSpace);
		else Resize(Viewport);
		SelectMotion(StartMotion);
		bPaused = bRestorePause;
		if (bHudVisible) ShowScores();
	}
	UpdateOverlay(true);
}

void FGallerySession::Advance()
{
	using namespace GalleryRun;
	if (Step == EGalleryStep::Save) { Complete(); return; }
	if (!Cases.IsValidIndex(CaseIndex) || !Input.IsValid()) { Failure(TEXT("Missing run or input user")); return; }
	const FGalleryCase& C = Cases[CaseIndex];
	if (Step == EGalleryStep::Switch)
	{
		RetireProbe();
		Time = 0;
		RippleAge = 99;
		SelectMotion(C.Motion);
		const bool bBuild = !bFieldBuilt || Space != C.Space;
		if (bBuild || CaseIndex == 0 || Cases[CaseIndex - 1].Round != C.Round)
		{
			if (bBuild)
			{
				SelectSpace(C.Space);
				if (Step == EGalleryStep::Failed) return;
			}
			else
			{
				// Reverse-order rounds touch the same layout twice in a row. Re-probe it
				// without allocating a second set of 10,000 live canvas texture pairs.
				Resize(Viewport);
				UE_LOG(LogGalleryRun, Display, TEXT("GALLERY REUSE round=%d space=%s canvases=%d"),
					C.Round, GalleryTiming::Name(Space), CanvasCount());
			}
			VerifiedClicks = 0;
			Step = EGalleryStep::Check;
		}
		else Step = EGalleryStep::Warmup;
		StepFrame = 0;
		Samples.Reset(PerCaseFrames);
		SweepHits = 0;
		PreviousTick = 0;
		LiveFrames.Reset();
		Plot.Reset();
		HudStats = DreamUIRenderStats::TakeSnapshot(false);
		UpdateOverlay(true);
		return;
	}

	if (Step == EGalleryStep::Check)
	{
		// Five separate press/release pairs through the local player's normal raycasters.
		// Registration alone cannot detect a wrong anchor, camera or hit-test surface.
		const int32 LocalFrame = StepFrame++ - 6;
		if (LocalFrame < 0) return;
		const int32 Probe = LocalFrame / 4;
		if (Probe >= int32(UE_ARRAY_COUNT(Targets)))
		{
			RetireProbe();
			// Restore all probe colours before warm-up, including a stationary or paused field.
			bRepaint = true;
			UE_LOG(LogGalleryRun, Display, TEXT("GALLERY HITCHECK space=%s hits=%d/5"), GalleryTiming::Name(Space), VerifiedClicks);
			Step = EGalleryStep::Warmup;
			StepFrame = 0;
			return;
		}
		const int32 Index = Targets[Probe];
		const FVector Position = GalleryLayout::Pixel(Index, RunSize);
		switch (LocalFrame % 4)
		{
		case 0:
			LastProbeClicks = CheckClicks;
			LastHit = INDEX_NONE;
			Input->MovePointer(TestPointer, Position);
			break;
		case 1: case 2:
			Input->QueuePointerButton(TestPointer, Position, LocalFrame % 4 == 1, EDreamUIMouseButtonType::Left, false);
			break;
		case 3:
			if (LastHit != Index || CheckClicks != LastProbeClicks + 1)
			{
				Failure(FString::Printf(TEXT("%s probe %d expected %d, clicked %d (hover %d) at %.1f,%.1f"),
					GalleryTiming::Name(Space), Probe, Index, LastHit, Hovered, Position.X, Position.Y));
				return;
			}
			++VerifiedClicks;
			break;
		}
		return;
	}

	if (Step == EGalleryStep::Warmup && bShots && CapturedCase != CaseIndex && StepFrame == 4)
	{
		CapturedCase = CaseIndex;
		if (!IFileManager::Get().MakeDirectory(*OutputFolder, true))
		{
			Failure(TEXT("Could not create capture directory"));
			return;
		}
		const FString File = FString::Printf(TEXT("%02d-%s-%s%s.png"), CaseIndex + 1, GalleryTiming::Name(Space),
			GalleryTiming::Name(Motion), C.bSweep ? TEXT("-Input") : TEXT(""));
		FScreenshotRequest::RequestScreenshot(OutputFolder / File, false, false);
		StepFrame = 0; // reserve a complete warm-up after the GPU readback
		return;
	}
	if (Step == EGalleryStep::Warmup && StepFrame++ >= WarmFrames)
	{
		if (VerifyPopulation() != GalleryLayout::Count || VerifiedClicks != 5)
		{
			Failure(TEXT("Button population or input verification changed during warm-up"));
			return;
		}
		const int32 Drawn = VerifyDrawnFaces();
		if (Drawn != GalleryLayout::Count)
		{
			Failure(FString::Printf(TEXT("Expected %d submitted button faces. Found %d"), GalleryLayout::Count, Drawn));
			return;
		}
		// Frame counters advance on the game thread, batch counters on the render thread.
		// Fence at both boundaries, outside the timed intervals, to count precisely this window.
		FlushRenderingCommands();
		FlushAtStart = Manager->GetRectRowBatchPasses();
		StartRayStats = UDreamBaseRaycaster::GetCanvasRaycastStats();
		StartStats = DreamUIRenderStats::TakeSnapshot(false);
		Region = FString::Printf(TEXT("Gallery.%s.%s%s.R%d"), GalleryTiming::Name(Space),
			GalleryTiming::Name(Motion), C.bSweep ? TEXT(".Input") : TEXT(""), C.Round);
		TRACE_BEGIN_REGION(*Region);
		Step = EGalleryStep::Measure;
		StepFrame = 0;
		Time = 0;
		bRepaint = Motion != EGalleryMotion::Still;
		// Take the first interval from this tick's work, after verification.
		PreviousTick = FPlatformTime::Seconds();
	}

	if (Step == EGalleryStep::Measure && Samples.Num() == PerCaseFrames)
	{
		FlushRenderingCommands();
		const auto EndStats = DreamUIRenderStats::TakeSnapshot(false);
		CloseRegion();
		FGalleryResult Row{ C, CanvasCount(), LastBuildMs, VerifiedClicks, SweepHits, int32(Manager->GetRectRowBatchPasses() - FlushAtStart), MoveTemp(Samples), {} };
		Row.Renderer = RendererName();
		Row.Stats.Calculate(Row.Frames, StartStats, EndStats);
		const FDreamCanvasRaycastStats Rays = UDreamBaseRaycaster::GetCanvasRaycastStats();
		const double N = double(Row.Frames.Num());
		Row.Stats.RayQueries = double(Rays.Queries - StartRayStats.Queries) / N;
		Row.Stats.RayVisuals = double(Rays.Visuals - StartRayStats.Visuals) / N;
		Row.Stats.RayTested = double(Rays.VisualsTested - StartRayStats.VisualsTested) / N;
		Row.Stats.RayCandidates = double(Rays.Candidates - StartRayStats.Candidates) / N;
		Row.Stats.RayBuilds = double(Rays.IndexBuilds - StartRayStats.IndexBuilds) / N;
		Row.Stats.RayReuses = double(Rays.IndexReuses - StartRayStats.IndexReuses) / N;
		Row.Stats.RayRefits = double(Rays.IndexRefits - StartRayStats.IndexRefits) / N;
		Row.Stats.RayFallbacks = double(Rays.FallbackCanvases - StartRayStats.FallbackCanvases) / N;
		Row.Stats.RayGatherMs = FPlatformTime::ToMilliseconds64(Rays.GatherCycles - StartRayStats.GatherCycles) / N;
		// Snapshot at the boundary, outside the timed region. This is the process
		// working set including the engine, never a per-widget or VRAM measurement.
		const auto Memory = FPlatformMemory::GetStats();
		Row.ProcessMiB = double(Memory.UsedPhysical) / (1024. * 1024.);
		Row.PeakProcessMiB = double(Memory.PeakUsedPhysical) / (1024. * 1024.);
		UE_LOG(LogGalleryRun, Display,
			TEXT("GALLERY RESULT round=%d space=%s motion=%s sweep=%d fps=%.2f mean=%.3f p95=%.3f gpu=%.3f batches=%.1f vertices=%.0f hits=%d/%d processMiB=%.1f peakMiB=%.1f"),
			C.Round, GalleryTiming::Name(C.Space), GalleryTiming::Name(C.Motion), int32(C.bSweep),
			Row.Stats.Fps, Row.Stats.FrameMs, Row.Stats.P95, Row.Stats.Gpu, Row.Stats.Batches, Row.Stats.Vertices, SweepHits, PerCaseFrames,
			Row.ProcessMiB, Row.PeakProcessMiB);
		if (Renderer != EGalleryRenderer::Mesh)
		{
			UE_LOG(LogGalleryRun, Display, TEXT("GALLERY RECT path=%s instances=%.3f draws=%.3f sections=%.3f fallbacks=%.3f uploadKiB=%.3f animated=%.3f"),
				RendererName(), Row.Stats.Instances, Row.Stats.InstanceDraws, Row.Stats.InstanceSections,
				Row.Stats.InstanceFallbacks, Row.Stats.InstanceKiB, Row.Stats.GpuAnimated);
			if (bCommandLine && Renderer == EGalleryRenderer::Gpu && Row.Stats.GpuAnimated < GalleryLayout::Count)
			{
				Failure(TEXT("Not all buttons reached the animated vertex shader. See GALLERY CLOCK and GALLERY RECT."));
				return;
			}
			if (bCommandLine && (Row.Stats.Instances < GalleryLayout::Count || Row.Stats.InstanceDraws <= 0))
			{
				Failure(TEXT("Requested instancing did not draw every button. Use Mesh on unsupported hardware."));
				return;
			}
		}
		if (bBatchRows && Row.BatchFlushes != PerCaseFrames)
		{
			Failure(FString::Printf(TEXT("Row batching expected %d flushes, received %d"), PerCaseFrames, Row.BatchFlushes));
			return;
		}
		if (C.bSweep && SweepHits != PerCaseFrames)
		{
			Failure(TEXT("The travelling pointer missed a cell during capture"));
			return;
		}
		if (Row.Stats.Vertices < GalleryLayout::Count * 4 || Row.Stats.Fps <= 0)
		{
			Failure(TEXT("Incomplete rendered geometry or missing timing data"));
			return;
		}
		Results.Add(MoveTemp(Row));
		RetireProbe();
		Step = ++CaseIndex < Cases.Num() ? EGalleryStep::Switch : EGalleryStep::Save;
		return;
	}

	if (C.bSweep && (Step == EGalleryStep::Warmup || Step == EGalleryStep::Measure))
	{
		LastAutoIndex = (Step == EGalleryStep::Measure ? Samples.Num() : StepFrame) * 97 % GalleryLayout::Count;
		Input->MovePointer(TestPointer, GalleryLayout::Pixel(LastAutoIndex, RunSize));
	}
}

void FGallerySession::Tick(float Seconds)
{
	if (!Player.IsValid()) return;
	if (bRequestExit && --ExitCountdown <= 0)
	{
		bRequestExit = false;
		FPlatformMisc::RequestExitWithStatus(false, Error.IsEmpty() ? 0 : 2);
		return;
	}
	FIntPoint Pixels;
	Player->GetViewportSize(Pixels.X, Pixels.Y);
	if (Pixels != Viewport)
	{
		if (Running() && (Step != EGalleryStep::Switch || CaseIndex > 0))
		{
			Failure(TEXT("Viewport resized during capture"));
			return;
		}
		if (Running()) RunSize = Pixels;
		Resize(Pixels);
	}
	if (bSpatial)
	{
		// The headset owns its telemetry and its controls. Do not collect a hidden desktop chart.
		TickSpatial();
		if (bFieldBuilt && !bRequestExit) Paint(FMath::Clamp(double(Seconds), 0., .1));
		return;
	}
	if (Showcase && Showcase->Tick(Seconds)) return;
	HandleControls();
	const double Now = FPlatformTime::Seconds();
	if (PreviousTick > 0 && !IsRecording())
	{
		const auto Frame = FGalleryFrame::Read((Now - PreviousTick) * 1000., LastUpdateMs);
		LiveFrames.Add(Frame);
		if (Step == EGalleryStep::Measure)
		{
			Samples.Add(Frame);
			if (LastAutoIndex != INDEX_NONE && Input.IsValid())
			{
				const UDreamPointerEventData* Pointer = Input->FindPointerEventData(GalleryRun::TestPointer);
				if (Pointer && Tiles.IsValidIndex(LastAutoIndex) && Pointer->EnterWidget.Get() == Tiles[LastAutoIndex].Widget)
					++SweepHits;
			}
		}
	}
	PreviousTick = Now;
	if (Running()) Advance();
	Paint(Running() ? 1.0 / 60.0 : IsRecording() ? 1.0 / 30.0 : FMath::Clamp(double(Seconds), 0., .1));
	if (!IsRecording()) UpdateOverlay();
	if (bTour && !Running() && !bRequestExit && Step != EGalleryStep::Failed) DriveTour();
}
