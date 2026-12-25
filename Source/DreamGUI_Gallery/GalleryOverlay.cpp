#include "GallerySession.h"
#include "GalleryShowcase.h"

#include "Core/Components/DreamRectBlock.h"
#include "Core/Components/DreamText.h"
#include "Core/Components/DreamWidget.h"
#include "Core/DreamUIFontData_BaseObject.h"
#include "Core/DreamUserWidget.h"
#include "Event/DreamPointerEventData.h"
#include "Interaction/UIEventTrigger.h"
#include "Misc/Paths.h"

namespace GalleryUI
{
	const FColor Main(237, 243, 250);
	const FColor Muted(155, 174, 199);
	const FColor Dim(122, 144, 174);
	const FColor Mint(112, 238, 197);
	const FColor Soft(196, 210, 231);
	const FColor Gold(255, 201, 105);
	const FColor Navy(17, 23, 35);
	const FColor Deep(9, 14, 24);
	const FColor Divider(45, 58, 76);
	const FColor Base(32, 43, 61);
	const FColor Over(46, 65, 89);
	const FColor Selected(209, 226, 251);

	UDreamWidget* AddNode(UDreamWidget* Parent, double X, double Y, double W, double H)
	{
		UDreamWidget* Node = NewObject<UDreamWidget>(Parent, NAME_None, RF_Transient);
		Node->SetParentBeforeRegister(Parent);
		Node->SetSizeDelta(FVector2D(W, H));
		Node->SetAnchoredPosition(FVector2D(X + W*.5 - GalleryLayout::DesignW*.5, GalleryLayout::DesignH*.5 - Y - H*.5));
		return Node;
	}

	UDreamRectBlock* Box(UDreamWidget* Parent, double X, double Y, double W, double H, FColor Fill, float Radius = 0)
	{
		UDreamWidget* Node = AddNode(Parent, X, Y, W, H);
		UDreamRectBlock* Face = Node->CreateNewVisual<UDreamRectBlock>();
		Face->SetBodyColor(Fill);
		Face->SetCornerRadiusUnitMode(EDreamRectBlockUnitMode::Value);
		Face->SetCornerRadius(FVector4(Radius, Radius, Radius, Radius));
		Face->SetRaycastTarget(false);
		return Face;
	}
}

void FGallerySession::BuildOverlay()
{
	using namespace GalleryUI;
	using Align = EDreamUITextParagraphHorizontalAlign;
	auto* Layer = NewObject<UDreamWidget>(Screen, NAME_None, RF_Transient);
	Owner.Overlay = Layer;
	Layer->SetDisplayName(TEXT("Instruments"));
	Layer->SetParentBeforeRegister(Screen);
	Layer->SetSizeDelta(FVector2D(GalleryLayout::DesignW, GalleryLayout::DesignH));
	Bold = LoadObject<UDreamUIFontData_BaseObject>(nullptr, TEXT("/DreamGUI/DefaultFont_DistanceField_Bold.DefaultFont_DistanceField_Bold"));
	auto Text = [&](FName Id, const TCHAR* Value, double X, double Y, double W, float Size, FColor Ink,
		Align Alignment = Align::Left, bool bBold = false)
	{
		const double H = Size * 1.5;
		auto* TextWidget = AddNode(Layer, X, Y - H*.5, W, H);
		auto* Label = TextWidget->CreateNewVisual<UDreamText>();
		Label->SetRaycastTarget(false);
		if (bBold && Bold.IsValid()) Label->SetFont(Bold.Get());
		Label->SetParagraphHorizontalAlignment(Alignment);
		Label->SetFontSize(Size);
		Label->SetColor(Ink);
		Label->SetText(FText::FromString(Value));
		if (!Id.IsNone()) Labels.Add(Id, Label);
		return Label;
	};

	// This mask leaves an actual opening onto the world. It never receives pointer events.
	Box(Layer, 0, 0, 1476, 116, Deep);
	Box(Layer, 0, 1012, 1476, 68, Deep);
	Box(Layer, 0, 116, 42, 896, Deep);
	Box(Layer, 1442, 116, 34, 896, Deep);
	Box(Layer, 1476, 0, 444, 1080, Navy);
	Box(Layer, 1476, 0, 1, 1080, Divider);
	Box(Layer, 42, 92, 1400, 1, Divider);
	for (int32 I = 0; I < 3; ++I)
	{
		auto* Bar = Box(Layer, 47 + I * 12, 36 - I*5, 8, 27, I == 0 ? FColor(55, 138, 243) : I == 1 ? FColor(63, 205, 232) : Mint, 3);
		Bar->GetWidget()->SetRenderTransformAngle(-19.f);
	}
	Text(NAME_None, TEXT("DreamGUI"), 99, 47, 194, 34, Main, Align::Left, true);
	Text(NAME_None, TEXT("GALLERY"), 290, 49, 122, 18, Mint, Align::Left, true);
	Box(Layer, 412, 32, 1, 32, Divider);
	Text(NAME_None, TEXT("01"), 443, 48, 45, 22, Dim, Align::Left, true);
	Text(NAME_None, TEXT("10,000 Buttons"), 493, 47, 400, 33, Main, Align::Left, true);
	Box(Layer, 1165, 38, 1, 20, Divider);
	Text(TEXT("Size"), TEXT("1920 x 1080"), 1188, 48, 251, 21, Muted, Align::Right);

	if (Showcase)
	{
		// The back affordance is only part of interactive play. Scripted benchmarks
		// retain their historical widget count, hit tests and screenshots.
		auto* Target = Box(Layer, 31, 14, 368, 74, FColor(9,14,24,1));
		Target->SetRaycastTarget(true);
		const TWeakPtr<FGalleryShowcase> Portal = Showcase;
		auto GoHome = [Portal](UDreamPointerEventData*)
		{
			if (auto Pinned = Portal.Pin()) Pinned->Go(EGalleryPage::Home);
		};
		Target->GetWidget()->AddComponent<UUIEventTrigger>()->GetOnPointerClickEvent().AddLambda(GoHome);
		Text(NAME_None, TEXT("<  BACK    G"), 291, 74, 112, 14, Soft, Align::Left, true);
	}

	// Reference marks are outside the measured field. The 10,000 cells own the entire aperture.
	for (int32 I = 0; I <= 5; ++I)
		Box(Layer, 42 + I * 280, 106, 1, 7, Dim);
	for (int32 I = 0; I <= 4; ++I)
		Box(Layer, 31, 116 + I * 224, 7, 1, Dim);
	Text(TEXT("Hover"), TEXT("Click a button to send a ripple"), 42, 1045, 576, 19, Soft);
	Text(TEXT("Clicks"), TEXT("0 clicks"), 638, 1045, 223, 19, Mint, Align::Center, true);
	Text(NAME_None, TEXT("1   SCREEN    2   WORLD    3   SPLIT    SPACE   PAUSE    H   HUD"), 864, 1045, 576, 16, Muted, Align::Right, true);

	constexpr double X = 1510, End = 1886, W = End - X;
	StatusDot = Box(Layer, X, 42, 11, 11, Mint, 5.5f);
	Text(TEXT("Status"), TEXT("LIVE PERFORMANCE"), X+24, 48, 340, 18, Soft, Align::Left, true);
	Box(Layer, X, 92, W, 1, Divider);
	Text(TEXT("FPS"), TEXT("--"), X, 153, 243, 74, Main, Align::Left, true);
	Text(NAME_None, TEXT("FPS"), X+5, 211, 90, 18, Muted, Align::Left, true);
	Text(TEXT("Mean"), TEXT("--"), X+199, 163, 177, 38, Mint, Align::Right, true);
	Text(NAME_None, TEXT("FRAME  /  MS"), X+195, 211, 181, 17, Muted, Align::Right, true);
	Box(Layer, X, 249, W, 88, Deep, 8);
	for (int32 I = 0; I < 72; ++I)
	{
		auto* Bar = Box(Layer, X + 9 + I*5, 326, 3.2, 2, FColor(71, 160, 182), 1);
		History.Add(Bar->GetWidget());
	}
	auto Readout = [&](FName Id, const TCHAR* Caption, double Y)
	{
		Text(NAME_None, Caption, X, Y, 224, 21, Muted);
		Text(Id, TEXT("--"), X+163, Y, 213, 21, Main, Align::Right, true);
	};
	Readout(TEXT("P95"), TEXT("P95 frame"), 375);
	Readout(TEXT("Cpu"), TEXT("Game / Render"), 415);
	Readout(TEXT("Gpu"), TEXT("GPU"), 455);
	Readout(TEXT("Animate"), TEXT("Button updates"), 495);
	Readout(TEXT("Batches"), TEXT("UI batches"), 535);
	Box(Layer, X, 575, W, 1, Divider);

	const TWeakPtr<FGallerySession> Weak = AsShared();
	auto Control = [&](EGalleryAction Action, const TCHAR* Caption, double Left, double Top, double Width, double Height, float Size)
	{
		const int32 Index = Pills.Num();
		auto* Face = Box(Layer, Left, Top, Width, Height, Base, 8);
		Face->SetRaycastTarget(true);
		auto* Events = Face->GetWidget()->AddComponent<UUIEventTrigger>();
		Events->GetOnPointerClickEvent().AddLambda([Weak, Action](UDreamPointerEventData*)
		{
			if (auto S = Weak.Pin()) S->Queue(Action);
		});
		Events->GetOnPointerEnterEvent().AddLambda([Weak, Index](UDreamPointerEventData*)
		{
			if (auto S = Weak.Pin()) { S->HoverControl = Index; S->NextHud = 0; }
		});
		Events->GetOnPointerExitEvent().AddLambda([Weak, Index](UDreamPointerEventData*)
		{
			if (auto S = Weak.Pin(); S && S->HoverControl == Index) { S->HoverControl = INDEX_NONE; S->NextHud = 0; }
		});
		auto* Label = Text(NAME_None, Caption, Left, Top + Height*.5, Width, Size, Soft, Align::Center, true);
		Pills.Add({Action, Face, Label});
	};
	Control(EGalleryAction::RowWrites, TEXT("Batched uploads    U"), 773, 26, 225, 44, 17);
	Control(EGalleryAction::Renderer, TEXT("Mesh   I"), 1008, 26, 148, 44, 17);
	Text(NAME_None, TEXT("RENDER SPACE"), X, 611, 240, 17, Muted, Align::Left, true);
	Text(TEXT("Canvas"), TEXT("1 canvas"), X+135, 611, 241, 17, Mint, Align::Right);
	Control(EGalleryAction::Screen, TEXT("Screen"), X, 640, 120, 52, 21);
	Control(EGalleryAction::World, TEXT("World"), X+128, 640, 120, 52, 21);
	Control(EGalleryAction::Split, TEXT("Split"), X+256, 640, 120, 52, 21);
	Text(NAME_None, TEXT("ANIMATION"), X, 728, W, 17, Muted, Align::Left, true);
	Control(EGalleryAction::Wave, TEXT("Wave"), X, 756, 88, 52, 19);
	Control(EGalleryAction::Spin, TEXT("Spin"), X+96, 756, 88, 52, 19);
	Control(EGalleryAction::Color, TEXT("Color"), X+192, 756, 88, 52, 19);
	Control(EGalleryAction::Still, TEXT("Still"), X+288, 756, 88, 52, 19);
	Control(EGalleryAction::Pause, TEXT("Pause"), X, 826, 184, 50, 20);
	Control(EGalleryAction::Tilt, TEXT("Tilt view"), X+192, 826, 184, 50, 20);
	Control(EGalleryAction::Compare, TEXT("Run comparison     B"), X, 902, W, 66, 23);
	Box(Layer, X, 988, W, 4, Divider, 2);
	Progress = Box(Layer, X, 988, 1, 4, Mint, 2)->GetWidget();
	Text(TEXT("Hint"), TEXT("Screen and World   /   4 cases each"), X, 1021, W, 18, Muted, Align::Center);
	Text(TEXT("Info"), TEXT(""), X, 1050, W, 16, Dim, Align::Center);
	RegisterDreamWidgetHierarchy(Layer);
}

void FGallerySession::SetLabel(FName Key, const FString& Value)
{
	if (auto* Label = Labels.FindRef(Key)) Label->SetText(FText::FromString(Value));
}

void FGallerySession::UpdateOverlay(bool bForce)
{
	using namespace GalleryUI;
	const double Now = FPlatformTime::Seconds();
	if (!bForce && Now < NextHud) return;
	NextHud = Now + .2;
	const auto Current = DreamUIRenderStats::TakeSnapshot(false);
	if (LiveFrames.Num())
	{
		LastLive.Calculate(LiveFrames, HudStats, Current);
		const int32 First = FMath::Max(0, LiveFrames.Num() - History.Num());
		const int32 Keep = History.Num() - (LiveFrames.Num() - First);
		if (Plot.Num() > Keep) Plot.RemoveAt(0, Plot.Num() - Keep, EAllowShrinking::No);
		for (int32 I = First; I < LiveFrames.Num(); ++I) Plot.Add(LiveFrames[I].WallMs);
		LiveFrames.Reset();
	}
	HudStats = Current;
	if (!bHudVisible) return;
	const bool bActive = Running();
	const bool bWorld = Space != EGallerySpace::Screen;
	const bool bStill = Motion == EGalleryMotion::Still || bPaused;
	SetLabel(TEXT("Size"), FString::Printf(TEXT("%d  x  %d"), Viewport.X, Viewport.Y));
	SetLabel(TEXT("Canvas"), Space == EGallerySpace::Split ? TEXT("10,000 canvases") : TEXT("1 canvas"));
	StatusDot->SetBodyColor(Step == EGalleryStep::Failed || bActive ? Gold : Mint);
	SetLabel(TEXT("Status"), Step == EGalleryStep::Failed ? TEXT("CHECK FAILED") : bActive ? TEXT("BENCHMARK RUNNING") :
		Step == EGalleryStep::Done ? TEXT("COMPARISON SAVED") : bStill ? TEXT("MOTION PAUSED") : TEXT("LIVE PERFORMANCE"));

	if (LastLive.Fps > 0)
	{
		SetLabel(TEXT("FPS"), LastLive.Fps >= 100 ? FString::Printf(TEXT("%.0f"), LastLive.Fps) : FString::Printf(TEXT("%.1f"), LastLive.Fps));
		SetLabel(TEXT("Mean"), FString::Printf(TEXT("%.2f"), LastLive.FrameMs));
		SetLabel(TEXT("P95"), FString::Printf(TEXT("%.2f ms"), LastLive.P95));
		SetLabel(TEXT("Cpu"), FString::Printf(TEXT("%.2f / %.2f ms"), LastLive.Game, LastLive.Render));
		SetLabel(TEXT("Gpu"), LastLive.GpuSamples ? FString::Printf(TEXT("%.2f ms"), LastLive.Gpu) : FString(TEXT("N/A")));
		SetLabel(TEXT("Animate"), LastLive.Animation > 0. && LastLive.Animation < .01
			? FString(TEXT("< 0.01 ms")) : FString::Printf(TEXT("%.2f ms"), LastLive.Animation));
		SetLabel(TEXT("Batches"), FString::Printf(TEXT("%.0f"), LastLive.Batches));
	}
	double Max = 16.67;
	for (const double Frame : Plot) Max = FMath::Max(Max, Frame);
	for (int32 I = 0; I < History.Num(); ++I)
	{
		const int32 Slot = I - (History.Num() - Plot.Num());
		auto* Bar = History[I];
		const double H = Slot < 0 ? 1.0 : FMath::Max(2.0, 67.*Plot[Slot]/Max);
		Bar->SetHeight(H);
		Bar->SetAnchoredPosition(FVector2D(1519 + I*5 + 1.6 - 960., 540. - 328. + H*.5));
		Bar->GetVisual<UDreamRectBlock>()->SetBodyColor(Slot < 0 ? Divider : Plot[Slot] > 16.67 ? Gold : Mint);
	}
	for (int32 I = 0; I < Pills.Num(); ++I)
	{
		const auto& Pill = Pills[I];
		const auto Action = Pill.Action;
		const bool bCompare = Action == EGalleryAction::Compare;
		const bool bRows = Action == EGalleryAction::RowWrites;
		const bool bSelected = int32(Action) == int32(Space) ||
			int32(Action) == int32(EGalleryAction::Wave) + int32(Motion) ||
			(Action == EGalleryAction::Tilt && bWorld && bTilt);
		const bool bOver = I == HoverControl;
		Pill.Face->SetBodyColor(bCompare ? (bActive ? Gold : (bOver ? FColor(165,255,219) : Mint)) :
			bSelected ? Selected : (bOver && !bActive ? Over : Base));
		Pill.Label->SetColor(bSelected || bCompare ? Deep : bActive ? Dim : Main);
		if (bRows)
		{
			Pill.Face->SetBodyColor(bOver && !bActive ? Over : Navy);
			Pill.Label->SetColor(bBatchRows ? Mint : Gold);
			Pill.Label->SetText(FText::FromString(bBatchRows ? TEXT("Batched uploads   U") : TEXT("Immediate uploads   U")));
		}
		if (Action == EGalleryAction::Renderer)
		{
			const bool Fallback = LastLive.Fps > 0 && ((Renderer == EGalleryRenderer::Instanced && LastLive.Instances < 1.)
				|| (Renderer == EGalleryRenderer::Gpu && LastLive.GpuAnimated < 1.));
			Pill.Label->SetColor(Fallback ? Gold : Mint);
			Pill.Label->SetText(FText::FromString(FString::Printf(TEXT("%s   I"), Fallback ? TEXT("CPU fallback") :
				(Renderer == EGalleryRenderer::Gpu ? TEXT("GPU") : RendererName()))));
		}
		if (bCompare) Pill.Label->SetText(FText::FromString(bActive ? TEXT("Cancel run     B") : TEXT("Run comparison     B")));
		if (Action == EGalleryAction::Pause) Pill.Label->SetText(FText::FromString(bStill ? TEXT("Play") : TEXT("Pause")));
		if (Action == EGalleryAction::Tilt) Pill.Label->SetText(FText::FromString(bWorld && bTilt ? TEXT("Front view") : TEXT("Tilt world")));
	}
	if (Hovered != INDEX_NONE)
		SetLabel(TEXT("Hover"), FString::Printf(TEXT("Button #%05d     /     Row %02d     Column %03d"),
			Hovered + 1, Hovered / GalleryLayout::Columns + 1, Hovered % GalleryLayout::Columns + 1));
	else SetLabel(TEXT("Hover"), TEXT("Click a button to send a ripple"));
	SetLabel(TEXT("Clicks"), bActive ? FString::Printf(TEXT("%d / 5 verified"), VerifiedClicks) :
		FString::Printf(TEXT("%d %s"), Clicks, Clicks == 1 ? TEXT("click") : TEXT("clicks")));

	double Ratio = 0;
	if (bActive && Cases.IsValidIndex(CaseIndex))
	{
		const auto& C = Cases[CaseIndex];
		Ratio = (CaseIndex + double(Samples.Num()) / PerCaseFrames) / Cases.Num();
		SetLabel(TEXT("Hint"), FString::Printf(TEXT("%d / %d     %s   /   %s%s"), CaseIndex + 1, Cases.Num(),
			GalleryTiming::Name(C.Space), GalleryTiming::Name(C.Motion), C.bSweep ? TEXT(" + input") : TEXT("")));
		SetLabel(TEXT("Info"), Step == EGalleryStep::Check ? TEXT("Checking pointer hits") : Step == EGalleryStep::Measure ?
			FString::Printf(TEXT("Sampling frame %d of %d"), Samples.Num(), PerCaseFrames) : FString(TEXT("Warming up")));
	}
	else if (Step == EGalleryStep::Done)
	{
		Ratio = 1;
		SetLabel(TEXT("Hint"), TEXT("R    /    Show or hide results"));
		SetLabel(TEXT("Info"), FPaths::GetCleanFilename(OutputFolder));
	}
	else if (Step == EGalleryStep::Failed)
	{
		SetLabel(TEXT("Hint"), TEXT("See the log for the failed check"));
		SetLabel(TEXT("Info"), Error.Left(35));
	}
	else
	{
		SetLabel(TEXT("Hint"), Space == EGallerySpace::Split ? TEXT("Screen + World + Split") : TEXT("Screen + World   /   5 cases each"));
		if (Renderer == EGalleryRenderer::Mesh || LastLive.Fps <= 0)
			SetLabel(TEXT("Info"), FString::Printf(TEXT("Build %.1f ms    /    %d frames per case"), LastBuildMs, PerCaseFrames));
		else
			SetLabel(TEXT("Info"), FString::Printf(TEXT("%.0f %s    /    %.0f %s"),
				Renderer == EGalleryRenderer::Gpu ? LastLive.GpuAnimated : LastLive.Instances,
				Renderer == EGalleryRenderer::Gpu ? TEXT("GPU animated") : TEXT("instances"), LastLive.InstanceDraws,
				FMath::RoundToInt(LastLive.InstanceDraws) == 1 ? TEXT("draw") : TEXT("draws")));
	}
	const double Width = FMath::Clamp(376.*Ratio, 0., 376.);
	Progress->SetShown(Width > 0);
	Progress->SetWidth(FMath::Max(1., Width));
	Progress->SetAnchoredPosition(FVector2D(1510 + Width*.5 - 960., 540. - 990.));
}

void FGallerySession::ClearScores()
{
	if (IsValid(Scorecard) && Scorecard->HasRegistered()) Scorecard->DestroyWidget();
	Scorecard = nullptr;
}

void FGallerySession::ShowScores()
{
	using namespace GalleryUI;
	using Align = EDreamUITextParagraphHorizontalAlign;
	if (!Owner.Overlay || Scorecard || Results.IsEmpty()) return;
	Scorecard = AddNode(Owner.Overlay, 0, 0, GalleryLayout::DesignW, GalleryLayout::DesignH);
	auto* Shield = Box(Scorecard, 42, 116, 1400, 896, FColor(6, 11, 22, 183));
	Shield->SetRaycastTarget(true);
	const TWeakPtr<FGallerySession> Weak = AsShared();
	Shield->GetWidget()->AddComponent<UUIEventTrigger>()->GetOnPointerClickEvent().AddLambda(
		[Weak](UDreamPointerEventData*) { if (auto S = Weak.Pin()) S->Queue(EGalleryAction::Results); });
	Box(Scorecard, 122, 204, 1240, 720, Divider, 20);
	Box(Scorecard, 124, 206, 1236, 716, Navy, 18);
	auto Label = [&](const FString& Value, double X, double Y, double Width, float Size, FColor Ink, bool bHeavy = false, bool bRight = false)
	{
		auto* Text = AddNode(Scorecard, X, Y-Size*.72, Width, Size*1.44)->CreateNewVisual<UDreamText>();
		Text->SetRaycastTarget(false);
		Text->SetFontSize(Size);
		if (bHeavy && Bold.IsValid()) Text->SetFont(Bold.Get());
		Text->SetParagraphHorizontalAlignment(bRight ? Align::Right : Align::Left);
		Text->SetColor(Ink);
		Text->SetText(FText::FromString(Value));
	};
	Label(TEXT("Run results"), 173, 270, 484, 44, Main, true);
	Label(FString::Printf(TEXT("%d frames   /   %s uploads   /   Round %d"), PerCaseFrames,
		bBatchRows ? TEXT("Batched") : TEXT("Immediate"), TotalRounds), 559, 273, 752, 21, Soft, false, true);
	Label(TEXT("WORKLOAD"), 173, 366, 220, 18, Muted, true);
	const TCHAR* Names[] = {TEXT("Still"), TEXT("Color"), TEXT("Wave"), TEXT("Spin"), TEXT("Wave + pointer")};
	const EGalleryMotion MotionOrder[] = { EGalleryMotion::Still, EGalleryMotion::Color, EGalleryMotion::Wave,
		EGalleryMotion::Spin, EGalleryMotion::Wave };
	for (int32 Row = 0; Row < 5; ++Row)
	{
		Box(Scorecard, 173, 401 + 82*Row, 1138, 1, Divider);
		Label(Names[Row], 173, 441 + 82*Row, 240, 24, Soft, true);
	}
	TArray<EGallerySpace> Modes;
	for (const FGalleryResult& Result : Results)
		if (Result.Workload.Round == TotalRounds) Modes.AddUnique(Result.Workload.Space);
	Modes.Sort([](EGallerySpace A, EGallerySpace B) { return int32(A) < int32(B); });
	const double Col = 870. / Modes.Num();
	for (int32 Index = 0; Index < Modes.Num(); ++Index)
	{
		const double Right = 1311. - (Modes.Num()-Index-1)*Col;
		Label(GalleryTiming::Name(Modes[Index]), Right-Col, 341, Col, 25, Main, true, true);
		Label(TEXT("FPS     /     P95 ms"), Right-Col, 375, Col, 17, Muted, false, true);
		for (int32 Row = 0; Row < 5; ++Row)
		{
			const FGalleryResult* Match = Results.FindByPredicate([&](const FGalleryResult& Result)
			{
				const FGalleryCase& C = Result.Workload;
				return C.Round == TotalRounds && C.Space == Modes[Index] && C.Motion == MotionOrder[Row] && C.bSweep == (Row == 4);
			});
			if (!Match) continue;
			Label(FString::Printf(TEXT("%.1f"), Match->Stats.Fps), Right-Col, 441 + 82*Row, Col-130, 28, Mint, true, true);
			Label(FString::Printf(TEXT("%.2f"), Match->Stats.P95), Right-122, 441 + 82*Row, 122, 24, Main, false, true);
		}
	}
	Box(Scorecard, 173, 811, 1138, 1, Divider);
	Label(TEXT("Full CSV + JSON in Saved/Benchmarks"), 173, 866, 690, 21, Muted);
	Label(TEXT("Click to close     /     R"), 863, 866, 448, 21, Mint, true, true);
	RegisterDreamWidgetHierarchy(Scorecard);
}
