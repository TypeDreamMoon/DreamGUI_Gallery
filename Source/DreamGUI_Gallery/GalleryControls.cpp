#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Controls/DreamSlider.h"
#include "Controls/DreamProgressBar.h"
#include "Controls/DreamTextInput.h"
#include "Controls/DreamToggle.h"
#include "Event/DreamPointerEventData.h"
#include "Interaction/UIEventTrigger.h"

UUIEventTrigger* FGalleryShowcase::Hit(UDreamRectBlock* Face, TFunction<void()> Action, bool bTint)
{
	using namespace GalleryInk;
	Face->SetRaycastTarget(true);
	auto* Events = Face->GetWidget()->AddComponent<UUIEventTrigger>();
	const TWeakPtr<FGalleryShowcase> Weak = AsShared();
	const uint32 Token = Epoch;
	if (Action)
	{
		Events->GetOnPointerClickEvent().AddLambda([Weak, Token, Action = MoveTemp(Action)](UDreamPointerEventData*)
		{
			if (auto Show = Weak.Pin(); Show && Show->Epoch == Token)
				Show->DeferredActions.Add(Action);
		});
	}
	if (bTint)
	{
		const FColor Fill = Face->GetBodyColor();
		const TWeakObjectPtr<UDreamRectBlock> SafeFace = Face;
		Events->GetOnPointerEnterEvent().AddLambda([SafeFace, Fill](UDreamPointerEventData*)
		{
			if (SafeFace.IsValid()) SafeFace->SetBodyColor(GalleryInk::Mix(Fill, GalleryInk::Paper, .13));
		});
		Events->GetOnPointerExitEvent().AddLambda([SafeFace, Fill](UDreamPointerEventData*)
		{
			if (SafeFace.IsValid()) SafeFace->SetBodyColor(Fill);
		});
	}
	return Events;
}

UDreamText* FGalleryShowcase::Button(double X, double Y, double W, double H, const FString& Caption,
	TFunction<void()> Action, FColor Fill, FColor Foreground, float Size)
{
	auto* Face = Box(X, Y, W, H, Fill, 12);
	Hit(Face, MoveTemp(Action));
	return Text(X + 6, Y + H * .5, W - 12, Size, Caption, Foreground, true, GalleryInk::HAlign::Center);
}

void FGalleryShowcase::Choice(double X, double Y, double W, double H, const FString& Caption, bool bActive, TFunction<void()> Action)
{
	using namespace GalleryInk;
	Button(X, Y, W, H, Caption, MoveTemp(Action), bActive ? Accent(Page) : Chip, bActive ? Black : Paper, 22);
}

FVector2D FGalleryShowcase::PointerPosition(const UDreamPointerEventData* Event) const
{
	const double K = FMath::Max(.001, GalleryLayout::Fit(S.Viewport));
	return FVector2D(960. + (Event->PointerPosition.X - S.Viewport.X*.5)/K,
		540. + (Event->PointerPosition.Y - S.Viewport.Y*.5)/K);
}

void FGalleryShowcase::Slider(int32 Id, double X, double Y, double W, float Low, float High, float Value, FColor Color)
{
	AfterRegister.Add([=, this]()
	{
		auto* V = CreateDreamWidget<UDreamSlider>(S.Owner.GetWorld(), UDreamSlider::StaticClass(), Root);
		if (!V) { S.Failure(TEXT("Could not create native slider")); return; }
		Faders[Id] = V;
		V->SetStyleSource(EDreamUIStyleSource::Inline);
		auto Style = V->GetStyle();
		Style.TrackThickness = 10.f;
		Style.TrackColor = FColor(49, 68, 94);
		Style.FillColor = Color;
		Style.HandleSize = FVector2D(35, 35);
		Style.HandleHovered = Style.HandlePressed = Style.HandleFocused = Color;
		Style.TransitionDuration = .09f;
		V->SetStyle(Style);
		V->SetSizeDelta(FVector2D(W, 60));
		Place(V, X, Y);
		V->SetMaxValue(High);
		V->SetMinValue(Low);
		V->SetValue(Value);
	});
}

void FGalleryShowcase::Toggle(double X, double Y, bool bOn, FColor Color)
{
	AfterRegister.Add([=, this]()
	{
		Switch = CreateDreamWidget<UDreamToggle>(S.Owner.GetWorld(), UDreamToggle::StaticClass(), Root);
		if (!Switch) { S.Failure(TEXT("Could not create native toggle")); return; }
		Switch->SetStyleSource(EDreamUIStyleSource::Inline);
		auto Style = Switch->GetStyle();
		Style.BoxSize = FVector2D(42, 42);
		Style.TickSize = FVector2D(27, 27);
		Style.BoxNormal = GalleryInk::Edge;
		Style.TickChecked = Color;
		Style.CornerRadius = 10;
		Switch->SetStyle(Style);
		Switch->SetSizeDelta(FVector2D(62, 62));
		Place(Switch, X, Y);
		Switch->SetIsOn(bOn);
	});
}

void FGalleryShowcase::Meter(double X, double Y, double W, FColor Color)
{
	AfterRegister.Add([=, this]()
	{
		Gauge = CreateDreamWidget<UDreamProgressBar>(S.Owner.GetWorld(), UDreamProgressBar::StaticClass(), Root);
		if (!Gauge) { S.Failure(TEXT("Could not create native progress")); return; }
		Gauge->SetStyleSource(EDreamUIStyleSource::Inline);
		Gauge->SetSizeDelta(FVector2D(W, 16));
		Place(Gauge, X, Y);
		auto Style = Gauge->GetStyle();
		Style.FillColor = Color;
		Style.TrackColor = GalleryInk::Edge;
		Style.Height = 16;
		Style.CornerRadius = 8;
		Gauge->SetStyle(Style);
	});
}

void FGalleryShowcase::TextField(double X, double Y, double W)
{
	AfterRegister.Add([=, this]()
	{
		Field = CreateDreamWidget<UDreamTextInput>(S.Owner.GetWorld(), UDreamTextInput::StaticClass(), Root);
		if (!Field) { S.Failure(TEXT("Could not create a native text input")); return; }
		Field->SetStyleSource(EDreamUIStyleSource::Inline);
		auto Style = Field->GetStyle();
		Style.FontSize = 30;
		Style.Height = 72;
		Style.Padding = FMargin(16, 6);
		Style.Background = FColor(32, 47, 69);
		Style.BackgroundFocused = FColor(54, 75, 114);
		Style.TextColor = GalleryInk::Paper;
		if (HanFont.IsValid()) Style.Font = HanFont.Get();
		Field->SetStyle(Style);
		Field->SetSizeDelta(FVector2D(W, 72));
		Place(Field, X, Y);
		Field->SetMaxLength(18);
		Field->SetText(Print.Headline);
	});
}
