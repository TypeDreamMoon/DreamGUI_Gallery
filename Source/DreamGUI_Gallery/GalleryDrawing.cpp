#include "GalleryDrawing.h"

FColor GalleryInk::Mix(FColor A, FColor B, double T)
{
	T = FMath::Clamp(T, 0., 1.);
	auto C = [T](int32 From, int32 To) { return uint8(FMath::RoundToInt(From + (To - From) * T)); };
	return FColor(C(A.R, B.R), C(A.G, B.G), C(A.B, B.B), C(A.A, B.A));
}

FColor GalleryInk::Alpha(FColor Color, uint8 Opacity)
{
	Color.A = Opacity;
	return Color;
}

void FGalleryDrawing::Move(UDreamWidget* Widget, double X, double Y)
{
	const FVector2D Half = Widget->GetParent()->GetSizeDelta() * .5;
	Widget->SetAnchoredPosition(FVector2D(X - Half.X, Half.Y - Y));
}

void FGalleryDrawing::Place(UDreamWidget* Widget, double X, double Y)
{
	const FVector2D Half = Widget->GetSizeDelta() * .5;
	Move(Widget, X + Half.X, Y + Half.Y);
}

UDreamWidget* FGalleryDrawing::Node(double X, double Y, double W, double H, UDreamWidget* Parent)
{
	if (!Parent) Parent = Root;
	auto* Widget = NewObject<UDreamWidget>(Parent, NAME_None, RF_Transient);
	Widget->SetParentBeforeRegister(Parent);
	Widget->SetSizeDelta(FVector2D(W, H));
	Place(Widget, X, Y);
	return Widget;
}

UDreamRectBlock* FGalleryDrawing::Box(double X, double Y, double W, double H, FColor Fill, float Radius, UDreamWidget* Parent)
{
	auto* Face = Node(X, Y, W, H, Parent)->CreateNewVisual<UDreamRectBlock>();
	Face->SetBodyColor(Fill);
	Face->SetRaycastTarget(false);
	Face->SetCornerRadiusUnitMode(EDreamRectBlockUnitMode::Value);
	Face->SetCornerRadius(FVector4(Radius, Radius, Radius, Radius));
	return Face;
}

void FGalleryDrawing::Border(UDreamRectBlock* Face, FColor Color, float Width)
{
	Face->SetEnableBorder(true);
	Face->SetBorderWidthUnitMode(EDreamRectBlockUnitMode::Value);
	Face->SetBorderWidth(Width);
	Face->SetBorderColor(Color);
}

void FGalleryDrawing::Ramp(UDreamRectBlock* Face, FColor A, FColor B, float Angle)
{
	FDreamGradient Gradient;
	Gradient.Stops = { FDreamGradientStop(0.f, A), FDreamGradientStop(1.f, B) };
	Gradient.Angle = Angle;
	Face->SetBodyColor(FColor::White);
	Face->SetBodyGradient(Gradient);
	Face->SetEnableBodyGradient(true);
}

UDreamRectBlock* FGalleryDrawing::Dot(double X, double Y, double Radius, FColor Color, UDreamWidget* Parent)
{
	return Box(X - Radius, Y - Radius, Radius * 2, Radius * 2, Color, float(Radius), Parent);
}

UDreamRectBlock* FGalleryDrawing::Ring(double X, double Y, double Radius, float Stroke, FColor Color, UDreamWidget* Parent)
{
	auto* Face = Dot(X, Y, Radius, FColor::Transparent, Parent);
	Face->SetEnableBody(false);
	Border(Face, Color, Stroke);
	return Face;
}

UDreamRectBlock* FGalleryDrawing::Line(double X, double Y, double X2, double Y2, float Width, FColor Color, UDreamWidget* Parent)
{
	// Round caps extend past the endpoints so adjacent sampled segments meet.
	const double Length = FMath::Max(0.01, FVector2D(X2 - X, Y2 - Y).Size()) + Width * .85;
	auto* Face = Box((X + X2 - Length) * .5, (Y + Y2 - Width) * .5, Length, Width, Color, Width * .5f, Parent);
	Face->GetWidget()->SetRenderTransformAngle(float(FMath::RadiansToDegrees(FMath::Atan2(Y2 - Y, X2 - X))));
	return Face;
}

UDreamText* FGalleryDrawing::Text(double X, double Y, double Width, float Size, const FString& Caption, FColor Color,
	bool bStrong, GalleryInk::HAlign Alignment, UDreamWidget* Parent)
{
	const double Height = Size * 1.5;
	auto* Label = Node(X, Y - Height * .5, Width, Height, Parent)->CreateNewVisual<UDreamText>();
	Label->SetRaycastTarget(false);
	if (bChinese && HanFont.IsValid() && (Caption.IsEmpty() || !FCString::IsPureAnsi(*Caption)))
	{
		Label->SetFont(HanFont.Get());
		if (bStrong) Label->SetFontStyle(EDreamUITextFontStyle::Bold);
	}
	else if (bStrong && StrongFont.IsValid()) Label->SetFont(StrongFont.Get());
	Label->SetParagraphHorizontalAlignment(Alignment);
	Label->SetFontSize(Size);
	Label->SetColor(Color);
	Label->SetText(FText::FromString(Caption));
	return Label;
}

void FGalleryDrawing::Write(UDreamText* Label, const FString& Caption)
{
	if (Label->GetText().ToString() != Caption) Label->SetText(FText::FromString(Caption));
}

void FGalleryDrawing::Scale(UDreamWidget* Widget, double K)
{
	Widget->SetRenderScale(FVector(1., K, K));
}

void FGalleryDrawing::Star(double X, double Y, double R, FColor Color, UDreamWidget* Parent)
{
	Line(X - R, Y, X + R, Y, float(R * .25), Color, Parent);
	Line(X, Y - R, X, Y + R, float(R * .25), Color, Parent);
}

void FGalleryDrawing::Stars(UDreamWidget* Parent, int32 Count, int32 Seed)
{
	using namespace GalleryInk;
	const FVector2D Size = Parent->GetSizeDelta();
	FRandomStream Random(Seed);
	for (int32 I = 0; I < Count; ++I)
	{
		const double X = Random.FRandRange(.04f, .96f) * Size.X;
		const double Y = Random.FRandRange(.06f, .94f) * Size.Y;
		if (I % 13 == 0) Star(X, Y, 5, Alpha(Paper, 140), Parent);
		else Dot(X, Y, Random.FRandRange(.9f, 2.5f), Alpha(Paper, uint8(Random.RandRange(55, 180))), Parent);
	}
}

void FGalleryDrawing::Mark(double X, double Y)
{
	using namespace GalleryInk;
	for (int32 I = 0; I < 3; ++I)
		Box(X + I * 13, Y - 11 - I*5, 9, 30, I == 0 ? FColor(58, 138, 255) : I == 1 ? Sky : Mint, 3)->GetWidget()->SetRenderTransformAngle(-19.f);
	Text(X+59, Y, 185, 34, TEXT("DreamGUI"), Paper, true);
	Text(X+247, Y+2, 136, 19, TEXT("GALLERY"), Mint, true);
}
