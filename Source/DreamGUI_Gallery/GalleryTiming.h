#pragma once

#include "GalleryTypes.h"
#include "DreamUIRender/DreamUIRenderStats.h"

struct FGalleryCase
{
	EGallerySpace Space;
	EGalleryMotion Motion;
	bool bSweep;
	int32 Round;
};

struct FGalleryFrame
{
	double WallMs = 0;
	double AnimationMs = 0;
	double GameMs = 0;
	double RenderMs = 0;
	double GpuMs = 0;

	static FGalleryFrame Read(double Wall, double Animation);
};

struct FGalleryLiveStats
{
	double Fps = 0;
	double FrameMs = 0;
	double P50 = 0;
	double P95 = 0;
	double P99 = 0;
	double Worst = 0;
	double Animation = 0;
	double Game = 0;
	double Render = 0;
	double Gpu = 0;
	int32 GpuSamples = 0;
	double Batches = 0;
	double Vertices = 0;
	double ManagerTick = 0;
	double Submit = 0;
	double Record = 0;
	double UploadKiB = 0;
	double ChangedRows = 0;
	double TextureRegions = 0;
	double TextureCommands = 0;
	double TextureKiB = 0;
	double GeometryCopies = 0;
	double Rebuilds = 0;
	double Refreshes = 0;
	double Instances = 0;
	double InstanceDraws = 0;
	double InstanceSections = 0;
	double InstanceFallbacks = 0;
	double InstanceKiB = 0;
	double GpuAnimated = 0;
	double SectionPatches = 0;
	double RayQueries = 0;
	double RayVisuals = 0;
	double RayTested = 0;
	double RayCandidates = 0;
	double RayBuilds = 0;
	double RayReuses = 0;
	double RayRefits = 0;
	double RayFallbacks = 0;
	double RayGatherMs = 0;

	void Calculate(const TArray<FGalleryFrame>& Frames, const DreamUIRenderStats::FSnapshot& Begin,
		const DreamUIRenderStats::FSnapshot& End);
};

struct FGalleryResult
{
	FGalleryCase Workload;
	int32 Canvases;
	double BuildMs;
	int32 ProbeClicks;
	int32 SweepHits;
	int32 BatchFlushes;
	TArray<FGalleryFrame> Frames;
	FGalleryLiveStats Stats;
	double ProcessMiB = 0;
	double PeakProcessMiB = 0;
	FString Renderer = TEXT("Mesh");
};

namespace GalleryTiming
{
	const TCHAR* Name(EGallerySpace Value);
	const TCHAR* Name(EGalleryMotion Value);
	double Percentile(const TArray<double>& Sorted, double Fraction);
	bool Write(const FString& Directory, const TArray<FGalleryResult>& Results, FIntPoint Resolution,
		int32 Warmup, int32 FrameCount, bool bHud, const FString& Failure);
}
