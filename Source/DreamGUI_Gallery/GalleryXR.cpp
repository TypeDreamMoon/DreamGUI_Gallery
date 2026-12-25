#include "GallerySession.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/Components/DreamText.h"
#include "Core/Components/DreamRectAnimation.h"
#include "Event/DreamPointerEventData.h"
#include "Interaction/UIButton.h"
#include "Core/Components/DreamWidget.h"
#include "Core/DreamUserWidget.h"
#include "DreamXRPointerComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "IXRTrackingSystem.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogGalleryXR, Log, All);

void FGallerySession::LogSpatialClick(int32 Index) const
{
	const UUIButton* Button = Tiles[Index].Widget->GetComponent<UUIButton>();
	const UDreamPointerEventData* Event = Button ? Button->GetClickEventData() : nullptr;
	const TCHAR* Source = TEXT("OTHER");
	if (Event)
	{
		const TCHAR* Names[] = { TEXT("LEFT"), TEXT("RIGHT"), TEXT("GAZE") };
		for (int32 I = 0; I < 3; ++I)
		{
			if (SpatialRays[I].IsValid() && SpatialRays[I]->GetXRPointerID() == Event->PointerID)
			{
				Source = Names[I];
				break;
			}
		}
	}
	UE_LOG(LogGalleryXR, Display, TEXT("GALLERY XR click source=%s index=%d count=%d"), Source, Index, Clicks);
}

bool FGallerySession::StartSpatial()
{
	if (Space != EGallerySpace::World || Owner.CanvasRoots.Num() != 1 || !Camera.IsValid()) return false;
	auto* Panel = Owner.CanvasRoots[0].Get();
	auto Label = [&](float Y, float Size, const TCHAR* Caption)
	{
		auto* W = NewObject<UDreamWidget>(Panel, NAME_None, RF_Transient);
		W->SetParentBeforeRegister(Panel);
		W->SetSizeDelta(FVector2D(GalleryLayout::Width, 56.));
		W->SetAnchoredPosition(FVector2D(0, Y));
		auto* Text = W->CreateNewVisual<UDreamText>();
		Text->SetRaycastTarget(false);
		Text->SetFontSize(Size);
		Text->SetColor(FColor(172, 240, 226));
		Text->SetParagraphHorizontalAlignment(EDreamUITextParagraphHorizontalAlign::Center);
		Text->SetText(FText::FromString(Caption));
		RegisterDreamWidgetHierarchy(W);
		return Text;
	};
	SpatialStatus = Label(493.f, 32.f, TEXT("DreamGUI    /    Building the button wall"));
	Label(-493.f, 26.f, TEXT("A    Play / Pause       B    Recenter       Trigger    Ripple       Look for 1 second to click"));
	for (int32 I = 0; I < 3; ++I)
	{
		auto* Ray = NewObject<UDreamXRPointerComponent>(Camera.Get(), NAME_None, RF_Transient);
		Ray->Mode = I == 2 ? EDreamXRPointerMode::Gaze : EDreamXRPointerMode::Controller;
		Ray->Hand = I == 0 ? EDreamXRPointerHand::Left : EDreamXRPointerHand::Right;
		Ray->DwellSeconds = 1.f;
		Camera->AddInstanceComponent(Ray);
		Ray->RegisterComponent();
		if (bSpatialPreview && I == 2) Ray->SetPoseComponent(Camera->GetCameraComponent());
		SpatialRays[I] = Ray;
	}
	return true;
}

void FGallerySession::TickSpatial()
{
	if (bRequestExit || !Camera.IsValid() || !Player.IsValid() || Step == EGalleryStep::Failed) return;
	APlayerController* PC = Player.Get();
	const bool Stereo = GEngine && GEngine->IsStereoscopic3D();
	IXRTrackingSystem* XR = GEngine ? GEngine->XRSystem.Get() : nullptr;
	const bool Tracked = XR && XR->IsHeadTrackingAllowedForWorld(*Owner.GetWorld()) && XR->IsTracking(IXRTrackingSystem::HMDDeviceId);
	if (PC->GetViewTarget() != Camera.Get()) PC->SetViewTarget(Camera.Get());
	// Avoid stalling xrWaitFrame with a cold 10,000-button allocation. Start only
	// after a few tracked submissions, with the wall fixed in tracking space.
	if (!bSpatialAnchored && !bSpatialPreview && (!Stereo || !Tracked)) return;
	if (SpatialWarmup < 6) { ++SpatialWarmup; return; }
	if ((Tracked || bSpatialPreview)
		&& (!bSpatialAnchored || PC->WasInputKeyJustPressed(EKeys::OculusTouch_Right_B_Click) || PC->WasInputKeyJustPressed(EKeys::R)))
	{
		FVector Eye;
		FRotator Look;
		PC->GetPlayerViewPoint(Eye, Look);
		const FRotator Facing(0, Look.Yaw, 0);
		const double Metre = Owner.GetWorld()->GetWorldSettings()->WorldToMeters;
		const double Scale = 2. * Metre / GalleryLayout::Width;
		// Centre a real button under the initial gaze, rather than the gap between two rows.
		const FVector Origin = Eye + Facing.Vector() * (1.7 * Metre) + FVector(0, 0, GalleryLayout::Pitch * .5 * Scale);
		Owner.SetActorTransform(FTransform(Facing, Origin, FVector(Scale)));
		bSpatialAnchored = true;
	}
	if (!bFieldBuilt)
	{
		if (!bSpatialAnchored) return;
		const int32 First = Tiles.Num();
		if (!First) SpatialBuildStart = FPlatformTime::Seconds();
		// Keep the same root, real buttons, registration, and animation group as
		// the synchronous benchmark. Partially initialized rows stay non-interactive.
		if (!BuildField(FMath::Min(First + GalleryLayout::Columns * GalleryLayout::SpatialRowsPerTick, GalleryLayout::Count)))
		{
			Failure(TEXT("Could not register the next XR wall row"));
			return;
		}
		if (Tiles.Num() < GalleryLayout::Count)
		{
			// The group is shared across rows. Seed its palette and pose once so
			// that each new row appears in place before the animation starts.
			if (!First && Animation)
			{
				bRepaint = true;
				if (!PaintAnimation(0.f, false))
				{
					Failure(TEXT("Could not initialize the XR loading pose"));
					return;
				}
			}
			if (Tiles.Num() % (GalleryLayout::Columns * 20) == 0)
			{
				UE_LOG(LogGalleryXR, Display, TEXT("GALLERY XR loading buttons=%d elapsedMs=%.3f"),
					Tiles.Num(), (FPlatformTime::Seconds() - SpatialBuildStart) * 1000.);
			}
			if (SpatialStatus.IsValid() && Tiles.Num() % (GalleryLayout::Columns * 4) == 0)
				SpatialStatus->SetText(FText::FromString(FString::Printf(TEXT("DreamGUI    /    Building    %d   of   10,000"), Tiles.Num())));
			return;
		}
		bFieldBuilt = true;
		bRepaint = true;
		PreviousTick = SpatialStart = SpatialReport = FPlatformTime::Seconds();
		HudStats = DreamUIRenderStats::TakeSnapshot(false);
		LastBuildMs = (SpatialStart - SpatialBuildStart) * 1000.;
		UE_LOG(LogGalleryXR, Display, TEXT("Field space=%s buttons=%d canvases=%d buildMs=%.3f"), GalleryTiming::Name(Space), Tiles.Num(), CanvasCount(), LastBuildMs);
		UE_LOG(LogGalleryXR, Display, TEXT("GALLERY XR ready wall=%d preview=%d renderer=%s bands=%d"), Tiles.Num(), int32(bSpatialPreview), RendererName(), GalleryLayout::SpatialBandCount);
		if (SpatialStatus.IsValid()) SpatialStatus->SetText(FText::FromString(TEXT("DreamGUI    /    10,000 Buttons")));
		return;
	}
	if (PC->WasInputKeyJustPressed(EKeys::OculusTouch_Right_A_Click) || PC->WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		if (Motion == EGalleryMotion::Still) SelectMotion(EGalleryMotion::Wave);
		else bPaused = !bPaused;
		// A partial interval straddling a mode switch must not pollute either group.
		PreviousTick = SpatialReport = FPlatformTime::Seconds();
		LiveFrames.Reset();
		HudStats = DreamUIRenderStats::TakeSnapshot(false);
		UE_LOG(LogGalleryXR, Display, TEXT("GALLERY XR changed motion=%s paused=%d"), GalleryTiming::Name(Motion), int32(bPaused));
		return;
	}
	for (int32 I = 0; I < 2; ++I)
	{
		auto* Ray = SpatialRays[I].Get();
		if (!Ray || !Ray->IsPointerTracked()) { SpatialPressed[I] = false; continue; }
		const FKey& Button = I == 0 ? EKeys::OculusTouch_Left_Trigger_Click : EKeys::OculusTouch_Right_Trigger_Click;
		const FKey& Axis = I == 0 ? EKeys::OculusTouch_Left_Trigger_Axis : EKeys::OculusTouch_Right_Trigger_Axis;
		const bool Down = PC->IsInputKeyDown(Button) || PC->GetInputAnalogKeyState(Axis) > (SpatialPressed[I] ? .35f : .7f);
		if (SpatialPressed[I] != Down && Ray->SetTriggerPressed(Down)) SpatialPressed[I] = Down;
	}

	const double Now = FPlatformTime::Seconds();
	LiveFrames.Add(FGalleryFrame::Read((Now - PreviousTick) * 1000., LastUpdateMs));
	PreviousTick = Now;
	if (Now - SpatialReport >= 2.)
	{
		const auto EndStats = DreamUIRenderStats::TakeSnapshot(false);
		LastLive.Calculate(LiveFrames, HudStats, EndStats);
		HudStats = EndStats;
		const double Ms = LastLive.FrameMs;
		if (!SpatialFaces && bSpatialAnchored) SpatialFaces = VerifyDrawnFaces();
		const TCHAR* State = bSpatialPreview ? TEXT("PREVIEW") : Stereo && Tracked ? TEXT("STEREO") : TEXT("WAITING");
		if (SpatialStatus.IsValid()) SpatialStatus->SetText(FText::FromString(FString::Printf(
			TEXT("DreamGUI    /    10,000 Buttons      %s      %s      %.2f ms      %d %s"),
			State, bPaused ? TEXT("Paused") : GalleryTiming::Name(Motion), Ms, Clicks, Clicks == 1 ? TEXT("click") : TEXT("clicks"))));
		const int32 GPU = Animation ? Animation->GetGpuCount() : 0;
		const int32 CPU = Animation ? Animation->GetCpuCount() : Tiles.Num();
		UE_LOG(LogGalleryXR, Display, TEXT("GALLERY XR stereo=%d tracked=%d preview=%d faces=%d frames=%d mean=%.3f clicks=%d motion=%s paused=%d renderer=%s gpu=%d cpu=%d animated=%.2f uploads=%.2f p95=%.3f max=%.3f paint=%.3f manager=%.3f"),
			int32(Stereo), int32(Tracked), int32(bSpatialPreview), SpatialFaces, LiveFrames.Num(), Ms, Clicks, GalleryTiming::Name(Motion),
			int32(bPaused), RendererName(), GPU, CPU, LastLive.GpuAnimated, LastLive.InstanceKiB * 1024.,
			LastLive.P95, LastLive.Worst, LastLive.Animation, LastLive.ManagerTick);
		LiveFrames.Reset();
		SpatialReport = Now;
	}
	// A preview is a desktop regression check. Never infer headset tracking from a synthetic ray.
	if (bSpatialPreview && bExit)
	{
		// A first ES3.1 readback can block a tick for tens of seconds. A completed
		// request still counts on the very next tick, even if it arrived after the deadline.
		if (bSpatialShot && !FScreenshotRequest::IsScreenshotRequested())
		{
			UE_LOG(LogGalleryXR, Display, TEXT("GALLERY XR PREVIEW PASS faces=%d clicks=%d"), SpatialFaces, Clicks);
			bRequestExit = true;
			ExitCountdown = 4;
			return;
		}
		if (Now - SpatialStart > 15.)
		{
			Failure(bSpatialShot ? TEXT("XR preview screenshot did not finish") : TEXT("XR preview did not see the wall and a dwell click"));
			return;
		}
		if (!bSpatialShot && Now - SpatialReport > .45 && Clicks > 0 && SpatialFaces == GalleryLayout::Count && !FScreenshotRequest::IsScreenshotRequested())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("GallerySpatialPreview.png"), false, true);
			bSpatialShot = true;
		}
	}
}
