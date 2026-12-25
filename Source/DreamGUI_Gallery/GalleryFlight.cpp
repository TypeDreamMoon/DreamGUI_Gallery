#include "GalleryShowcase.h"

#include "Controls/DreamProgressBar.h"
#include "Controls/DreamSlider.h"
#include "Controls/DreamToggle.h"

UDreamWidget* FGalleryShowcase::Ship(double X, double Y, double K, FColor Hull, UDreamWidget* Parent)
{
	using namespace GalleryInk;
	auto* Vessel = Node(X - 110, Y - 150, 220, 300, Parent);
	Scale(Vessel, K);
	Vessel->SetRenderTransformAngle(33);
	auto Rect = [&](double Left, double Top, double W, double H, FColor Ink, float R)
	{
		return Box(Left, Top, W, H, Ink, R, Vessel);
	};
	// A capsule, two swept fins, a two-piece nozzle and an inset porthole.
	for (int32 Sign : { -1, 1 })
	{
		Rect(81 + Sign * 53, 141, 58, 91, Hull, 18)->GetWidget()->SetRenderTransformAngle(Sign * -25.f);
	}
	Rect(73, 199, 74, 31, FColor(37, 51, 86), 11);
	Rect(78, 222, 64, 16, Sky, 7);
	UDreamRectBlock* Jet = Rect(84, 239, 52, 58, Sand, 25);
	Ramp(Jet, FColor(255, 251, 202), Peach);
	Rect(99, 236, 22, 40, Paper, 11);
	Rect(60, 28, 100, 180, Paper, 50);
	Rect(60, 43, 100, 66, Paper, 16);
	Dot(110, 66, 50, Hull, Vessel);
	Rect(60, 67, 100, 79, Paper, 0);
	Rect(60, 67, 100, 10, Mix(Hull, Night, .18), 2);
	Rect(63, 159, 94, 33, Hull, 13);
	Dot(110, 117, 31, Mix(Hull, Night, .65), Vessel);
	Dot(110, 117, 23, FColor(96, 205, 243), Vessel);
	Dot(102, 110, 7, Paper, Vessel);
	Rect(104, 173, 12, 41, FColor(45, 67, 102), 5);
	Animate.Add([this, Flame = Jet->GetWidget()](double)
	{
		Flame->SetRenderScale(FVector(1., .84 + .13 * FMath::Sin(Age * 24.),
			.50 + Flight.Power * .63 + .12 * FMath::Cos(Age * 33.) + .36 * Flight.Boost));
	});
	return Vessel;
}

void FGalleryShowcase::FlightDeck()
{
	using namespace GalleryInk;
	auto* Space = Box(72, 216, 1196, 744, Night, 26);
	Ramp(Space, FColor(19, 24, 60), FColor(78, 42, 90), 146);
	auto* Art = Space->GetWidget();
	auto* Dust = Node(0, 0, 1196, 744, Art);
	Stars(Dust, 112, 4201);
	const FColor Hulls[] = { Peach, Mint, Iris };
	const FColor Hull = Hulls[Flight.Hull];
	for (int32 I = 0; I < 4; ++I)
		Ring(926, 278, 157 + I * 30, 1.4f, Alpha(Peach, uint8(88 - I * 18)), Art);
	auto* Planet = Dot(926, 278, 144, Peach, Art);
	Ramp(Planet, Sand, FColor(237, 77, 111), 171);
	for (int32 I = 0; I < 6; ++I)
	{
		const double DY = 14. + I * 23.;
		const double HW = FMath::Sqrt(144*144. - DY*DY);
		Box(926-HW, 278+DY, HW*2, 3 + I*1.6, FColor(100, 45, 91, 174), 4, Art);
	}
	Dot(243, 484, 59, FColor(139, 120, 219), Art);
	Dot(227, 468, 17, FColor(103, 98, 191), Art);
	Dot(263, 493, 10, FColor(103, 98, 191), Art);
	Line(153, 508, 333, 460, 8, Alpha(Paper, 169), Art);
	for (int32 I = 0; I < 17; ++I)
	{
		const double R = 1.25 + (I % 3) * .84;
		auto* Tail = Box(0, 0, R * 1.6, 12. + (I % 5) * 5, Alpha(Iris, 158), float(R), Dust)->GetWidget();
		Tail->SetRenderTransformAngle(33);
		Animate.Add([this, I, Tail](double)
		{
			const double P = FMath::Frac(Age * .31 + I * .37);
			Move(Tail, 142 + FMath::Fmod(I * 439., 889.) - 112 * P, 102 + P * 557.);
			Tail->SetRenderOpacity(float(FMath::Sin(P * UE_PI)));
		});
	}
	auto* Craft = Ship(530, 370, 1.32, Hull, Art);
	Text(44, 55, 550, 22, TEXT("ODYSSEY    /    07"), Paper, true, HAlign::Left, Art);
	Text(44, 91, 550, 20, L(TEXT("Orbital test flight"), TEXT("近地轨道试飞")), Muted, false, HAlign::Left, Art);
	auto* Velocity = Text(44, 635, 520, 56, TEXT("0 km/h"), Paper, true, HAlign::Left, Art);
	auto* Position = Text(46, 694, 560, 22, TEXT(""), Muted, false, HAlign::Left, Art);
	auto* Burn = Text(723, 692, 426, 22, TEXT(""), Sand, true, HAlign::Right, Art);
	Meter(893, 864, 328, Sand);

	Box(1296, 216, 552, 744, Surface, 26);
	Text(1340, 277, 465, 32, L(TEXT("Engine controls"), TEXT("引擎调节")), Paper, true);
	Text(1340, 349, 258, 25, L(TEXT("Throttle"), TEXT("推进功率")), Muted);
	auto* Power = Text(1610, 349, 194, 26, TEXT(""), Peach, true, HAlign::Right);
	Slider(0, 1332, 372, 481, 0, 1, Flight.Power, Peach);
	Text(1340, 475, 260, 25, L(TEXT("Altitude"), TEXT("飞行高度")), Muted);
	auto* Height = Text(1580, 475, 224, 26, TEXT(""), Paper, true, HAlign::Right);
	Slider(1, 1332, 498, 481, 0, 1, Flight.Altitude, Sky);
	Box(1340, 586, 464, 1, Edge);
	Text(1340, 634, 360, 25, L(TEXT("Star trails"), TEXT("星光轨迹")), Paper, true);
	Toggle(1754, 603, Flight.bStars, Peach);
	Text(1340, 716, 440, 23, L(TEXT("Hull colour"), TEXT("飞船涂装")), Muted);
	for (int32 I = 0; I < 3; ++I)
	{
		auto* Pick = Box(1340 + I * 159, 751, 146, 54, Hulls[I], 13);
		if (Flight.Hull == I) Border(Pick, Paper, 4);
		Hit(Pick, [this, I]() { Flight.Hull = I; bRebuild = true; });
	}
	auto* Fire = Button(1340, 852, 464, 70, TEXT(""), [this]()
	{
		if (Flight.Boost <= 0) { Flight.Boost = 1.; ++Flight.Launches; }
	}, Peach, Black, 25);
	Animate.Add([this, Dust, Craft, Power, Height, Velocity, Position, Fire, Burn](double Delta)
	{
		if (!Faders[0] || !Faders[1] || !Switch || !Gauge) return;
		Flight.Power = Faders[0]->GetValue();
		Flight.Altitude = Faders[1]->GetValue();
		Flight.bStars = Switch->GetIsOn();
		Dust->SetShown(Flight.bStars);
		Flight.Boost = FMath::Max(0., Flight.Boost - Delta / 2.4);
		const double Pulse = FMath::Sin(Flight.Boost * UE_PI);
		Move(Craft, 430. + Flight.Power * 184. + Pulse * 96. + FMath::Sin(Age * .75)*16.,
			498. - Flight.Altitude * 246. + 10. * FMath::Sin(Age * 2.2) - Pulse * 58.);
		const int32 Km = 180 + FMath::RoundToInt(Flight.Altitude * 520.f);
		Write(Power, FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Flight.Power * 100.f)));
		Write(Height, FString::Printf(TEXT("%d km"), Km));
		Write(Velocity, FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(Flight.Power * 18400. + Pulse * 8600.)));
		Write(Position, bChinese ? FString::Printf(TEXT("高度  %d km      /      点火  %d 次"), Km, Flight.Launches) : FString::Printf(TEXT("Altitude  %d km      /      Burns  %d"), Km, Flight.Launches));
		Gauge->SetPercent(float(1. - Flight.Boost));
		Write(Burn, Flight.Boost > 0 ? L(TEXT("RECHARGING"), TEXT("正在充能")) : L(TEXT("BOOST READY"), TEXT("加速就绪")));
		Write(Fire, Flight.Boost > 0 ? FString::Printf(TEXT("%.1f s"), Flight.Boost * 2.4) : L(TEXT("Engage boost"), TEXT("点火加速")));
	});
}
