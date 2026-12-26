#include "GalleryRelicMesh.h"

#include <initializer_list>

namespace GalleryRelic
{
namespace Model
{
	using namespace GalleryStudio;

	struct FInk
	{
		EFinish Finish;
		uint32 Tint;
		double Occlusion = 1.;
	};

	constexpr FInk Ceramic{Coat,White}, Edge{Rim,White}, Silver{Metal,0xc4ced9};
	constexpr FInk Gunmetal{Metal,0x505c70}, Graphite{Trim,0x232a38}, Recess{Trim,0x0b101b,.72};
	constexpr FInk Lens{Glass,0x104769}, Cushion{Tyre,0x252c35};
	constexpr FInk Light{Headlamp,White}, Glow{Emission,0xc9c9c9}, Ember{TailLamp,White};

	// A section through a feather. The outer edges are creased, but the
	// highlights along each of the eight faces follow the curve of the spine.
	struct FCut
	{
		double U, Low, High, Width, Chamfer;

		FVector2D Corner(int32 I) const
		{
			const double B=Chamfer;
			const FVector2D Corners[]={
				{Width,Low+B},{Width,High-B},{Width-B,High},{B-Width,High},
				{-Width,High-B},{-Width,Low+B},{B-Width,Low},{Width-B,Low}
			};
			return Corners[I%8];
		}
	};

	struct FRelic
	{
		FSurface& M;
		enum ESpine { Upper, Lower, Handle } Spine = Upper;

		FVector Point(double X,double U,double V) const
		{
			if (Spine==Handle) return {X,V,-U};
			if (Spine==Lower) return {-X,U,32.-V};
			return {X,U,V};
		}

		template<class F>
		void Sweep(FInk Ink,int32 Steps,bool bClosed,F&& Vertex)
		{
			M.Use(Ink.Finish,Ink.Occlusion);
			for (int32 I=0; I<8; ++I)
			{
				M.Skin(Steps,1,Ink.Tint,[&](double U,double V)
				{
					return Vertex(FMath::RoundToInt(U*Steps),I+int32(V));
				});
			}
			if (bClosed) return;
			for (int32 I=1; I<7; ++I)
			{
				M.Tri(Vertex(0,0),Vertex(0,I),Vertex(0,I+1),Ink.Tint);
				M.Tri(Vertex(Steps,0),Vertex(Steps,I+1),Vertex(Steps,I),Ink.Tint);
			}
		}

		// Positive lateral offsets produce paired reliefs on both sides.
		void Feather(FInk Ink,std::initializer_list<FCut> Profile,double OffsetX=0.)
		{
			for (double X : {-OffsetX,OffsetX})
			{
				Sweep(Ink,int32(Profile.size())-1,false,[&](int32 J,int32 I)
				{
					const FCut& S=Profile.begin()[J];
					const FVector2D P=S.Corner(I);
					return Point(X+P.X,S.U,P.Y);
				});
				if (OffsetX==0.) break;
			}
		}

		// Radius in the YZ plane, angle clockwise from the projector's nose.
		void Arc(FInk Ink,double X,double Width,double Inner,double Outer,double Bevel,double Start=0.,double Span=360.)
		{
			const int32 Steps=FMath::Max(2,int32(FMath::CeilToInt(Span/4.)));
			const FCut Ring{0.,Inner,Outer,Width,Bevel};
			for (double Side : {-X,X})
			{
				Sweep(Ink,Steps,Span==360.,[&](int32 J,int32 I)
				{
					const FVector2D P=Ring.Corner(I);
					const double Angle=FMath::DegreesToRadians(Start+Span*J/Steps);
					return FVector(Side+P.X,12.+P.Y*FMath::Cos(Angle),16.-P.Y*FMath::Sin(Angle));
				});
				if (X==0.) break;
			}
		}

		// Flush tapered enamel or engraving on both faces of a panel.
		void Stroke(FInk Ink,double X,FVector2D A,FVector2D B,double W,double Tip)
		{
			M.Use(Ink.Finish,Ink.Occlusion);
			const FVector2D N=FVector2D(A.Y-B.Y,B.X-A.X).GetSafeNormal()*.5;
			for (double Side : {-1.,1.})
			{
				auto At=[&](FVector2D P){return Point(X*Side,P.X,P.Y);};
				M.Quad(At(A-N*(W*Side)),At(B-N*(Tip*Side)),At(B+N*(Tip*Side)),At(A+N*(W*Side)),Ink.Tint);
			}
		}

		void Star(double X,double U,double V,double R)
		{
			for (double Sign : {-1.,1.})
			{
				Stroke(Edge,X,{U,V},{U+R*Sign,V},R*.54,.05);
				Stroke(Edge,X+.02,{U,V},{U,V+R*Sign},R*.55,.05);
			}
			Stroke(Light,X+.04,{U-.15*R,V},{U+.15*R,V},R*.25,R*.25);
		}

		void Body();
		void Jewel(int32 Variant);
		void Wings(int32 Variant);
		void Plume(int32 Variant);
		void Hilt(int32 Variant);
	};

	void FRelic::Body()
	{
		Feather(Graphite,{
			{-93,14,28,7,2},{-84,4,33,11,3},{-69,1,36,14,4},{-41,-5,37,15,4},
			{-27,-9,37,15,4},{-14,-7,36,13,4},{-10,1,31,10,3}
		});
		Feather(Gunmetal,{
			{-80,6,14,10,2},{-72,0,19,13,3},{-57,-5,18,15,3},{-38,-11,13,14,3},
			{-24,-12,9,13,3},{-9,-7,4,9,2},{-4,-5,1,7,2}
		});
		Feather(Edge,{{-42,-9,1,10,1},{-27,-14,3,10,2},{-15,-12,7,8,2},{-4,-7,0,6,2}});
		Feather(Recess,{{-67,30,34,11,1},{-45,29,39,12,2},{-19,28,41,9,2},{-6,27,37,7,2}});
		Feather(Glow,{{-64,32,34,8,.6},{-44,34,40,10,1},{-19,35,42,8,1},{-7,34,39,6,1}});
		Feather(Ceramic,{{-69,33,35,5,.7},{-48,37,42,10,1.7},{-26,39,45,11,2},{-12,38,44,9,1.6},{-4,35,40,6,1}});
		Feather(Gunmetal,{{34,0,32,10,3},{42,-4,36,14,4},{53,-1,33,13,3},{62,5,27,9,3}});

		// Raised shoulder, undercut black gasket and inlaid compass rose.
		Feather(Recess,{{-86,20,25,1,.4},{-67,4,34,3,1},{-29,-2,36,3,1},{-13,3,30,2,.7}},13.7);
		Feather(Ceramic,{
			{-84,23,26,1,.55},{-66,9,32,3,1.4},{-51,5,34,3,1.6},{-31,2,34,3,1.8},
			{-22,6,32,3,1.6},{-15,13,27,2,1}
		},16.);
		Feather(Edge,{{-78,16,18,1,.4},{-66,5,9,2,.9},{-50,1,6,2,.8},{-30,-2,3,2,.8},{-20,2,7,1,.7}},15.6);
		Stroke(Graphite,19.05,{-65,15},{-52,11},1.4,.33);
		Stroke(Graphite,19.05,{-52,11},{-34,9},.33,.33);
		Stroke(Graphite,19.05,{-34,9},{-27,16},.33,.33);
		Stroke(Gunmetal,19.05,{-47,30},{-31,30},.23,.23);
		for (int32 I=0; I<3; ++I)
		{
			const double Y=-65.+I*4.5;
			Stroke(Recess,19.05,{Y,20},{Y+5,27},2.9,2.);
			Stroke(Lens,19.10,{Y+.15,20.6},{Y+4.3,26.4},1.65,1.);
			Stroke(Glow,19.15,{Y+.3,20.8},{Y+2.7,24.1},1.,.8);
		}
		Stroke(Graphite,19.05,{-41,15},{-35,21},.42,.42);
		Stroke(Graphite,19.05,{-35,21},{-41,27},.42,.42);
		Stroke(Graphite,19.05,{-41,27},{-47,21},.42,.42);
		Stroke(Graphite,19.05,{-47,21},{-41,15},.42,.42);
		Star(19.1,-41,21,5.3);
		for (int32 I=0; I<6; ++I)
			Stroke(I==0?Ember:Silver,19.05,{-46.+2.*I,13},{-45.25+2.*I,14},.84,.84);

		// A genuine open aperture. The concentric races and cutout sectors
		// reveal the jewel through the opposite face, even in the exploded view.
		Arc(Recess,0,14.5,20.4,31.6,2.2);
		Arc(Gunmetal,0,8,29.5,32.5,1.);
		Arc(Glow,0,1,32.2,32.9,.22);
		Arc(Edge,14.5,1.8,20.7,30.7,1.3);
		Arc(Graphite,16.7,1.4,21.7,30.1,.8);
		Arc(Light,17.9,.65,22.1,23.1,.32);
		Arc(Gunmetal,18.1,.96,23.6,26.2,.58);
		Arc(Edge,18.6,.64,24.,24.5,.17);
		for (int32 I=0; I<4; ++I)
		{
			const double A=I*90.;
			Arc(Ceramic,18.,2.7,26.5,32.7,1.25,A+9.,72.);
			Arc(Edge,20.6,.5,29.9,30.6,.17,A+20.,50.);
			Arc(Gunmetal,18.4,2.9,24.9,32.,1.15,A-6.,12.);
			Arc(Light,21.3,.45,26.,31.,.24,A-1.45,2.9);
			for (int32 J=1; J<=7; ++J)
			{
				const double T=FMath::DegreesToRadians(A+11.25*J);
				const FVector2D D(FMath::Cos(T),-FMath::Sin(T));
				const FVector2D P(12.,16.);
				Stroke(J==4?Light:Silver,19.12,P+D*24.8,P+D*25.6,.4,.4);
			}
		}
	}

	void FRelic::Jewel(int32 Variant)
	{
		// Twist the crown relative to the girdle. Alternating light and dark
		// facets must survive the player's energy colour even without bloom.
		auto Crystal=[&](double Y,double Z,double A,double B,double Depth,double Tilt,int32 Sides)
		{
			const double T=FMath::DegreesToRadians(Tilt);
			const FVector Axis(0.,FMath::Cos(T),FMath::Sin(T));
			const FVector Cross(0.,-Axis.Z,Axis.Y);
			constexpr uint32 Flash[]={0xcacaca,0x777777,0xadadad,0xf5f5f5,0x646464,0x909090,0xe7e7e7,0x555555};
			for (double S : {-1.,1.})
			{
				auto Cut=[&](double K,double Radius,double X)
				{
					const double Angle=S*K*UE_TWO_PI/Sides;
					return FVector(X*Depth*S,Y,Z)+Axis*(Radius*A*FMath::Cos(Angle))+Cross*(Radius*B*FMath::Sin(Angle));
				};
				M.Use(Emission);
				for (int32 I=0; I<Sides; ++I)
				{
					const FVector P=Cut(I,1.,0.), Q=Cut(I+1,1.,0.);
					const FVector R=Cut(I+.21,.68,.63), U=Cut(I+1.21,.68,.63);
					const FVector H=Cut(I,.31,.92), K=Cut(I+1,.31,.92);
					M.Tri(P,Q,R,Flash[(I+3)%8]);
					M.Tri(Q,U,R,Flash[I%8]);
					M.Tri(R,U,K,Flash[(I+2)%8]);
					M.Tri(R,K,H,Flash[(I+7)%8]);
					M.Tri(H,K,Cut(0.,0.,1.),White);
				}
			}
		};
		if (Variant==1)
		{
			Crystal(12,16,10.,10.,11.,0,8);
			for (double S : {-1.,1.})
			{
				Crystal(12.+15.*S,16,4.25,3.6,3.6,0,4);
				Crystal(12,16.+15.*S,4.25,3.6,3.6,90,4);
				for (double D : {-1.,1.})
					Crystal(12.+10.*S,16.+10.*D,3.6,1.5,2.1,45.*S*D,4);
			}
		}
		else if (Variant==2)
		{
			Crystal(12,16,18.8,7.4,11.,68,6);
			for (double S : {-1.,1.})
				Crystal(12.+11.*S,16.-4.5*S,11.2,3.1,4.6,68,6);
		}
		else
		{
			Crystal(12,16,18.6,13.6,11.8,0,6);
			for (double S : {-1.,1.})
				Crystal(12,16.+16.3*S,5.1,2.5,3.2,0,4);
		}
	}

	void FRelic::Wings(int32 Variant)
	{
		// The three open silhouettes share only the scalloped collar. Build the
		// lower blade by rotating the upper profile around the light axis.
		Feather(Recess,{{46,2,30,10,3},{55,1,31,13,4},{64,6,26,10,3},{73,12,20,5,2}});
		Feather(Edge,{{54,10,22,6,2},{65,11,21,7,2},{78,14,18,3,1}});
		Feather(Light,{{69,14,18,3.5,.85},{78,14.8,17.2,2,.6},{93,15.7,16.3,.7,.2}});
		for (ESpine Path : {Upper,Lower})
		{
			Spine=Path;
			if (Variant==1)
			{
				// High shoulders and a separated, swept-back spur.
				Feather(Gunmetal,{{54,21,32,10,2},{72,20,35,13,3},{94,23,35,13,3},{120,26,33,8,2},{131,23,26,4,.9}});
				Feather(Glow,{{63,20,24,7,1},{76,19,23,10,1},{94,21,25,11,1},{123,24,29,6,1},{134,22,24,4,.7}});
				Feather(Ceramic,{{60,28,32,9,1},{74,23,36,15,2.6},{96,24,39,15,3},{114,30,44,14,3},{131,42,49,8,2},{142,52,53,2,.35}});
				Feather(Edge,{{73,35,37,6,.75},{93,35,41,9,1},{116,40,46,8,1.5},{137,50,51,3,.3}});
				Feather(Graphite,{{96,22,26,7,1},{113,21,29,10,2},{130,20,29,8,2},{140,19,22,5,1}});
				Feather(Edge,{{104,21,23,7,.7},{127,19,24,9,1.2},{140,18,21,5,.8}});
				Stroke(Recess,15.06,{78,29},{95,31},2.4,3.8);
				Stroke(Glow,15.11,{80,29.2},{94,30.9},.65,1.8);
			}
			else if (Variant==2)
			{
				// A pair of crescents leave a deep opening around the centre.
				Feather(Graphite,{{58,21,30,8,2},{74,19,32,12,3},{94,25,38,14,3},{112,30,43,13,3},{125,27,40,9,3},{137,20,28,5,1.5}});
				Feather(Glow,{{66,19,22,7,1},{77,18,23,9,1},{94,23,29,11,1.4},{112,28,32,10,1},{125,25,30,7,1.2},{136,19,24,5,1}});
				Feather(Ceramic,{{62,27,31,9,1},{78,21,35,15,2.5},{93,24,40,15,2.5},{111,31,45,15,2.5},{124,30,44,14,2.5},{135,25,38,11,2.5},{142,18,27,7,2}});
				Feather(Edge,{{80,34,36,5,.65},{95,35,43,9,1.5},{112,40,48,10,2},{124,39,47,9,1.5},{135,36,40,6,1},{142,29,31,3,.55}});
				Stroke(Gunmetal,15.05,{80,28},{108,38},1.5,.45);
				Stroke(Edge,15.09,{82,26},{97,31.5},1.,.4);
			}
			else
			{
				const double End=Path==Upper ? 144. : 125.;
				Feather(Graphite,{{50,19,33,11,3},{68,21,35,13,3},{91,23,34,13,3},{End-14,24,33,9,3},{End-4,29,35,5,2}});
				Feather(Light,{{66,20,23,8,1},{78,20.5,23,10,.8},{96,21,24,10,.8},{End-15,23,26,8,1.},{End-5,28,32,4,1}});
				Feather(Edge,{{59,24,27,8,1},{75,22,25,14,1},{96,23,27,14,1.5},{End-14,25,29,10,1.4},{End-2,32,34,4,.6}});
				Feather(Ceramic,{
					{57,31,34,9,1},{72,24,38,15,2.5},{95,25,38,15,2.5},
					{End-18,27,36,12,2.5},{End-5,32,36,7,1.3},{End,35,36,2,.35}
				});
				Feather(Gunmetal,{{69,32,37,8,1.5},{84,34,40,9,1.5},{End-24,35,39,7,1},{End-8,35,37,3,.6}});
				Stroke(Graphite,15.05,{76,29},{94,30},.55,.4);
				for (int32 J=0; J<4; ++J)
				{
					const double Y=81.+3.6*J;
					Stroke(J==0?Edge:Graphite,15.08,{Y,31.5},{Y+2.,34.6},1.7,1.3);
				}
			}
			Feather(Recess,{{39,20,31,12,2},{49,17,38,15,3},{60,18,38,15,3},{73,24,34,14,2},{78,28,32,10,1}});
			Feather(Ceramic,{{38,26,31,11,1.6},{46,19,37,17,3},{59,20,39,17,3},{70,26,38,16,2.5},{77,32,35,10,1}});
			Feather(Edge,{{43,19,22,8,1},{55,17.4,21,15,1},{67,22,27,14,1},{75,29,32,8,.85}});
			Stroke(Graphite,17.05,{47,24},{58,25},1.6,1.6);
			Stroke(Glow,17.11,{48,24.1},{57,24.9},.64,.64);
			Stroke(Gunmetal,17.05,{52,28},{58,34},.5,.5);
			Stroke(Edge,17.05,{49,29},{54,34},1.7,1.7);
		}
		Spine=Upper;
	}

	void FRelic::Plume(int32 Variant)
	{
		Feather(Graphite,{{-113,17,25,6,2},{-100,11,33,10,3},{-88,10,36,12,4},{-75,15,35,13,3},{-65,22,31,9,2}});
		Feather(Edge,{{-119,13,15,4,.6},{-102,12,21,9,2},{-90,8,19,11,2},{-76,10,21,13,2},{-67,13,17,10,1}});
		Feather(Lens,{{-108,16,24,8,2},{-101,14,26,13,2},{-86,11,29,13,2},{-73,14,28,14,2},{-67,18,25,11,2}});
		for (int32 I=0; I<3; ++I)
		{
			const double Y=-99.5+I*3.2;
			Stroke(I==0?Ember:Glow,13.06,{Y,17.},{Y+1.2,19.},1.6,1.6);
		}
		Feather(Gunmetal,{{-106,19,25,9,1.8},{-93,19,33,14,3},{-75,21,36,15,3},{-63,26,32,11,2}});
		if (Variant==1)
		{
			Feather(Ceramic,{{-137,58,61,3,.8},{-122,41,56,9,3},{-105,28,51,12,3},{-93,24,48,12,3},{-74,24,39,12,3},{-54,34,37,7,1}});
			Feather(Edge,{{-130,46,49,3,1},{-114,29,38,7,2},{-95,22,28,10,1.5},{-78,22,25,8,.9}});
			Feather(Glow,{{-125,38,40,3,.7},{-111,25,30,6,1},{-98,21,26,9,1},{-86,19,23,9,1}});
			Feather(Graphite,{{-141,22,24,2,.7},{-125,18,26,6,2},{-109,15,25,8,2},{-96,16,21,8,1}});
			Stroke(Graphite,12.05,{-104,34},{-88,40},2.8,.25);
			Stroke(Edge,12.05,{-103,39},{-95,42},1.45,.4);
		}
		else if (Variant==2)
		{
			Feather(Edge,{{-143,52,53,2,.3},{-125,39,47,6,1.7},{-102,29,42,10,2.4},{-87,27,39,11,3},{-66,30,36,7,1.8}});
			Feather(Ceramic,{{-134,51,53,3,.6},{-119,42,51,8,2},{-103,33,48,12,2.8},{-89,28,44,12,2.8},{-70,30,40,11,2.8},{-52,35,37,6,.6}});
			Feather(Ceramic,{{-142,19,20,2,.3},{-121,19,28,8,2},{-106,17,30,11,2.5},{-91,21,30,12,2.5},{-78,22,29,11,2}});
			Feather(Glow,{{-139,31,32,2,.3},{-120,29,32,5,1},{-111,28,33,6,1.4},{-98,26,31,7,1}});
			Stroke(Edge,12.05,{-102,42},{-90,34},.6,2.2);
		}
		else
		{
			Feather(Edge,{{-142,45,46,2,.3},{-117,27,38,9,2},{-100,20,34,11,2},{-84,21,32,11,2},{-69,26,32,9,2}});
			Feather(Ceramic,{{-141,47,49,4,.7},{-122,34,47,9,3},{-105,26,45,12,3},{-89,24,43,12,3},{-70,28,40,12,3},{-56,34,37,8,1}});
			Feather(Graphite,{{-137,31,32,3,.3},{-117,19,26,7,2},{-99,15,24,10,2},{-82,21,27,9,2}});
			Feather(Glow,{{-133,33,34,2,.3},{-117,23,27,7,1},{-101,18,23,9,1.4},{-87,20,26,10,1}});
			Stroke(Graphite,12.04,{-104,36},{-89,32},2.4,.6);
			Stroke(Glow,12.09,{-103,35.7},{-92,32.8},.9,.3);
			Stroke(Edge,12.04,{-103,39},{-91,36},1.3,.4);
		}
		Feather(Ceramic,{{-99,20,24,8,1},{-91,16,29,15,2.5},{-85,15,33,15,2.5},{-76,17,32,15,2.5},{-68,22,31,11,2}});
		Star(15.05,-87.3,22.,3.3);
	}

	void FRelic::Hilt(int32 Variant)
	{
		Spine=Handle;
		// Here a cut's U runs downwards and Low/High run aft to fore.
		Feather(Gunmetal,{{-8,-67,-35,11,3},{-1,-73,-33,14,4},{9,-71,-36,13,3},{17,-70,-43,10,3}});
		Feather(Edge,{{1,-73,-36,12,3},{6,-72,-34,14,3},{11,-71,-38,13,3},{14,-71,-41,10,2}});
		if (Variant==1)
		{
			Feather(Cushion,{{6,-69,-38,10,3},{17,-78,-45,12,4},{28,-78,-48,12,4},{44,-75,-46,12,4},{52,-74,-44,10,3}});
			Feather(Ceramic,{{12,-78,-70,9,2},{19,-85,-73,11,3},{43,-83,-70,12,3},{49,-78,-70,10,2}});
			Feather(Glow,{{16,-55,-43,8,2},{27,-52,-46,9,1.4},{42,-50,-44,9,1.4},{49,-51,-43,8,2}});
			Feather(Gunmetal,{{44,-79,-50,10,3},{49,-84,-41,14,3},{58,-82,-38,14,3},{62,-77,-45,9,2}});
			Feather(Edge,{{49,-83,-57,12,2},{52,-85,-46,15,2},{55,-84,-42,14,2}});
			for (int32 I=0; I<5; ++I)
				Stroke(Gunmetal,12.05,{18.+5.*I,-67},{24.+5.*I,-54},2.7,2.7);
		}
		else
		{
			Feather(Cushion,{
				{7,-68,-38,10,3},{15,-70,-41,11,3},{25,-75,-47,11,4},{35,-79,-51,11,4},
				{43,-83,-52,11,4},{49,-87,-51,11,3},{54,-81,-58,9,3}
			});
			Feather(Glow,{{12,-69,-64,8,1},{26,-78,-72,9,1.8},{40,-85,-78,9,2},{50,-92,-79,7,3}});
			Feather(Ceramic,{{7,-74,-69,7,1},{16,-76,-68,10,2},{25,-81,-73,10,2},{39,-88,-79,10,2},{49,-94,-82,11,3},{55,-96,-84,9,2}});
			Feather(Gunmetal,{{44,-76,-55,7,2},{49,-91,-50,12,3},{53,-96,-49,13,3},{58,-95,-53,11,3},{61,-90,-66,7,2}});
			Feather(Edge,{{49,-87,-62,8,2},{53,-97,-54,13.6,3},{56,-98,-56,12,2},{59,-94,-73,10,2}});
			Feather(Ceramic,{{54,-76,-53,9,2},{58,-84,-50,12,3},{61,-90,-58,9,2},{62,-84,-70,7,2}});
			for (int32 I=0; I<6; ++I)
			{
				const double U=16.+4.75*I;
				const double V=-61.-I*2.25;
				Stroke(Recess,11.06,{U,V},{U+4.6,V+11.},1.5,1.5);
				Stroke(Gunmetal,11.09,{U+.56,V},{U+5.16,V+11.},.43,.43);
			}
			if (Variant==2)
			{
				Feather(Edge,{{5,-39,-21,6,2},{16,-33,-17,9,3},{26,-30,-16,8,3},{36,-32,-18,7,3},
					{44,-40,-23,7,3},{50,-58,-31,9,3},{55,-65,-43,9,3},{58,-62,-52,7,2}});
				Feather(Ceramic,{{6,-31,-22,6,2},{16,-32,-17,10,3},{26,-29,-15,10,3},{36,-31,-17,9,3},{44,-36,-22,9,3},{50,-43,-30,7,3}});
				Stroke(Light,10.05,{16,-24},{25,-21},1.3,1.3);
			}
		}
		Feather(Ceramic,{{5,-68,-41,10,3},{10,-72,-36,14,4},{15,-68,-40,14,3},{19,-59,-43,10,3},{23,-54,-48,8,2}});
		Stroke(Graphite,14.06,{10,-62},{14,-51},1.,1.);
		Stroke(Edge,14.08,{10,-58},{14,-47},1.7,1.7);
	}
}

void Build(GalleryStudio::FSurface& Surface,EPart Part,int32 Variant)
{
	Model::FRelic Relic{Surface};
	switch (Part)
	{
	case Frame: Relic.Body(); break;
	case Core: Relic.Jewel(Variant); break;
	case Emitter: Relic.Wings(Variant); break;
	case Fin: Relic.Plume(Variant); break;
	case Grip: Relic.Hilt(Variant); break;
	default: break;
	}
}

FVector Center(EPart Part)
{
	switch (Part)
	{
	case Frame: return {-19.,-42.,21.};
	case Core: return {-11.,12.,16.};
	case Emitter: return {-15.,92.,28.};
	case Fin: return {-12.,-101.,38.};
	case Grip: return {-11.,-64.,-35.};
	default: return FVector::ZeroVector;
	}
}

FVector Offset(EPart Part)
{
	switch (Part)
	{
	case Core: return {-24.,9.,65.};
	case Emitter: return {0.,49.,3.};
	case Fin: return {0.,-31.,32.};
	case Grip: return {0.,-11.,-35.};
	default: return FVector::ZeroVector;
	}
}
}
