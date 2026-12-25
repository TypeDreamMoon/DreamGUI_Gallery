#include "GalleryShowcase.h"
#include "Controls/DreamSlider.h"
#include "Event/DreamPointerEventData.h"
#include "Interaction/UIEventTrigger.h"

double FGalleryShowcase::Ease(int32 Curve, double T)
{
	T = FMath::Clamp(T, 0., 1.);
	if (T == 0. || T == 1.) return T;
	switch (Curve)
	{
	case 1: return T*T*(3. - 2.*T);
	case 2:
	{
		const double U = T - 1.;
		return 1. + U*U*(2.7*U + 1.7);
	}
	case 3: return 1. - FMath::Exp(-5.4*T) * FMath::Cos(14.*T) * (1. - T);
	default: return T;
	}
}

void FGalleryShowcase::MotionLab()
{
	using namespace GalleryInk;
	auto* Panel = Box(72, 216, 1196, 744, Surface, 26);
	Ramp(Panel, FColor(30, 29, 60), FColor(12, 21, 41), 141);
	constexpr double Left = 166, Right = 1197, Base = 639, Range = 257;
	Text(119, 269, 460, 21, L(TEXT("VALUE  /  TIME"), TEXT("数值  /  时间")), Iris, true);
	auto* Readout = Text(738, 269, 469, 23, TEXT(""), Paper, true, HAlign::Right);
	for (int32 I = 0; I <= 8; ++I)
	{
		const double X = Left + (Right-Left) * I/8.;
		Box(X, 314, 1, 325, Edge);
		if (I%2 == 0) Text(X-40, 669, 80, 18, FString::Printf(TEXT("%.2f"), I/8.), Muted, false, HAlign::Center);
	}
	for (int32 I = 0; I <= 5; ++I)
	{
		const double Y = Base - I * Range/4.;
		Box(Left, Y, Right-Left, 1, I == 4 ? Alpha(Iris, 130) : Edge);
		if (I == 0 || I == 4) Text(90, Y, 60, 18, I == 4 ? TEXT("1.0") : TEXT("0.0"), Muted, false, HAlign::Right);
	}
	for (int32 I = 0; I < 42; ++I)
	{
		const double T = I / 42.;
		Line(Left + (Right-Left)*T, Base - Range*T, Left + (Right-Left)*(T+.011), Base - Range*(T+.011), 2, Alpha(Muted, 160));
	}
	constexpr int32 Samples = 108;
	for (int32 I = 0; I < Samples; ++I)
	{
		const double A = double(I) / Samples, B = double(I+1) / Samples;
		Line(Left + (Right-Left)*A, Base - Range*Ease(Motion.Curve, A),
			Left + (Right-Left)*B, Base - Range*Ease(Motion.Curve, B), 5, Mix(Sky, Iris, A));
	}
	auto* Guide = Box(Left, 315, 2, 324, Alpha(Paper, 135))->GetWidget();
	auto* Glow = Dot(0, 0, 24, Alpha(Iris, 56))->GetWidget();
	auto* Probe = Dot(0, 0, 12, Paper)->GetWidget();
	auto* Scrub = Box(Left-6, 303, Right-Left+12, 350, FColor(0,0,0,0));
	auto* Events = Hit(Scrub, nullptr, false);
	const TWeakPtr<FGalleryShowcase> Weak = AsShared();
	const auto Token = Epoch;
	auto Seek = [Weak, Token](UDreamPointerEventData* Event)
	{
		if (auto View = Weak.Pin(); View && Event && View->Epoch == Token)
		{
			View->Motion.Progress = FMath::Clamp((View->PointerPosition(Event).X - 166.) / 1031., 0., 1.);
			View->Motion.bPlaying = false;
			View->Motion.bReturning = false;
			if (View->Faders[0]) View->Faders[0]->SetValue(float(View->Motion.Progress));
		}
	};
	Events->GetOnPointerDownEvent().AddLambda(Seek);
	Events->GetOnPointerDragEvent().AddLambda(Seek);
	Box(119, 705, 1097, 1, Edge);
	Line(173, 779, 1176, 779, 2, Alpha(Iris, 75));
	for (int32 I=0; I<2; ++I)
	{
		const double Tick = 174. + I * 801.;
		Line(Tick, 748, Tick, 810, 2, Alpha(Iris, 155));
		Text(Tick-60, 831, 120, 17, I ? TEXT("1.0") : TEXT("0.0"), Muted, true, HAlign::Center);
	}
	for (int32 I = 0; I < 23; ++I)
	{
		auto* GhostDot = Dot(0, 0, 3. + I * .36, Alpha(Iris, uint8(36 + 7 * I)))->GetWidget();
		Animate.Add([this, I, GhostDot](double)
		{
			const double Drift = (Motion.bReturning ? 1. : -1.) * (23-I) * .012;
			const double E = Ease(Motion.Curve, Motion.Progress + Drift);
			Move(GhostDot, 174. + 801. * E, 779.);
		});
	}
	auto* Shuttle = Box(0, 0, 59, 59, Iris, 16)->GetWidget();
	Box(16, 16, 27, 27, Night, 8, Shuttle);
	Slider(0, 141, 854, 1079, 0, 1, float(Motion.Progress), Iris);

	Box(1296, 216, 552, 744, Surface, 26);
	Text(1340, 279, 468, 32, L(TEXT("Easing"), TEXT("缓动方式")), Paper, true);
	const TCHAR* Curves[] = { L(TEXT("Linear"), TEXT("线性")), L(TEXT("Smooth"), TEXT("平滑")),
		L(TEXT("Overshoot"), TEXT("回弹")), L(TEXT("Spring"), TEXT("弹簧")) };
	for (int32 I = 0; I < 4; ++I)
		Choice(1340 + (I%2)*240, 331 + (I/2)*82, 224, 68, Curves[I], Motion.Curve == I, [this, I]()
		{
			Motion.Curve = I; bRebuild = true;
		});
	Text(1340, 547, 455, 24, L(TEXT("Playback speed"), TEXT("播放速度")), Muted);
	for (int32 I = 0; I < 3; ++I)
		Choice(1340 + I*159, 584, 146, 61, I == 0 ? TEXT("0.5x") : I == 1 ? TEXT("1x") : TEXT("2x"),
			Motion.Rate == I, [this, I]() { Motion.Rate = I; bRebuild = true; });
	Box(1340, 692, 464, 1, Edge);
	Text(1340, 748, 480, 22, L(TEXT("Drag the graph or the timeline to seek."), TEXT("拖动画面或时间轴，停在任意一帧。")), Muted);
	Text(1340, 790, 480, 22, L(TEXT("The dashed line shows linear motion."), TEXT("虚线表示等速运动，白点为当前采样。")), Muted);
	auto* Play = Button(1340, 851, 265, 70, TEXT(""), [this]() { Motion.bPlaying = !Motion.bPlaying; }, Iris, Black, 25);
	Button(1622, 851, 182, 70, L(TEXT("Replay"), TEXT("重播")), [this]()
	{
		Motion.Progress = 0; Motion.bPlaying = true; Motion.bReturning = false;
		if (Faders[0]) Faders[0]->SetValue(0);
	});
	Animate.Add([this, Guide, Glow, Probe, Shuttle, Play, Readout](double Delta)
	{
		if (!Faders[0]) return;
		const double ScrubTime = Faders[0]->GetValue();
		if (FMath::Abs(ScrubTime - Motion.Progress) > .0001)
		{
			Motion.Progress = ScrubTime;
			Motion.bReturning = false;
			Motion.bPlaying = false;
		}
		if (Motion.bPlaying)
		{
			const double Rates[] = { .5, 1, 2 };
			Motion.Progress += (Motion.bReturning ? -1 : 1) * Delta * Rates[Motion.Rate] / 2.;
			if (Motion.Progress >= 1.) { Motion.Progress = 1.; Motion.bReturning = true; }
			if (Motion.Progress <= 0.) { Motion.Progress = 0.; Motion.bReturning = false; }
			Faders[0]->SetValue(float(Motion.Progress));
		}
		const double E = Ease(Motion.Curve, Motion.Progress);
		const double X = 166. + 1031. * Motion.Progress;
		const double Y = 639. - 257. * E;
		Move(Guide, X, 477.);
		Move(Glow, X, Y);
		Move(Probe, X, Y);
		Move(Shuttle, 174. + 801. * E, 779.);
		Shuttle->SetRenderTransformAngle(float(180. * E));
		Write(Play, Motion.bPlaying ? L(TEXT("Pause"), TEXT("暂停")) : L(TEXT("Play"), TEXT("播放")));
		Write(Readout, FString::Printf(TEXT("t   %.3f      /      f(t)   %.3f"), Motion.Progress, E));
	});
}
