#include "GalleryShowcase.h"
#include "Event/DreamPointerEventData.h"
#include "Interaction/UIEventTrigger.h"

void FGalleryShowcase::Cover(int32 Index, UDreamWidget* Art)
{
	using namespace GalleryInk;
	auto* Back = CastChecked<UDreamRectBlock>(Art->GetVisual());
	switch (Index)
	{
	case 1:
	{
		Ramp(Back, FColor(8, 40, 63), Night, 170);
		struct FCell { UDreamWidget* Node; UDreamRectBlock* Ink; double Phase; };
		TArray<FCell> Dots;
		for (int32 Y=0; Y<14; ++Y)
		{
			for (int32 X=0; X<41; ++X)
			{
				const double Phase = X*.31 + Y*.29 + 1.3 * FMath::Sin(X*.16 - Y*.25);
				auto* Tile = Box(16 + X*12.7, 17 + Y*13.3, 10, 7, FColor::White, 1.4f, Art);
				Dots.Add({Tile->GetWidget(), Tile, Phase});
			}
		}
		Animate.Add([this, Dots = MoveTemp(Dots), Last = -1.](double) mutable
		{
			if (Age - Last < 1./30.) return;
			Last = Age;
			for (const auto& Cell : Dots)
			{
				const double A = Cell.Phase - Age*1.5;
				const double C = .5 + .5*FMath::Sin(A);
				Cell.Node->SetRenderTransformAngle(float(58.*FMath::Cos(A)));
				Cell.Ink->SetColor(C < .55 ? Mix(FColor(20, 47, 115), Sky, C/.55) : Mix(Sky, Mint, (C-.55)/.45));
			}
		});
		break;
	}
	case 2:
	{
		Ramp(Back, FColor(43, 28, 74), FColor(111, 50, 83), 135);
		Stars(Art, 38, 592);
		Dot(391, 101, 80, Peach, Art);
		Ramp(Dot(391, 101, 79, Peach, Art), Sand, FColor(240, 95, 71));
		for (int32 I=0; I<4; ++I)
		{
			const double DY = I*15 + 14.;
			const double H = FMath::Sqrt(80.*80. - DY*DY);
			Box(391 - H, 101+DY, H*2, 2.5+I, FColor(121, 49, 87), 1, Art);
		}
		Line(158, 192, 203, 123, 3, Alpha(Paper, 128), Art);
		Line(90, 171, 149, 81, 4, Alpha(Peach, 188), Art);
		auto* Craft = Ship(249, 103, .69, Peach, Art);
		Animate.Add([this, Craft](double) { Move(Craft, 243 + 13*FMath::Sin(Age*1.4), 105 + 7*FMath::Cos(Age*2.)); });
		break;
	}
	case 3:
	{
		Ramp(Back, FColor(42, 30, 87), FColor(65, 43, 118), 143);
		for (int32 I=0; I<8; ++I) Box(60+I*62, 24, 1, 164, Alpha(Iris, 48), 0, Art);
		for (int32 I=0; I<4; ++I) Box(42, 41+44*I, 464, 1, Alpha(Iris, 48), 0, Art);
		auto F = [](double T) { return 166. - 110. * Ease(2, T); };
		for (int32 I=0; I<60; ++I)
		{
			const double T = I/60., U = (I+1)/60.;
			Line(61 + 430*T, F(T), 61 + 430*U, F(U), 3.5f, Alpha(Iris, 205), Art);
		}
		for (int32 I=0; I<9; ++I)
		{
			auto* NodeDot = Dot(0, 0, I==8 ? 16. : 3.+I*1.2, I==8 ? Paper : Alpha(Iris, uint8(60+I*22)), Art)->GetWidget();
			Animate.Add([this, NodeDot, I, F](double)
			{
				const double T = .5 + .5 * FMath::Sin(Age*1.8 - (8-I)*.102);
				Move(NodeDot, 61+430*T, F(T));
			});
		}
		break;
	}
	case 4:
	{
		Ramp(Back, FColor(9, 44, 63), FColor(15, 78, 94));
		Stars(Art, 59, 1881);
		for (int32 I=1; I<5; ++I) Ring(279, 109, I*24, 1.5, Alpha(Sky, 128), Art);
		const FVector2D Points[] = { {71, 127}, {180, 61}, {279, 109}, {388, 156}, {485, 76} };
		for (int32 I=1; I<5; ++I)
		{
			const auto& P=Points[I-1];
			const auto& Q=Points[I];
			Line(P.X, P.Y, Q.X, Q.Y, 2, Sky, Art);
		}
		for (const auto& P : Points)
		{
			Dot(P.X, P.Y, 18, FColor(11, 43, 57), Art);
			Ring(P.X, P.Y, 17, 3, Mint, Art);
			Dot(P.X, P.Y, 7, Mint, Art);
		}
		auto* Arm = Node(188, 18, 182, 182, Art);
		Line(91, 91, 182, 91, 3, Mint, Arm);
		Animate.Add([this, Arm](double) { Arm->SetRenderTransformAngle(float(FMath::Fmod(Age*55., 360.))); });
		break;
	}
	case 5:
	{
		Ramp(Back, FColor(255, 236, 176), FColor(253, 183, 98));
		const FColor Ink(37, 26, 62);
		Box(98, 38, 1, 136, Alpha(Ink, 144), 0, Art);
		Box(74, 164, 403, 2, Alpha(Ink, 144), 0, Art);
		Text(103, 94, 273, 159, TEXT("Aa"), Ink, true, HAlign::Left, Art);
		Dot(405, 106, 61, FColor(240, 79, 49), Art);
		for (int32 I=0; I<7; ++I) Box(371 + I*11, 42, 2, 136, FColor(255, 200, 134), 0, Art);
		Line(322, 161, 488, 55, 5, Ink, Art);
		break;
	}
	case 6:
	{
		Ramp(Back, FColor(45, 27, 67), FColor(85, 39, 76), 134);
		Stars(Art, 25, 801);
		const int32 Ids[] = { 0, 4, 3 };
		for (int32 I=0; I<3; ++I)
		{
			auto* Plate = Box(78 + I*137, 48, 121, 124, FColor(36, 26, 60), 21, Art);
			Border(Plate, Alpha(I==1 ? Sand : Pink, 165), 2);
			Emblem(60, 62, .83, Ids[I], Plate->GetWidget());
			Animate.Add([this, Tile = Plate->GetWidget(), I](double)
			{
				Move(Tile, 138 + I*137, 112 + 8*FMath::Sin(Age*1.8+I*.9));
				Tile->SetRenderTransformAngle(float((I-1)*9. + FMath::Sin(Age+I)*2.));
			});
		}
		break;
	}
	default: break;
	}
}

void FGalleryShowcase::HarborSpotlight()
{
	using namespace GalleryInk;
	const auto Kind=EGalleryPage::Harbor;
	const auto Theme=Accent(Kind);
	auto* Banner=Box(72,131,1776,137,Surface,22);
	Border(Banner,Edge,1.6f);
	auto* E=Hit(Banner,[this,Kind]() { Go(Kind); }, false);
	const TWeakPtr<FGalleryShowcase> Weak=AsShared();
	const uint32 Token=Epoch;
	E->GetOnPointerEnterEvent().AddLambda([Weak,Token](UDreamPointerEventData*)
	{
		if (auto Show=Weak.Pin(); Show && Show->Epoch==Token) { Show->HoverCard=6; Show->KeyCard=-1; }
	});
	E->GetOnPointerExitEvent().AddLambda([Weak,Token](UDreamPointerEventData*)
	{
		if (auto Show=Weak.Pin(); Show && Show->Epoch==Token && Show->HoverCard==6) Show->HoverCard=-1;
	});
	auto* Art=Box(84,142,412,115,Well,13);
	Ramp(Art,FColor(44,108,173),FColor(253,163,99),148);
	Dot(404,186,33,Sand);
	Box(85,215,410,39,FColor(31,125,151),11);
	Box(85,212,410,12,FColor(31,125,151));
	for (int32 I=0; I<21; ++I) Box(97+I*18,222+(I*17)%26,10+(I*7)%12,2,Alpha(Paper,94),1);
	Box(184,205,139,29,FColor(33,55,83),14);
	Box(197,199,119,15,FColor(85,151,91),8);
	Box(229,165,24,39,Paper);
	Box(229,177,24,12,FColor(241,77,52));
	Box(223,163,36,6,Night,2);
	Box(231,151,20,12,Sand);
	Box(226,146,30,6,Peach,3);
	auto* Shine=Box(251,155,100,3,Alpha(Sand,178),1);
	Box(101,153,61,36,Alpha(Night,210),9);
	Text(101,171,61,21,TEXT("07"),Theme,true,HAlign::Center);
	Text(531,180,373,33,Title(Kind),Paper,true);
	Text(532,224,896,22,Subtitle(Kind),Muted);
	Box(1553,167,260,66,Theme,14);
	Text(1553,200,260,24,L(TEXT("Enter 3D scene   >"),TEXT("进入 3D 场景   >")),Night,true,HAlign::Center);
	Animate.Add([this, Banner, Shine, Theme](double)
	{
		const bool bHot=(KeyCard>=0 ? KeyCard : HoverCard)==6;
		Banner->SetBorderColor(bHot ? Theme : Edge);
		Banner->SetBodyColor(bHot ? Mix(Surface,Theme,.1) : Surface);
		Shine->GetWidget()->SetSizeDelta({18.+99.*FMath::Abs(FMath::Sin(Age*.89)),3});
		Place(Shine->GetWidget(),251,155);
	});
}

void FGalleryShowcase::Home()
{
	using namespace GalleryInk;
	const TWeakPtr<FGalleryShowcase> Weak = AsShared();
	const uint32 Token = Epoch;
	HarborSpotlight();
	for (int32 I = 0; I < 6; ++I)
	{
		const auto Kind = EGalleryPage(I+1);
		const FColor Theme = Accent(Kind);
		const double X = 72 + 600 * (I%3), Y = 289 + 348 * (I/3);
		auto* Card = Box(X, Y, 576, 325, Surface, 24);
		Border(Card, Edge, 1.5f);
		auto* Event = Hit(Card, [this, Kind]() { Go(Kind); }, false);
		Event->GetOnPointerEnterEvent().AddLambda([Weak, Token, I](UDreamPointerEventData*)
		{
			if (auto View=Weak.Pin(); View && View->Epoch == Token)
			{
				View->HoverCard = I;
				View->KeyCard = -1;
			}
		});
		Event->GetOnPointerExitEvent().AddLambda([Weak, Token, I](UDreamPointerEventData*)
		{
			if (auto View=Weak.Pin(); View && View->Epoch == Token && View->HoverCard == I) View->HoverCard = -1;
		});
		auto* Panel = Card->GetWidget();
		auto* Art = Box(12, 12, 552, 216, Well, 16, Panel)->GetWidget();
		Cover(I+1, Art);
		Box(27, 27, 56, 39, Alpha(Night, 223), 9, Panel);
		Text(27, 46, 56, 21, FString::Printf(TEXT("%02d"), I+1), Theme, true, HAlign::Center, Panel);
		Text(28, 254, 446, 32, Title(Kind), Paper, true, HAlign::Left, Panel);
		Text(28, 298, 514, 21, Subtitle(Kind), Muted, false, HAlign::Left, Panel);
		auto* Arrow = Dot(522, 256, 22, Alpha(Theme, 25), Panel);
		Line(514, 264, 529, 249, 3., Theme, Panel);
		Line(517, 249, 529, 249, 3., Theme, Panel);
		Line(529, 249, 529, 261, 3., Theme, Panel);
		Animate.Add([this, I, Theme, Card, Arrow](double)
		{
			const bool bOver = (KeyCard >= 0 ? KeyCard : HoverCard) == I;
			Card->SetBodyColor(bOver ? Mix(Surface, Theme, .09) : Surface);
			Card->SetBorderColor(bOver ? Theme : Edge);
			Arrow->SetBodyColor(Alpha(Theme, bOver ? 92 : 25));
		});
	}
}
