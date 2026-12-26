#include "GalleryButtonWall.h"
#include "GallerySession.h"
#include "GalleryShowcase.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Core/Components/DreamCanvas.h"
#include "Core/Components/DreamRectBlock.h"
#include "Core/Components/DreamWidget.h"
#include "Core/DreamScreenUISubsystem.h"
#include "Core/DreamUIDrawCall.h"
#include "Core/DreamUIManager.h"
#include "Core/DreamUserWidget.h"
#include "DreamUIBPLibrary.h"
#include "DreamUIRender/DreamUIBaseShaders.h"
#include "SceneInterface.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/DreamUIInputSubsystem.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/UIButton.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "HAL/IConsoleManager.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogButtonField, Log, All);

AGalleryGameMode::AGalleryGameMode()
{
	DefaultPawnClass = nullptr;
}

AGalleryButtonWall::AGalleryButtonWall()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BoardOrigin")));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
}

void AGalleryButtonWall::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer || FParse::Param(FCommandLine::Get(), TEXT("DreamXRSmoke")))
	{
		// The three-target input test owns its camera. Never overlay the wall on that scene.
		SetActorTickEnabled(false);
		return;
	}
	Session = MakeShared<FGallerySession>(*this);
}

void AGalleryButtonWall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Session) return;
	if (!Session->bReady)
	{
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (!PC || !PC->IsLocalController()) return;
		FIntPoint Size;
		PC->GetViewportSize(Size.X, Size.Y);
		if (Size.X < 64 || Size.Y < 64) return;
		if (!Session->Start(PC))
		{
			UE_LOG(LogButtonField, Error, TEXT("Failed to create DreamGUI Gallery"));
			SetActorTickEnabled(false);
			if (FParse::Param(FCommandLine::Get(), TEXT("GalleryExit")) && !GIsEditor)
				FPlatformMisc::RequestExitWithStatus(false, 2);
		}
		return;
	}
	Session->Tick(DeltaSeconds);
}

void AGalleryButtonWall::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Session) Session->Shutdown();
	Session.Reset();
	Super::EndPlay(Reason);
}

void AGalleryButtonWall::ShowExhibit(EGalleryPage Destination)
{
	if (Destination > EGalleryPage::Workshop) return;
	if (!Session || !Session->bReady) { InitialExhibit = Destination; return; }
	if (!Session->Showcase || Session->Running()) return;
	Session->Showcase->bHelp = false;
	Session->Showcase->Go(Destination);
}

EGalleryPage AGalleryButtonWall::GetCurrentExhibit() const
{
	if (!Session || !Session->bReady) return InitialExhibit;
	return Session->Showcase ? Session->Showcase->Page : EGalleryPage::Buttons;
}

void AGalleryButtonWall::SelectSpace(EGallerySpace NewSpace)
{
	if (Session && Session->bReady && !Session->Running()) Session->Queue(static_cast<EGalleryAction>(NewSpace));
}

void AGalleryButtonWall::SelectMotion(EGalleryMotion NewMotion)
{
	if (Session && Session->bReady && !Session->Running())
		Session->Queue(static_cast<EGalleryAction>(int32(EGalleryAction::Wave) + int32(NewMotion)));
}

void AGalleryButtonWall::ToggleComparison()
{
	if (Session && Session->bReady) Session->Queue(EGalleryAction::Compare);
}

int32 AGalleryButtonWall::GetButtonCount() const
{
	return Session ? Session->Tiles.Num() : 0;
}

bool FGallerySession::Start(APlayerController* PC)
{
	using namespace GalleryLayout;
	Player = PC;
	const TCHAR* Args = FCommandLine::Get();
	PerCaseFrames = Owner.SampleFrames;
	WarmFrames = Owner.WarmupFrames;
	FParse::Value(Args, TEXT("GalleryFrames="), PerCaseFrames);
	FParse::Value(Args, TEXT("GalleryWarmup="), WarmFrames);
	FParse::Value(Args, TEXT("GalleryRounds="), TotalRounds);
	FParse::Value(Args, TEXT("GalleryMode="), OnlyMode);
	PerCaseFrames = FMath::Clamp(PerCaseFrames, 10, 6000);
	WarmFrames = FMath::Clamp(WarmFrames, 5, 1200);
	TotalRounds = FMath::Clamp(TotalRounds, 1, 10);
	OnlyMode.ToLowerInline();
	bCommandLine = FParse::Param(Args, TEXT("GalleryRun"));
	bMovie = FParse::Param(Args, TEXT("GalleryMovie"));
	bTour = !bCommandLine && !GIsEditor && (bMovie || FParse::Param(Args, TEXT("GalleryTour")));
	bExit = FParse::Param(Args, TEXT("GalleryExit")) && !GIsEditor;
	bShots = FParse::Param(Args, TEXT("GalleryShots"));
	if (bCommandLine && bExit && FParse::Param(Args, TEXT("GalleryNoCanvasRayIndex")))
	{
		if (auto* Switch = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DreamUI.CanvasRayIndexMinVisuals")))
			Switch->Set(0, ECVF_SetByCommandline);
	}
	bNoLayers = FParse::Param(Args, TEXT("GalleryNoLayers"));
	bBatchRows = Owner.bBatchRectWrites;
	if (FParse::Param(Args, TEXT("GalleryBatchRows"))) bBatchRows = true;
	if (FParse::Param(Args, TEXT("GalleryImmediate"))) bBatchRows = false;
	FString Requested;
	FParse::Value(Args, TEXT("GalleryRenderer="), Requested);
	if (Requested.Equals(TEXT("Gpu"), ESearchCase::IgnoreCase)) Renderer = EGalleryRenderer::Gpu;
	else if (Requested.Equals(TEXT("Instanced"), ESearchCase::IgnoreCase)) Renderer = EGalleryRenderer::Instanced;
	else if (!Requested.IsEmpty() && !Requested.Equals(TEXT("Mesh"), ESearchCase::IgnoreCase))
	{
		UE_LOG(LogButtonField, Error, TEXT("Unknown GalleryRenderer %s"), *Requested);
		return false;
	}
	bHudVisible = !FParse::Param(Args, TEXT("GalleryNoHUD"));
	bTilt = Owner.bTiltWorld || FParse::Param(Args, TEXT("GalleryTilt"));
	Space = Owner.StartSpace;
	if (OnlyMode == TEXT("screen")) Space = EGallerySpace::Screen;
	if (OnlyMode == TEXT("world")) Space = EGallerySpace::World;
	if (OnlyMode == TEXT("split")) Space = EGallerySpace::Split;
	Motion = Owner.StartMotion;
	FString Style;
	FParse::Value(Args, TEXT("GalleryMotion="), Style);
	if (Style.Equals(TEXT("wave"), ESearchCase::IgnoreCase)) Motion = EGalleryMotion::Wave;
	else if (Style.Equals(TEXT("spin"), ESearchCase::IgnoreCase)) Motion = EGalleryMotion::Spin;
	if (Style.Equals(TEXT("color"), ESearchCase::IgnoreCase)) Motion = EGalleryMotion::Color;
	if (Style.Equals(TEXT("still"), ESearchCase::IgnoreCase)) Motion = EGalleryMotion::Still;

	bool bHeadsetPackage = false;
	if (GConfig) GConfig->GetBool(TEXT("DreamGUI.Gallery"), TEXT("StartInXR"), bHeadsetPackage, GEngineIni);
	bSpatialPreview = FParse::Param(Args, TEXT("GalleryXRPreview"));
	bool bXRInspection = false;
	if (GConfig) GConfig->GetBool(TEXT("DreamGUI.Gallery"), TEXT("StartInInspectionXR"), bXRInspection, GEngineIni);
	const bool bWall = bSpatialPreview || FParse::Param(Args, TEXT("GalleryXRWall"));
	bool bBootWorkshop=false;
	if (GConfig) GConfig->GetBool(TEXT("DreamGUI.Gallery"),TEXT("StartInWorkshopXR"),bBootWorkshop,GEngineIni);
	bWorkshopXRPreview = FParse::Param(Args,TEXT("GalleryWorkshopXRPreview"));
	bWorkshopXR = !bWall && !bCommandLine && !bTour && (bWorkshopXRPreview ||
		FParse::Param(Args,TEXT("GalleryWorkshopXR")) || (bBootWorkshop && !FParse::Param(Args,TEXT("GalleryLabXR"))));
	bLabXR = !bWorkshopXR && !bWall && !bCommandLine && !bTour && (bXRInspection || FParse::Param(Args,TEXT("GalleryLabXR")));
	bSpatial = bWall || (bHeadsetPackage && !bLabXR && !bWorkshopXR);
	// Interactive devices use the renderer's actual shader and runtime eligibility.
	// Historical command-line runs keep the ordinary mesh unless a path was specified.
	const FSceneInterface* Scene = Owner.GetWorld()->Scene;
	if (!bCommandLine && !bTour && Requested.IsEmpty() && Scene
		&& FDreamUIRectVS::SupportsRuntime(Scene->GetShaderPlatform(), Scene->GetFeatureLevel()))
		Renderer = EGalleryRenderer::Gpu;
	if (bSpatial)
	{
		if (bCommandLine || bTour)
		{
			UE_LOG(LogButtonField, Error, TEXT("XR wall cannot run a monocular screen-space benchmark"));
			return false;
		}
		Space = EGallerySpace::World;
		if (Style.IsEmpty()) Motion = EGalleryMotion::Still;
		bHudVisible = bTilt = false;
	}
	if (bTour)
	{
		Space = EGallerySpace::Screen;
		Motion = EGalleryMotion::Wave;
		bTilt = false;
		bHudVisible = true;
		PerCaseFrames = 30;
		WarmFrames = 15;
		TotalRounds = 1;
	}
	UWorld* World = Owner.GetWorld();
	FActorSpawnParameters Spawn;
	Spawn.ObjectFlags |= RF_Transient;
	Camera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Spawn);
	if (!Camera.IsValid()) return false;
	UCameraComponent* Lens = Camera->GetCameraComponent();
	Lens->bConstrainAspectRatio = false;
	Lens->bLockToHmd = bLabXR || (bSpatial && !bSpatialPreview) || (bWorkshopXR && !bWorkshopXRPreview);
	Lens->bUsePawnControlRotation = false;
	Lens->bOverrideAspectRatioAxisConstraint = true;
	Lens->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
	Lens->SetFieldOfView(90.f);
	PC->SetViewTarget(Camera.Get());
	PC->SetShowMouseCursor(!bCommandLine && !bTour && !bSpatial && !bLabXR && !bWorkshopXR);
	FInputModeGameAndUI Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false);
	PC->SetInputMode(Mode);

	UDreamScreenUISubsystem* Scenes = World->GetSubsystem<UDreamScreenUISubsystem>();
	UDreamUIInputSubsystem* Events = UDreamUIInputSubsystem::Get(World);
	if (!Scenes || !Events) return false;
	Screen = Scenes->GetOrCreateScreenRoot(PC);
	UDreamCanvas* Canvas = Scenes->GetScreenCanvas(PC);
	if (!Screen || !Canvas) return false;
	Canvas->SetReferenceResolution(FVector2D(DesignW, DesignH));
	Canvas->SetScreenMatchMode(EDreamCanvasScreenMatchMode::Shrink);
	Canvas->SetScaleMode(EDreamCanvasScaleMode::ScaleWithScreenSize);
	Events->EnsureInteractionForPlayer(0, EDreamInteractionKind::World);
	Input = Events->GetOrCreateUser(0);
	if (!Input.IsValid()) return false;

	FIntPoint Size;
	PC->GetViewportSize(Size.X, Size.Y);
	Resize(Size);
	if (!bSpatial)
	{
		if (!bCommandLine && !bTour) Showcase = MakeShared<FGalleryShowcase>(*this);
		BuildOverlay();
		if (!Owner.Overlay) return false;
		Owner.Overlay->SetShown(bHudVisible);
	}
	SetupRowBatching();
	if (!Manager.IsValid())
	{
		UE_LOG(LogButtonField, Error, TEXT("No UI manager for the gallery world."));
		return false;
	}
	bReady = true;
	// XR must be able to submit frames before the first allocation-heavy UI work.
	if (bSpatial) return true;
	if (Showcase) return Showcase->Start(Args);
	if (bCommandLine) BeginComparison();
	else SelectSpace(Space);
	UpdateOverlay(true);
	return bFieldBuilt || Running();
}

void FGallerySession::Resize(FIntPoint Pixels)
{
	using namespace GalleryLayout;
	Viewport = Pixels;
	if (Pixels.X < 1 || Pixels.Y < 1 || bSpatialAnchored) return;
	// In a 90-degree horizontal camera at X=960 one design unit covers width / 1920 pixels.
	// Fit the same 16:9 rectangle as the overlay, even in a narrow PIE viewport.
	const double Factor = Fit(Pixels) * DesignW / Pixels.X;
	const FVector2D Offset = Centre() * Factor;
	const bool Tilted = bTilt && Space != EGallerySpace::Screen;
	const double Scale = Factor * (Tilted ? 0.69 : 1.0);
	const FRotator Rotation = Tilted ? FRotator(7, 19, -4) : FRotator::ZeroRotator;
	Owner.SetActorTransform(FTransform(Rotation, FVector(DesignW * .5, Offset.X, Offset.Y), FVector(Scale)));
}

void FGallerySession::SelectSpace(EGallerySpace NewSpace)
{
	const bool bRetiringSplit = bFieldBuilt && Space == EGallerySpace::Split;
	DropField();
	if (bRetiringSplit && GEngine && !GIsEditor)
	{
		// Each independent canvas owns its own clip and property textures. Request the
		// standalone game's next end-of-frame purge before the new layout warms up.
		// Never ask PIE to collect other editor worlds on behalf of this sample.
		GEngine->ForceGarbageCollection(true);
	}
	Space = NewSpace;
	Resize(Viewport);
	const double Start = FPlatformTime::Seconds();
	bFieldBuilt = BuildField();
	LastBuildMs = (FPlatformTime::Seconds() - Start) * 1000.;
	UE_LOG(LogButtonField, Display, TEXT("Field space=%s buttons=%d canvases=%d buildMs=%.3f"), GalleryTiming::Name(Space), Tiles.Num(), CanvasCount(), LastBuildMs);
	if (!bFieldBuilt) { Failure(TEXT("The grid could not be built")); return; }
	LiveFrames.Reset();
	Plot.Reset();
	LastLive = {};
	HudStats = DreamUIRenderStats::TakeSnapshot(false);
	PreviousTick = 0;
	bRepaint = true;
	Paint(0);
}

const TCHAR* FGallerySession::RendererName() const
{
	if (Renderer == EGalleryRenderer::Gpu) return TEXT("Gpu");
	return Renderer == EGalleryRenderer::Mesh ? TEXT("Mesh") : TEXT("Instanced");
}

void FGallerySession::CycleRenderer()
{
	if (!bFieldBuilt || Running()) return;
	Animation.Reset();
	Renderer = Renderer == EGalleryRenderer::Mesh ? EGalleryRenderer::Instanced :
		Renderer == EGalleryRenderer::Instanced ? EGalleryRenderer::Gpu : EGalleryRenderer::Mesh;
	for (const FGalleryTile& Tile : Tiles)
	{
		Tile.Face->SetUseRectInstancing(Renderer != EGalleryRenderer::Mesh);
	}
	if (!BindAnimation()) { Failure(TEXT("Could not bind the animation group")); return; }
	bRepaint = true;
	LiveFrames.Reset();
	Plot.Reset();
	PreviousTick = 0;
	UE_LOG(LogButtonField, Display, TEXT("Gallery renderer %s"), RendererName());
}

void FGallerySession::SelectMotion(EGalleryMotion NewMotion)
{
	Motion = NewMotion;
	bPaused = false;
	bRepaint = true;
}

void FGallerySession::DropField()
{
	RetireProbe();
	bFieldBuilt = false;
	Animation.Reset();
	Grid = nullptr;
	Hovered = Pressed = LastHit = INDEX_NONE;
	RippleAge = 99;
	Tiles.Reset();
	for (UDreamWidget* Root : Owner.CanvasRoots)
	{
		if (IsValid(Root) && Root->HasRegistered()) Root->DestroyWidget();
	}
	Owner.CanvasRoots.Reset();
}

void FGallerySession::Shutdown()
{
	if (Showcase) { Showcase->Shutdown(); Showcase.Reset(); }
	CloseRegion();
	StopRowBatching();
	DropField();
	if (IsValid(Owner.Overlay) && Owner.Overlay->HasRegistered()) Owner.Overlay->DestroyWidget();
	Owner.Overlay = nullptr;
	if (Camera.IsValid()) Camera->Destroy();
}

bool FGallerySession::BuildField(int32 End)
{
	using namespace GalleryLayout;
	TRACE_CPUPROFILER_EVENT_SCOPE(Gallery_BuildField);
	UWorld* World = Owner.GetWorld();
	auto WorldRoot = [this, World](const FString& Name, FVector2D Size)
	{
		UDreamWidget* Root = UDreamUIBPLibrary::ConstructWidget(World, Name, nullptr);
		if (!Root) return static_cast<UDreamWidget*>(nullptr);
		Owner.CanvasRoots.Add(Root);
		Root->SetSizeDelta(Size);
		UDreamCanvas* Canvas = Root->AddComponent<UDreamCanvas>();
		Canvas->SetRenderMode(EDreamRenderMode::WorldSpace_DreamUI);
		Canvas->SetBlendDepth(0.0f);
		return UDreamUIBPLibrary::AttachWidgetToSceneComponent(Root, Owner.GetRootComponent()) ? Root : nullptr;
	};
	const int32 First = Tiles.Num();
	if (End <= First || End > Count || (First && (!bSpatial || !Grid))) return false;
	UDreamWidget* Parent = Screen;
	if (Space == EGallerySpace::World && !First)
	{
		Parent = WorldRoot(TEXT("WorldField"), FVector2D(Width, Height + (bSpatial ? 160. : 0.)));
		if (!Parent) return false;
	}
	if (!First && Space != EGallerySpace::Split)
	{
		Grid = NewObject<UDreamWidget>(Parent, NAME_None, RF_Transient);
		Grid->SetDisplayName(TEXT("ButtonMatrix"));
		Grid->SetSizeDelta(FVector2D(Width, Height));
		Grid->SetParentBeforeRegister(Parent);
		Grid->SetAnchoredPosition(Space == EGallerySpace::Screen ? Centre() : FVector2D::ZeroVector);
		if (Space == EGallerySpace::Screen) Owner.CanvasRoots.Add(Grid);
		if (bSpatial)
		{
			// Keep the whole matrix visible and non-interactive during construction.
			Grid->SetVisibility(EDreamWidgetVisibility::HitTestInvisible);
			RegisterDreamWidgetHierarchy(Grid);
			if (!StartSpatial()) return false;
		}
	}
	UDreamWidget* TileParent = Grid;
	double BandY = 0.;
	if (bSpatial)
	{
		constexpr int32 PerBand = Columns * SpatialBandRows;
		const int32 Band = First / PerBand;
		if (!Grid || End > (Band + 1) * PerBand) return false;
		BandY = (0.5 * (Rows - SpatialBandRows) - Band * SpatialBandRows) * Pitch;
		if (First % PerBand == 0)
		{
			// Nested canvases share the same world root and pose. Finished bands
			// keep their instance streams when new rows or live glyphs are added.
			auto* Strip = NewObject<UDreamWidget>(Grid, NAME_None, RF_Transient);
			Strip->SetSizeDelta(FVector2D(Width, SpatialBandRows * Pitch));
			Strip->SetParentBeforeRegister(Grid);
			Strip->SetAnchoredPosition(FVector2D(0., BandY));
			Strip->AddComponent<UDreamCanvas>();
			RegisterDreamWidgetHierarchy(Strip);
		}
		if (Grid->GetChildren().Num() != Band + 1) return false;
		TileParent = Grid->GetChildren().Last();
	}
	// Exactly one visual and one UIButton behaviour per cell. Only the canvas ownership changes.
	Tiles.Reserve(Count);
	if (Space == EGallerySpace::Split) Owner.CanvasRoots.Reserve(Count);
	const FVector2D Size(9.1, 6.3);
	const TWeakPtr<FGallerySession> Weak = AsShared();
	for (int32 Index = First; Index < End; ++Index)
	{
		const FVector2D Spot = At(Index);
		const FString Name = FString::Printf(TEXT("B%05d"), Index + 1);
		UDreamWidget* Tile = nullptr;
		if (TileParent)
		{
			Tile = NewObject<UDreamWidget>(TileParent, NAME_None, RF_Transient);
			Tile->SetDisplayName(Name);
			Tile->SetSizeDelta(Size);
			Tile->SetParentBeforeRegister(TileParent);
			Tile->SetAnchoredPosition(FVector2D(Spot.X, Spot.Y - BandY));
		}
		else
		{
			Tile = WorldRoot(Name, Size);
			if (!Tile) return false;
			Tile->SetRelativeLocation(FVector(0, Spot.X, Spot.Y));
		}

		if (bNoLayers) Tile->SetRenderLayerMode(EDreamWidgetRenderLayer::Never);
		UDreamRectBlock* Face = Tile->CreateNewVisual<UDreamRectBlock>();
		Face->SetCornerRadiusUnitMode(EDreamRectBlockUnitMode::Value);
		Face->SetCornerRadius(FVector4(1.65, 1.65, 1.65, 1.65));
		Face->SetRaycastTarget(true);
		Face->SetUseRectInstancing(Renderer != EGalleryRenderer::Mesh);
		UUIButton* Button = Tile->AddComponent<UUIButton>();
		Button->SetAnimDuration(0.f);
		Button->SetUseFocusRing(false);
		Button->GetOnClickEvent().AddLambda([Weak, Index]() { if (const auto S = Weak.Pin()) S->Click(Index); });
		Button->GetOnHoveredEvent().AddLambda([Weak, Index]() { if (const auto S = Weak.Pin()) S->Hover(Index, true); });
		Button->GetOnUnhoveredEvent().AddLambda([Weak, Index]() { if (const auto S = Weak.Pin()) S->Hover(Index, false); });
		Button->GetOnPressedEvent().AddLambda([Weak, Index]() { if (const auto S = Weak.Pin()) S->Press(Index, true); });
		Button->GetOnReleasedEvent().AddLambda([Weak, Index]() { if (const auto S = Weak.Pin()) S->Press(Index, false); });

		const float X = float(Spot.X / 440.);
		const float Y = float(Spot.Y / 440.);
		const float Swell = 1.45f * FMath::Sin(2.1f * X - 1.7f * Y) + .7f * FMath::Sin(3.4f * Y + 2.05f * X);
		const float Phase = 4.6f * X - 4.0f * Y + Swell + 1.45f * FMath::Cos(X * 2.5f + Y);
		const float Bias = .5f + .5f * FMath::Cos(2.9f * X + 1.5f * Y + .4f);
		Tiles.Add({ Tile, Face, Phase, 17.f * FMath::Cos(2.1f * X - 1.7f * Y) + 32.f * Y, Bias });
	}
	if (Grid && !bSpatial) RegisterDreamWidgetHierarchy(Grid);
	// Registration chooses the visual as the selectable's default transition target.
	// This wall already owns hover, focus-independent tint and the ripple. A focus
	// change after release must not overwrite the previous tile on a paused field.
	for (int32 Index = First; Index < End; ++Index)
	{
		const auto& Tile = Tiles[Index];
		if (bSpatial) RegisterDreamWidgetHierarchy(Tile.Widget);
		UUIButton* Button = Tile.Widget->GetComponent<UUIButton>();
		if (!Button) return false;
		Button->SetTransitionTarget(nullptr);
	}
	if (Space == EGallerySpace::Screen && IsValid(Owner.Overlay)) Owner.Overlay->SetAsLastSibling();
	if (!BindAnimation(First)) return false;
	if (End < Count) return bSpatial;
	if (bSpatial) Grid->SetVisibility(EDreamWidgetVisibility::Visible);
	return VerifyPopulation() == Count;
}

int32 FGallerySession::VerifyPopulation() const
{
	int32 Valid = 0;
	for (const FGalleryTile& Tile : Tiles)
	{
		if (IsValid(Tile.Widget) && Tile.Widget->HasRegistered() && Tile.Widget->GetComponent<UUIButton>()
			&& Tile.Widget->GetRootCanvas() && IsValid(Tile.Face) && Tile.Face->GetRaycastTarget())
		{
			const auto Mode = Tile.Widget->GetRootCanvas()->GetRenderMode();
			const auto Expected = Space == EGallerySpace::Screen ? EDreamRenderMode::ScreenSpaceOverlay : EDreamRenderMode::WorldSpace_DreamUI;
			if (Mode == Expected) ++Valid;
		}
	}
	return Valid;
}

int32 FGallerySession::VerifyDrawnFaces() const
{
	// Registration and a non-empty canvas are not sufficient: prove each workload face is
	// present in the mesh lists rather than counting unrelated instrument-panel vertices.
	TSet<const UDreamCanvas*> Canvases;
	TSet<const UDreamVisual*> Faces;
	for (const FGalleryTile& Tile : Tiles)
	{
		const UDreamCanvas* Canvas = Tile.Widget->GetRenderCanvas();
		if (!Canvas || Canvases.Contains(Canvas)) continue;
		Canvases.Add(Canvas);
		for (const FDreamUIDrawCall& Call : Canvas->GetCurrentDrawCalls())
		{
			for (const auto& Weak : Call.BatchMeshVisualArray)
			{
				if (const auto* Visual = Weak.Get()) Faces.Add(Visual);
			}
		}
	}
	int32 Matches = 0;
	for (const FGalleryTile& Tile : Tiles)
	{
		Matches += Faces.Remove(Tile.Face);
	}
	const int32 ExpectedLists = bSpatial ? GalleryLayout::SpatialBandCount : CanvasCount();
	return Canvases.Num() == ExpectedLists ? Matches : 0;
}

int32 FGallerySession::CanvasCount() const
{
	return Owner.CanvasRoots.Num();
}
