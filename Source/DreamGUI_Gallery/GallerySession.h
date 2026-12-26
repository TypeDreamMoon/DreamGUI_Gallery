#pragma once

#include "GalleryButtonWall.h"
#include "GalleryLayout.h"
#include "GalleryTiming.h"
#include "Event/DreamBaseRaycaster.h"

class FDreamRectAnimation;
struct FGalleryShowcase;
class ACameraActor;
class UDreamCanvas;
class UDreamUIManagerWorldSubsystem;
class UDreamRectBlock;
class UDreamXRPointerComponent;
class UDreamText;
class UDreamUIInputUser;
class UDreamUIFontData_BaseObject;

struct FGalleryTile
{
	UDreamWidget* Widget;
	UDreamRectBlock* Face;
	float Phase;
	float Tangent;
	float Bias;
	FColor Base = FColor::White;
};

enum class EGalleryRenderer : uint8
{
	Mesh, Instanced, Gpu
};

enum class EGalleryAction : uint8
{
	Screen, World, Split, Wave, Spin, Still, Color, Pause, Compare, Tilt, RowWrites, Results, Renderer
};

struct FGalleryPill
{
	EGalleryAction Action;
	UDreamRectBlock* Face;
	UDreamText* Label;
};

enum class EGalleryStep : uint8
{
	Interactive, Switch, Check, Warmup, Measure, Save, Done, Failed
};

struct FGallerySession : public TSharedFromThis<FGallerySession>
{
	explicit FGallerySession(AGalleryButtonWall& InOwner) : Owner(InOwner) {}

	AGalleryButtonWall& Owner;
	TSharedPtr<FGalleryShowcase> Showcase;
	TWeakObjectPtr<APlayerController> Player;
	TWeakObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<UDreamUIInputUser> Input;
	UDreamWidget* Screen = nullptr;
	UDreamWidget* Grid = nullptr;
	FIntPoint Viewport = FIntPoint::ZeroValue;
	TArray<FGalleryTile> Tiles;
	TArray<FColor> Palette;
	EGalleryRenderer Renderer = EGalleryRenderer::Mesh;
	TSharedPtr<FDreamRectAnimation> Animation;
	bool BindAnimation(int32 First = 0);
	bool PaintAnimation(float Clock, bool bPulse);
	void CycleRenderer();
	const TCHAR* RendererName() const;
	EGallerySpace Space = EGallerySpace::Screen;
	EGalleryMotion Motion = EGalleryMotion::Wave;
	bool bReady = false;
	bool bPaused = false;
	bool bRestorePause = false;
	bool bRestoreTilt = false;
	bool bTilt = false;
	bool bRepaint = false;
	int32 Hovered = INDEX_NONE;
	int32 Pressed = INDEX_NONE;
	int32 LastHit = INDEX_NONE;
	int32 Clicks = 0;
	FVector2D Ripple = FVector2D::ZeroVector;
	double RippleAge = 99.0;
	double Time = 0.0;
	double LastBuildMs = 0.0;
	double PreviousTick = 0.0;
	double LastUpdateMs = 0.0;

	// The instrument panel is a separate screen layer and never owns a workload button.
	TMap<FName, UDreamText*> Labels;
	TArray<FGalleryPill> Pills;
	TArray<UDreamWidget*> History;
	TWeakObjectPtr<UDreamUIFontData_BaseObject> Bold;
	UDreamWidget* Progress = nullptr;
	UDreamWidget* Scorecard = nullptr;
	void ShowScores();
	void ClearScores();
	UDreamRectBlock* StatusDot = nullptr;
	int32 HoverControl = INDEX_NONE;
	TArray<FGalleryFrame> LiveFrames;
	TArray<double> Plot;
	double NextHud = 0.0;
	EGalleryAction PendingAction = EGalleryAction::Pause;
	bool bAction = false;

	EGalleryStep Step = EGalleryStep::Interactive;
	TArray<FGalleryCase> Cases;
	TArray<FGalleryResult> Results;
	TArray<FGalleryFrame> Samples;
	int32 CaseIndex = 0;
	int32 StepFrame = 0;
	int32 TotalRounds = 1;
	int32 PerCaseFrames = 0;
	int32 WarmFrames = 0;
	int32 VerifiedClicks = 0;
	int32 LastProbeClicks = 0;
	int32 CheckClicks = 0;
	int32 LastAutoIndex = INDEX_NONE;
	int32 SweepHits = 0;
	bool bSpatial = false;
	bool bLabXR = false;
	bool bWorkshopXR = false;
	bool bWorkshopXRPreview = false;
	bool bSpatialPreview = false;
	bool bSpatialAnchored = false;
	bool bSpatialShot = false;
	bool SpatialPressed[2] = {};
	int32 SpatialWarmup = 0;
	int32 SpatialFaces = 0;
	double SpatialBuildStart = 0;
	double SpatialStart = 0;
	double SpatialReport = 0;
	TWeakObjectPtr<UDreamXRPointerComponent> SpatialRays[3];
	TWeakObjectPtr<UDreamText> SpatialStatus;
	void LogSpatialClick(int32 Index) const;
	bool StartSpatial();
	void TickSpatial();

	bool bCommandLine = false;
	bool bTour = false;
	bool bMovie = false;
	EGalleryRenderer TourRenderer = EGalleryRenderer::Mesh;
	int32 TourFrame = 0;
	int32 MovieFrame = 0;
	double ResultsCaptureTime = 0.;
	FString TourDirectory;
	bool IsRecording() const;
	void DriveTour();
	bool bExit = false;
	bool bShots = false;
	bool bHudVisible = true;
	bool bNoLayers = false;
	bool bBatchRows = false;
	TOptional<bool> PreviousBatchOverride;
	uint64 FlushAtStart = 0;
	TWeakObjectPtr<UDreamUIManagerWorldSubsystem> Manager;
	void SetupRowBatching();
	void StopRowBatching();
	bool bFieldBuilt = false;
	bool bRequestExit = false;
	int32 ExitCountdown = 0;
	int32 CapturedCase = INDEX_NONE;
	double StartSeconds = 0.0;
	FString OnlyMode;
	FString OutputFolder;
	FString Error;
	FIntPoint RunSize = FIntPoint::ZeroValue;
	EGallerySpace StartSpace = EGallerySpace::Screen;
	EGalleryMotion StartMotion = EGalleryMotion::Wave;
	FGalleryLiveStats LastLive;
	FDreamCanvasRaycastStats StartRayStats;
	DreamUIRenderStats::FSnapshot StartStats;
	DreamUIRenderStats::FSnapshot HudStats;

	bool Start(APlayerController* PC);
	void Tick(float Seconds);
	void Shutdown();
	void SelectSpace(EGallerySpace NewSpace);
	void SelectMotion(EGalleryMotion NewMotion);
	void Resize(FIntPoint Pixels);
	void DropField();
	bool BuildField(int32 End = GalleryLayout::Count);
	void Paint(double Delta);
	void Click(int32 Index);
	void Hover(int32 Index, bool bEnter);
	void Press(int32 Index, bool bDown);
	void Highlight(int32 Index);
	int32 VerifyPopulation() const;
	int32 VerifyDrawnFaces() const;
	void CloseRegion();
	FString Region;
	int32 CanvasCount() const;
	void BuildOverlay();
	void UpdateOverlay(bool bForce = false);
	void SetLabel(FName Key, const FString& Value);
	void Queue(EGalleryAction Action);
	void HandleControls();
	bool Running() const;
	void BeginComparison();
	void Advance();
	void Failure(const FString& Reason);
	void RetireProbe();
	void Complete();
};
