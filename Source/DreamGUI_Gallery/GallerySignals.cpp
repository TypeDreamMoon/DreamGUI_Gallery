#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Core/Components/DreamCanvas.h"
#include "DreamUIBPLibrary.h"
#include "Extensions/DreamWorldBatch.h"

namespace GalleryRadar
{
	constexpr int32 Returns = 2048;
	const FVector2D Locations[] = { {211, 212}, {435, 550}, {619, 302}, {870, 495}, {987, 161} };
	const TCHAR* const Stations[] = { TEXT("ALTA"), TEXT("NIX"), TEXT("LYRA"), TEXT("VEGA"), TEXT("SOL") };
}

void FGalleryShowcase::SetSignalPose()
{
	if (!WorldDisplay.IsValid() || S.Viewport.X < 1 || S.Viewport.Y < 1) return;
	const double Fit = GalleryLayout::Fit(S.Viewport) * GalleryLayout::DesignW / S.Viewport.X;
	const double Yaw = Signals.bTilt ? 13. + 4. * FMath::Sin(Signals.Time * .64) : 0.;
	const double Angle = Signals.bTilt ? 5. : 0.;
	// Use the actual perspective camera. The screen furniture leaves an opening
	// onto this board and never handles a click intended for a world button.
	S.Owner.SetActorTransform(FTransform(FRotator(Angle, Yaw, 0), FVector(960., (Signals.bTilt ? -315. : -285.) * Fit, -43. * Fit),
		FVector(Fit * (Signals.bTilt ? .79 : .938))));
}

void FGalleryShowcase::SignalMap()
{
	using namespace GalleryRadar;
	using namespace GalleryInk;
	UDreamWidget* Base = UDreamUIBPLibrary::ConstructWidget(S.Owner.GetWorld(), TEXT("SignalAtlas"), nullptr);
	if (!Base) { S.Failure(TEXT("Signal atlas root unavailable")); return; }
	WorldDisplay.Reset(Base);
	Base->SetSizeDelta(FVector2D(1200, 760));
	auto* Canvas = Base->AddComponent<UDreamCanvas>();
	Canvas->SetRenderMode(EDreamRenderMode::WorldSpace_DreamUI);
	Canvas->SetBlendDepth(0.f);
	SetSignalPose();
	if (!UDreamUIBPLibrary::AttachWidgetToSceneComponent(Base, S.Owner.GetRootComponent()))
	{
		S.Failure(TEXT("Cannot anchor signal atlas"));
		return;
	}
	auto* Atlas = Box(0, 0, 1200, 760, Night, 28, Base);
	Ramp(Atlas, FColor(11, 45, 70), FColor(8, 22, 37), 150.f);
	Border(Atlas, FColor(59, 114, 142), 2);
	auto* Map = Atlas->GetWidget();
	for (int32 I=1; I<20; ++I) Box(60*I, 49, 1, 663, Alpha(Sky, 30), 0, Map);
	for (int32 I=1; I<12; ++I) Box(44, 20+60*I, 1112, 1, Alpha(Sky, 30), 0, Map);
	for (int32 I=1; I<=4; ++I) Ring(600, 380, 80*I, 2, Alpha(Sky, 64), Map);
	Text(47, 51, 520, 23, TEXT("NETWORK    /    SECTOR   14"), Sky, true, HAlign::Left, Map);
	Text(645, 706, 505, 21, TEXT("N    48.21      E    126.35"), Muted, true, HAlign::Right, Map);

	auto* Radar = Node(282, 62, 636, 636, Map);
	Line(318, 318, 601, 318, 2, Alpha(Mint, 196), Radar);
	for (int32 I=1; I<=16; ++I)
	{
		const double A = I*.026;
		Line(318, 318, 318 + 283*FMath::Cos(A), 318 - 283*FMath::Sin(A), 6, Alpha(Mint, uint8(33-I*2)), Radar);
	}
	Dot(600, 380, 9, Mint, Map);
	for (int32 I = 0; I < 5; ++I)
	{
		const auto& A = Locations[I];
		const auto& B = Locations[(I+1)%5];
		Line(A.X, A.Y, B.X, B.Y, 2.5f, Alpha(Sky, 144), Map);
	}

	auto* Layer = Node(0, 0, 1200, 760, Map);
	Batch = Layer->CreateNewVisual<UDreamWorldBatch>();
	TArray<FDreamWorldBatchItem> Items;
	Items.Reserve(Returns + 5);
	FRandomStream Random(807);
	for (int32 I = 0; I < Returns; ++I)
	{
		const double X = Random.FRandRange(-555.f, 555.f);
		const double Y = Random.FRandRange(-305.f, 305.f);
		const double Noise = FMath::Sin(X*.024) + FMath::Cos(Y*.033) + FMath::Sin((X+Y)*.017);
		auto& Item = Items.AddDefaulted_GetRef();
		Item.Id = 100 + I;
		Item.Shape = EDreamWorldBatchShape::Icon;
		Item.LocalTransform.SetTranslation(FVector(0., X, Y));
		Item.Size = Noise > .55 ? FVector2D(5, 5) : FVector2D(2.7, 2.7);
		Item.Color = Alpha(Noise > .55 ? Mint : Sky, uint8(65. + 14.*Noise));
		Item.bStatic = true;
	}
	TArray<UDreamRectBlock*> Rings;
	for (int32 I=0; I<5; ++I)
	{
		const auto P = Locations[I];
		auto& Bar = Items.AddDefaulted_GetRef();
		Bar.Id = I + 1;
		Bar.Shape = EDreamWorldBatchShape::Bar;
		Bar.LocalTransform.SetTranslation(FVector(0., P.X - 600., 380. - P.Y - 93.));
		Bar.Size = FVector2D(131, 11);
		Bar.Progress = Signals.Charge[I];
		Bar.Color = Mint;
		Bar.TrackColor = FColor(53, 80, 107);
		auto* Face = Dot(P.X, P.Y, 36, Well, Map);
		Rings.Add(Face);
		Border(Face, Sky, 4);
		Beacons[I] = Face->GetWidget();
		auto* Target = Box(P.X-82, P.Y-47, 164, 141, FColor(0,0,0,0), 0, Map);
		Hit(Target, [this, I]() { Signals.Focus = I; Signals.Pulse = 0.; }, false);
		Dot(P.X, P.Y, 15, Sky, Map);
		Box(P.X-71, P.Y+40, 142, 41, Night, 7, Map);
		Text(P.X-70, P.Y+60, 140, 24, Stations[I], Paper, true, HAlign::Center, Map);
	}
	auto* Halo = Ring(0, 0, 59, 3, Mint, Map)->GetWidget();
	RegisterDreamWidgetHierarchy(Map);
	if (Batch->SetItems(Items) != Items.Num()) { S.Failure(TEXT("Incomplete atlas batch")); return; }
	Box(1296, 216, 552, 744, Surface, 26);
	Text(1340, 274, 465, 22, L(TEXT("SELECTED BEACON"), TEXT("当前信标")), Sky, true);
	auto* Name = Text(1340, 346, 310, 64, TEXT(""), Paper, true);
	auto* Percent = Text(1629, 344, 175, 35, TEXT(""), Mint, true, HAlign::Right);
	Box(1340, 409, 464, 13, Edge, 6);
	auto* Energy = Box(1340, 409, 1, 13, Mint, 6)->GetWidget();
	auto* Detail = Text(1340, 474, 470, 22, TEXT(""), Muted);
	auto* CountText = Text(1340, 521, 470, 22, TEXT(""), Muted);
	Box(1340, 566, 464, 1, Edge);
	auto* Tilt = Button(1340, 607, 222, 65, TEXT(""), [this]() { Signals.bTilt = !Signals.bTilt; });
	auto* Live = Button(1582, 607, 222, 65, TEXT(""), [this]() { Signals.bLive = !Signals.bLive; });
	Button(1340, 700, 464, 65, L(TEXT("Next beacon"), TEXT("下一个信标")), [this]()
	{
		Signals.Focus = (Signals.Focus+1)%5;
		Signals.Pulse = 0.;
	});
	Button(1340, 824, 464, 98, L(TEXT("Send a pulse"), TEXT("发送能量脉冲")), [this]()
	{
		float& V = Signals.Charge[Signals.Focus];
		V = V >= .999f ? .2f : FMath::Min(1.f, V + .2f);
		Batch->SetProgress(Signals.Focus+1, V);
		Signals.Pulse = 1.;
		++Signals.Pings;
	}, Sky, Black, 25);
	Animate.Add([this, Name, Percent, Energy, CountText, Detail, Tilt, Live, Radar, Halo, Rings](double Delta)
	{
		using namespace GalleryRadar;
		if (Signals.bLive) Signals.Time += Delta;
		Signals.Pulse = FMath::Max(0., Signals.Pulse - Delta);
		SetSignalPose();
		Radar->SetRenderTransformAngle(float(FMath::Fmod(Signals.Time * 42., 360.)));
		const int32 Id = Signals.Focus;
		Move(Halo, Locations[Id].X, Locations[Id].Y);
		Scale(Halo, .83 + .08 * FMath::Sin(Signals.Time*3.) + (1.-Signals.Pulse)*Signals.Pulse*5.);
		for (int32 I=0; I<5; ++I) Rings[I]->SetBorderColor(I==Id ? Mint : Sky);
		Write(Name, Stations[Id]);
		const float Fraction = Signals.Charge[Id];
		Write(Percent, FString::Printf(TEXT("%d %%"), FMath::RoundToInt(100.f*Fraction)));
		Energy->SetSizeDelta(FVector2D(464.*Fraction, 13.));
		Place(Energy, 1340, 409);
		const auto Stats = Batch->GetBatchStats();
		Write(Detail, bChinese ? FString::Printf(TEXT("批量图元   %d       分段   %d"), Stats.ItemCount, Stats.SegmentCount) :
			FString::Printf(TEXT("Batch items   %d       Segments   %d"), Stats.ItemCount, Stats.SegmentCount));
		Write(CountText, bChinese ? FString::Printf(TEXT("已发送脉冲   %d"), Signals.Pings) :
			FString::Printf(TEXT("Pulses sent   %d"), Signals.Pings));
		Write(Tilt, Signals.bTilt ? L(TEXT("Front view"), TEXT("切至正视")) : L(TEXT("Tilt view"), TEXT("切至透视")));
		Write(Live, Signals.bLive ? L(TEXT("Freeze"), TEXT("冻结扫描")) : L(TEXT("Resume"), TEXT("继续扫描")));
	});
}
