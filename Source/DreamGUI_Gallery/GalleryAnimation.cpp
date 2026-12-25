#include "GallerySession.h"

#include "Core/Components/DreamRectBlock.h"
#include "Core/Components/DreamRectAnimation.h"
#include "Core/Components/DreamWidget.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace GalleryAnimation
{
	// Cache the gradient once. Per-frame work changes real widget transforms and vertex colours.
	static void MakeRamp(TArray<FColor>& Out)
	{
		const FColor Stops[] = {
			FColor(30, 43, 74), FColor(44, 66, 131), FColor(57, 86, 212), FColor(62, 134, 246),
			FColor(39, 188, 238), FColor(64, 226, 201), FColor(151, 248, 177), FColor(240, 255, 161)
		};
		for (int32 I = 0; I < 256; ++I)
		{
			const float Position = I * (UE_ARRAY_COUNT(Stops) - 1.f) / 255.f;
			const int32 Low = FMath::Min(int32(Position), int32(UE_ARRAY_COUNT(Stops)) - 2);
			const float Weight = Position - Low;
			const auto Lerp = [&](uint8 A, uint8 B) { return uint8(A + (B - A) * Weight + .5f); };
			const FColor& A = Stops[Low];
			const FColor& B = Stops[Low+1];
			Out.Emplace(Lerp(A.R,B.R), Lerp(A.G,B.G), Lerp(A.B,B.B));
		}
	}
}

bool FGallerySession::BindAnimation(int32 First)
{
	if (!First) Animation.Reset();
	if (Renderer != EGalleryRenderer::Gpu) return true;
	if (Palette.IsEmpty()) GalleryAnimation::MakeRamp(Palette);
	auto Group = First ? Animation : MakeShared<FDreamRectAnimation>();
	if (!Group || (!First && !Group->SetPalette(Palette))) return false;
	for (int32 I = First; I < Tiles.Num(); ++I)
	{
		const FGalleryTile& Tile = Tiles[I];
		// Re-entering from a CPU mode must not apply the last pose twice.
		Tile.Widget->ClearRenderTransform();
		Tile.Face->SetColor(FColor::White);
		if (!Group->Bind(Tile.Face, { Tile.Phase, Tile.Bias, Tile.Tangent, FVector2f(GalleryLayout::At(I)) }))
			return false;
	}
	Animation = Group;
	if (Tiles.Num() < GalleryLayout::Count) return true;
	UE_LOG(LogTemp, Display, TEXT("GALLERY CLOCK bound=%d cpu=%d"), Group->GetGpuCount(), Group->GetCpuCount());
	Highlight(Hovered);
	if (Pressed != Hovered) Highlight(Pressed);
	return true;
}

bool FGallerySession::PaintAnimation(float Clock, bool bPulse)
{
	// Match the CPU reference below, including Color's frozen first pose and the
	// pause-independent ripple. The shared clock is the only per-frame write.
	if (bRepaint)
	{
		const bool bSpin = Motion == EGalleryMotion::Spin;
		const bool bColor = Motion == EGalleryMotion::Color;
		FDreamRectAnimationParameters P;
		P.PhaseRate = bSpin ? 0.f : -1.55f;
		P.DriftAmplitude = bSpin ? 0.f : .82f;
		P.DriftRate = .73f;
		P.AngleWeight = bSpin ? 0.f : 1.f;
		P.AnglePhase = bSpin ? 12.f : 0.f;
		P.AngleCosine = bSpin ? 0.f : 43.f;
		P.AngleRate = bSpin ? 145.f : 0.f;
		P.ScaleBase = bColor ? .95f : .63f;
		P.ScaleCrest = bColor ? 0.f : .365f;
		P.ValueBase = .04f;
		P.ValueCrestSquared = .79f;
		P.ValueBias = .20f;
		if (bColor) P.FrozenPoseTime = Clock;
		if (!Animation->SetParameters(P)) return false;
	}
	FDreamRectPulse Pulse;
	if (bPulse)
	{
		Pulse.Center = FVector2f(Ripple);
		Pulse.Radius = float(RippleAge * 850.);
		Pulse.HalfWidth = 18.f;
		Pulse.Color = FColor(255, 222, 126);
	}
	Animation->SetFrame(Clock, Pulse);
	return true;
}

void FGallerySession::Click(int32 Index)
{
	if (!bFieldBuilt || !Tiles.IsValidIndex(Index)) return;
	LastHit = Index;
	if (Running()) { ++CheckClicks; return; }
	++Clicks;
	if (bSpatial) LogSpatialClick(Index);
	Ripple = GalleryLayout::At(Index);
	RippleAge = 0;
	NextHud = 0;
}

void FGallerySession::Highlight(int32 Index)
{
	if (bFieldBuilt && Tiles.IsValidIndex(Index))
	{
		const FGalleryTile& Tile = Tiles[Index];
		if (Animation)
		{
			TOptional<FColor> Color;
			if (Pressed == Index) Color = FColor(255, 134, 58);
			else if (Hovered == Index) Color = FColor::White;
			if (!Animation->SetOverride(Tile.Face, Color))
				UE_LOG(LogTemp, Warning, TEXT("Gallery could not highlight button %d"), Index);
			return;
		}
		Tile.Face->SetColor(Pressed == Index ? FColor(255, 134, 58) : Hovered == Index ? FColor::White : Tile.Base);
	}
}

void FGallerySession::Hover(int32 Index, bool bEnter)
{
	if (!bFieldBuilt) return;
	if (bEnter) Hovered = Index;
	else if (Hovered == Index) Hovered = INDEX_NONE;
	Highlight(Index);
}

void FGallerySession::Press(int32 Index, bool bDown)
{
	if (!bFieldBuilt) return;
	if (bDown) Pressed = Index;
	else if (Pressed == Index) Pressed = INDEX_NONE;
	Highlight(Index);
}

void FGallerySession::Paint(double Delta)
{
	LastUpdateMs = 0;
	if (!bFieldBuilt) return;
	const bool bMoves = Motion != EGalleryMotion::Still && !bPaused;
	const bool bPulse = RippleAge < 2.1;
	if (!bRepaint && !bMoves && !bPulse) return;
	TRACE_CPUPROFILER_EVENT_SCOPE(Gallery_Animate10000);
	const double Start = FPlatformTime::Seconds();
	if (Palette.IsEmpty()) GalleryAnimation::MakeRamp(Palette);
	if (bMoves) Time += Delta;
	const float Clock = float(Time);
	if (Animation)
	{
		if (!PaintAnimation(Clock, bPulse)) { Failure(TEXT("Invalid animation parameters")); return; }
		if (bPulse) RippleAge += Delta;
		bRepaint = bPulse && RippleAge >= 2.1;
		LastUpdateMs = (FPlatformTime::Seconds() - Start) * 1000.;
		return;
	}
	const float Drift = .82f * FMath::Sin(Clock * .73f);
	const bool bSpin = Motion == EGalleryMotion::Spin;
	const bool bColorOnly = Motion == EGalleryMotion::Color;
	for (int32 I = 0; I < Tiles.Num(); ++I)
	{
		FGalleryTile& Tile = Tiles[I];
		const float Phase = bSpin ? Tile.Phase : Tile.Phase - Clock * 1.55f + Drift * (2.f * Tile.Bias - 1.f);
		float Sine, Cosine;
		FMath::SinCos(&Sine, &Cosine, Phase);
		const float Crest = .5f + .5f * Sine;
		const float Value = .04f + .79f * Crest * Crest + .20f * Tile.Bias;
		if (!bColorOnly || bRepaint)
		{
			const float Angle = bSpin ? Clock * 145.f + Tile.Phase * 12.f : Tile.Tangent + 43.f * Cosine;
			const float Size = bColorOnly ? .95f : .63f + .365f * Crest;
			Tile.Widget->SetRenderTransformAngle(Angle);
			Tile.Widget->SetRenderScale(FVector(1, Size, Size));
		}
		Tile.Base = Palette[FMath::Clamp(int32(Value * 255.f), 0, 255)];
		if (bPulse)
		{
			const double Distance = FVector2D::Distance(Ripple, GalleryLayout::At(I));
			if (FMath::Abs(Distance - RippleAge * 850.) < 18.) Tile.Base = FColor(255, 222, 126);
		}
		if (!bSpin || bRepaint || bPulse) Tile.Face->SetColor(Tile.Base);
	}
	Highlight(Hovered);
	if (Pressed != Hovered) Highlight(Pressed);
	if (bPulse) RippleAge += Delta;
	bRepaint = bPulse && RippleAge >= 2.1; // restore a paused field after the last pulse
	LastUpdateMs = (FPlatformTime::Seconds() - Start) * 1000.0;
}
