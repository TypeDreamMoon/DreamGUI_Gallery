#include "GalleryTiming.h"
#include "GalleryLayout.h"

#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "RHI.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

const TCHAR* GalleryTiming::Name(EGallerySpace Value)
{
	switch (Value)
	{
	case EGallerySpace::Screen: return TEXT("ScreenSpace");
	case EGallerySpace::World: return TEXT("WorldSpace");
	case EGallerySpace::Split: return TEXT("WorldSplit");
	}
	return TEXT("Unknown");
}

const TCHAR* GalleryTiming::Name(EGalleryMotion Value)
{
	switch (Value)
	{
	case EGalleryMotion::Wave: return TEXT("Wave");
	case EGalleryMotion::Spin: return TEXT("Spin");
	case EGalleryMotion::Still: return TEXT("Still");
	case EGalleryMotion::Color: return TEXT("Color");
	}
	return TEXT("Unknown");
}

FGalleryFrame FGalleryFrame::Read(double Wall, double Animation)
{
	return { Wall, Animation, FPlatformTime::ToMilliseconds(GGameThreadTime),
		FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()) };
}

double GalleryTiming::Percentile(const TArray<double>& Sorted, double Fraction)
{
	if (Sorted.IsEmpty()) return 0.0;
	const int32 Rank = FMath::CeilToInt32(Sorted.Num() * Fraction);
	return Sorted[FMath::Clamp(Rank - 1, 0, Sorted.Num() - 1)];
}

void FGalleryLiveStats::Calculate(const TArray<FGalleryFrame>& Frames,
	const DreamUIRenderStats::FSnapshot& Begin, const DreamUIRenderStats::FSnapshot& End)
{
	using namespace DreamUIRenderStats;
	*this = {};
	if (Frames.IsEmpty()) return;
	TArray<double> Wall;
	Wall.Reserve(Frames.Num());
	for (const FGalleryFrame& Frame : Frames)
	{
		Wall.Add(Frame.WallMs);
		FrameMs += Frame.WallMs;
		Animation += Frame.AnimationMs;
		Game += Frame.GameMs;
		Render += Frame.RenderMs;
		if (Frame.GpuMs > 0)
		{
			Gpu += Frame.GpuMs;
			++GpuSamples;
		}
	}
	Wall.Sort();
	P50 = GalleryTiming::Percentile(Wall, .50);
	P95 = GalleryTiming::Percentile(Wall, .95);
	P99 = GalleryTiming::Percentile(Wall, .99);
	Worst = Wall.Last();
	FrameMs /= Frames.Num();
	Fps = FrameMs > 0 ? 1000.0 / FrameMs : 0;
	Animation /= Frames.Num();
	Game /= Frames.Num();
	Render /= Frames.Num();
	if (GpuSamples > 0) Gpu /= GpuSamples;

	// Read the counters without resetting them, so Insights and DreamUI.Stats can be used alongside the viewer.
	const double Count = End.Frames > Begin.Frames ? double(End.Frames - Begin.Frames) : double(Frames.Num());
	auto Counter = [&](ECounter Key)
	{
		const int32 I = static_cast<int32>(Key);
		return double(FMath::Max<int64>(0, End.Counters[I] - Begin.Counters[I])) / Count;
	};
	auto Stage = [&](EStage Key)
	{
		const int32 I = static_cast<int32>(Key);
		return 1000.0 * FMath::Max(0.0, End.Seconds[I] - Begin.Seconds[I]) / Count;
	};
	Batches = Counter(ECounter::BatchesRecorded);
	Vertices = Counter(ECounter::VerticesRecorded);
	UploadKiB = Counter(ECounter::UploadedBytes) / 1024.0;
	ChangedRows = Counter(ECounter::DataTextureUpdates);
	TextureRegions = Counter(ECounter::DataTextureRegions);
	TextureCommands = Counter(ECounter::DataTextureCommands);
	TextureKiB = Counter(ECounter::DataTextureRegionBytes) / 1024.;
	GeometryCopies = Counter(ECounter::GeometryCopies);
	Rebuilds = Counter(ECounter::DrawCallRebuilds);
	Refreshes = Counter(ECounter::InPlaceRefreshes);
	Instances = Counter(ECounter::RectInstances);
	InstanceDraws = Counter(ECounter::RectInstanceDraws);
	InstanceSections = Counter(ECounter::RectInstanceSections);
	InstanceFallbacks = Counter(ECounter::RectInstanceFallbackSections);
	InstanceKiB = Counter(ECounter::RectInstanceUploadBytes) / 1024.;
	GpuAnimated = Counter(ECounter::RectAnimatedInstances);
	SectionPatches = Counter(ECounter::SectionPatches);
	ManagerTick = Stage(EStage::ManagerTick);
	Submit = Stage(EStage::DrawCallSubmit);
	Record = Stage(EStage::RenderRecord);
}

bool GalleryTiming::Write(const FString& Directory, const TArray<FGalleryResult>& Results,
	FIntPoint Resolution, int32 Warmup, int32 FrameCount, bool bHud, const FString& Failure)
{
	if (!IFileManager::Get().MakeDirectory(*Directory, true)) return false;
	auto Json = MakeShared<FJsonObject>();
	Json->SetNumberField(TEXT("schema"), 1);
	Json->SetBoolField(TEXT("complete"), Failure.IsEmpty());
	Json->SetStringField(TEXT("error"), Failure);
	Json->SetStringField(TEXT("engine"), FEngineVersion::Current().ToString());
	Json->SetStringField(TEXT("cpu"), FPlatformMisc::GetCPUBrand());
	Json->SetStringField(TEXT("gpu"), GRHIAdapterName);
	Json->SetStringField(TEXT("rhi"), GDynamicRHI ? GDynamicRHI->GetName() : TEXT("Unavailable"));
	Json->SetStringField(TEXT("configuration"), LexToString(FApp::GetBuildConfiguration()));
	Json->SetBoolField(TEXT("editorBinary"), WITH_EDITOR != 0);
	Json->SetBoolField(TEXT("hud"), bHud);
	if (!Results.IsEmpty()) Json->SetStringField(TEXT("renderer"), Results[0].Renderer);
	Json->SetBoolField(TEXT("rowBatching"), Results.Num() > 0 && Results[0].BatchFlushes > 0);
	Json->SetBoolField(TEXT("autoLayers"), !FParse::Param(FCommandLine::Get(), TEXT("GalleryNoLayers")));
	Json->SetNumberField(TEXT("width"), Resolution.X);
	Json->SetNumberField(TEXT("height"), Resolution.Y);
	Json->SetNumberField(TEXT("buttons"), GalleryLayout::Count);
	Json->SetNumberField(TEXT("columns"), GalleryLayout::Columns);
	Json->SetNumberField(TEXT("rows"), GalleryLayout::Rows);
	Json->SetNumberField(TEXT("warmupFrames"), Warmup);
	Json->SetNumberField(TEXT("sampleFrames"), FrameCount);
	for (const TCHAR* CVar : {TEXT("r.VSync"), TEXT("t.MaxFPS"), TEXT("r.ScreenPercentage"), TEXT("r.DreamUI.WorldRayIndex"), TEXT("r.DreamUI.RenderLayers"),
		TEXT("r.DreamUI.RectTintOnly"), TEXT("r.DreamUI.CompactCanvasTextures"), TEXT("r.DreamUI.DeferRefreshCombine"),
		TEXT("r.DreamUI.RefreshWorldRootMoves"), TEXT("r.DreamUI.RecycleGeometrySnapshots"),
		TEXT("r.DreamUI.ParallelGeometryRefreshMin"), TEXT("r.DreamUI.CanvasRayIndexMinVisuals")})
	{
		if (const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(CVar))
			Json->SetNumberField(CVar, Var->GetFloat());
	}
	Json->SetStringField(TEXT("method"), TEXT("Wall intervals between actor ticks. Nearest-rank percentiles. CPU and GPU timings can overlap. Zero GPU samples are unavailable."));
	FString Csv = TEXT("round,space,motion,sweep,frame,wall_ms,animation_ms,game_ms,render_ms,gpu_ms\n");
	FString Summary = TEXT("round,space,canvases,motion,sweep,fps,mean_ms,p50_ms,p95_ms,p99_ms,worst_ms,animation_ms,game_ms,render_ms,gpu_ms,batches,vertices,upload_kib,manager_ms,submit_ms,record_ms,build_ms,probe_clicks,sweep_hits,row_batch_flushes,texture_updates,section_patches,process_mib,peak_process_mib,texture_commands,texture_regions,texture_region_kib,geometry_copies,rebuilds,refreshes,ray_queries,ray_visuals,ray_tested,ray_candidates,ray_builds,ray_reuses,ray_refits,ray_fallbacks,ray_gather_ms,instances,instance_draws,instance_sections,instance_fallbacks,instance_kib,gpu_animated\n");
	TArray<TSharedPtr<FJsonValue>> Rows;
	for (const FGalleryResult& Result : Results)
	{
		const FGalleryCase& Case = Result.Workload;
		const FGalleryLiveStats& S = Result.Stats;
		auto Row = MakeShared<FJsonObject>();
		Row->SetNumberField(TEXT("round"), Case.Round);
		Row->SetStringField(TEXT("space"), Name(Case.Space));
		Row->SetNumberField(TEXT("canvases"), Result.Canvases);
		Row->SetStringField(TEXT("motion"), Name(Case.Motion));
		Row->SetBoolField(TEXT("sweep"), Case.bSweep);
		Row->SetNumberField(TEXT("frames"), Result.Frames.Num());
		Row->SetNumberField(TEXT("probeClicks"), Result.ProbeClicks);
		Row->SetNumberField(TEXT("sweepHits"), Result.SweepHits);
		Row->SetNumberField(TEXT("rowBatchFlushes"), Result.BatchFlushes);
		Row->SetNumberField(TEXT("dataTextureUpdates"), S.ChangedRows);
		Row->SetNumberField(TEXT("sectionPatches"), S.SectionPatches);
		Row->SetNumberField(TEXT("buildMs"), Result.BuildMs);
		Row->SetNumberField(TEXT("processMiB"), Result.ProcessMiB);
		Row->SetNumberField(TEXT("peakProcessMiB"), Result.PeakProcessMiB);
		Row->SetNumberField(TEXT("fps"), S.Fps);
		Row->SetNumberField(TEXT("meanMs"), S.FrameMs);
		Row->SetNumberField(TEXT("p50Ms"), S.P50);
		Row->SetNumberField(TEXT("p95Ms"), S.P95);
		Row->SetNumberField(TEXT("p99Ms"), S.P99);
		Row->SetNumberField(TEXT("worstMs"), S.Worst);
		Row->SetNumberField(TEXT("animationMs"), S.Animation);
		Row->SetNumberField(TEXT("gameMs"), S.Game);
		Row->SetNumberField(TEXT("renderMs"), S.Render);
		Row->SetNumberField(TEXT("gpuSamples"), S.GpuSamples);
		if (S.GpuSamples) Row->SetNumberField(TEXT("gpuMs"), S.Gpu);
		else Row->SetField(TEXT("gpuMs"), MakeShared<FJsonValueNull>());
		Row->SetNumberField(TEXT("batches"), S.Batches);
		Row->SetNumberField(TEXT("vertices"), S.Vertices);
		Row->SetNumberField(TEXT("uploadKiB"), S.UploadKiB);
		Row->SetNumberField(TEXT("managerMs"), S.ManagerTick);
		Row->SetNumberField(TEXT("submitMs"), S.Submit);
		Row->SetNumberField(TEXT("recordMs"), S.Record);
		Row->SetNumberField(TEXT("textureCommands"), S.TextureCommands);
		Row->SetNumberField(TEXT("textureRegions"), S.TextureRegions);
		Row->SetNumberField(TEXT("textureRegionKiB"), S.TextureKiB);
		Row->SetNumberField(TEXT("geometryCopies"), S.GeometryCopies);
		Row->SetNumberField(TEXT("rebuilds"), S.Rebuilds);
		Row->SetNumberField(TEXT("refreshes"), S.Refreshes);
		Row->SetNumberField(TEXT("instances"), S.Instances);
		Row->SetNumberField(TEXT("instanceDraws"), S.InstanceDraws);
		Row->SetNumberField(TEXT("instanceSections"), S.InstanceSections);
		Row->SetNumberField(TEXT("instanceFallbacks"), S.InstanceFallbacks);
		Row->SetNumberField(TEXT("instanceKiB"), S.InstanceKiB);
		Row->SetNumberField(TEXT("gpuAnimated"), S.GpuAnimated);
		Row->SetNumberField(TEXT("rayQueries"), S.RayQueries);
		Row->SetNumberField(TEXT("rayVisuals"), S.RayVisuals);
		Row->SetNumberField(TEXT("rayTested"), S.RayTested);
		Row->SetNumberField(TEXT("rayCandidates"), S.RayCandidates);
		Row->SetNumberField(TEXT("rayBuilds"), S.RayBuilds);
		Row->SetNumberField(TEXT("rayReuses"), S.RayReuses);
		Row->SetNumberField(TEXT("rayRefits"), S.RayRefits);
		Row->SetNumberField(TEXT("rayFallbacks"), S.RayFallbacks);
		Row->SetNumberField(TEXT("rayGatherMs"), S.RayGatherMs);
		Rows.Add(MakeShared<FJsonValueObject>(Row));
		Summary += FString::Printf(TEXT("%d,%s,%d,%s,%d,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%s,%.2f,%.2f,%.2f,%.5f,%.5f,%.5f,%.3f,%d,%d,%d,%.3f,%.3f,%.2f,%.2f"),
			Case.Round, Name(Case.Space), Result.Canvases, Name(Case.Motion), int32(Case.bSweep),
			S.Fps, S.FrameMs, S.P50, S.P95, S.P99, S.Worst, S.Animation, S.Game, S.Render,
			S.GpuSamples ? *FString::Printf(TEXT("%.5f"), S.Gpu) : TEXT(""), S.Batches, S.Vertices, S.UploadKiB,
			S.ManagerTick, S.Submit, S.Record, Result.BuildMs, Result.ProbeClicks, Result.SweepHits, Result.BatchFlushes, S.ChangedRows, S.SectionPatches,
			Result.ProcessMiB, Result.PeakProcessMiB);
		Summary += FString::Printf(TEXT(",%.3f,%.3f,%.3f,%.3f,%.3f,%.3f"),
			S.TextureCommands, S.TextureRegions, S.TextureKiB, S.GeometryCopies, S.Rebuilds, S.Refreshes);
		Summary += FString::Printf(TEXT(",%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.6f"),
			S.RayQueries, S.RayVisuals, S.RayTested, S.RayCandidates, S.RayBuilds, S.RayReuses,
			S.RayRefits, S.RayFallbacks, S.RayGatherMs);
		Summary += FString::Printf(TEXT(",%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n"),
			S.Instances, S.InstanceDraws, S.InstanceSections, S.InstanceFallbacks, S.InstanceKiB, S.GpuAnimated);
		for (int32 Index = 0; Index < Result.Frames.Num(); ++Index)
		{
			const auto& Frame = Result.Frames[Index];
			Csv += FString::Printf(TEXT("%d,%s,%s,%d,%d,%.6f,%.6f,%.6f,%.6f,%s\n"),
				Case.Round, Name(Case.Space), Name(Case.Motion), int32(Case.bSweep), Index, Frame.WallMs,
				Frame.AnimationMs, Frame.GameMs, Frame.RenderMs,
				Frame.GpuMs > 0 ? *FString::Printf(TEXT("%.6f"), Frame.GpuMs) : TEXT(""));
		}
	}
	Json->SetArrayField(TEXT("results"), Rows);
	FString Body;
	const auto Writer = TJsonWriterFactory<>::Create(&Body);
	const auto Utf8 = FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
	return FJsonSerializer::Serialize(Json, Writer)
		&& FFileHelper::SaveStringToFile(Csv, *(Directory / TEXT("frames.csv")), Utf8)
		&& FFileHelper::SaveStringToFile(Summary, *(Directory / TEXT("summary.csv")), Utf8)
		&& FFileHelper::SaveStringToFile(Body, *(Directory / TEXT("report.json")), Utf8);
}
