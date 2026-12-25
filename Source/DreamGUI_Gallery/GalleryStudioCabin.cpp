#include "GalleryStudioMesh.h"

namespace GalleryStudio
{
	void FSurface::Doors(double Side)
	{
		constexpr double Start=HingeX+.62, End=77.32;
		Use(Coat);
		Skin(52,15,White,[=](double U,double V)
		{
			return Flank(FMath::Lerp(Start,End,U),Side,V*.944);
		});
		Skin(52,12,White,[=](double U,double V)
		{
			return Deck(FMath::Lerp(Start,End,U),Side*FMath::Lerp(.73,1.,V));
		});
		Use(Trim);
		// Wrap the sides and inside of each door, including the lower seal.
		for (double X : {Start,End})
			Skin(12,2,Charcoal,[=](double U,double V)
			{
				return FMath::Lerp(Flank(X,Side,U*.944),FVector(X,Side*70.,FMath::Lerp(72.,17.,U)),V);
			});
		Skin(42,4,Carbon,[=](double U,double V)
		{
			const double X=FMath::Lerp(Start,End,U);
			return FMath::Lerp(Flank(X,Side,.944),FVector(X,Side*70.,17.),V);
		});
		Box({-8,Side*72.,43},{170,6,52},Vinyl);
		Box({-9,Side*66.,50},{122,6,7},Charcoal);
		Box({-45,Side*64.,53},{27,3,3},Chrome);
		Skin(42,3,Charcoal,[=](double U,double V)
		{
			const double X=FMath::Lerp(Start,End,U);
			return FMath::Lerp(Deck(X,Side*.73),FVector(X,Side*70.,66.),V);
		});
		Use(Glass);
		Skin(48,10,Window,[=](double U,double V)
		{
			return SideGlass(FMath::Lerp(Start,End,U),Side,V);
		});
		Use(Trim);
		for (double Edge : {0.,.966})
			Skin(41,2,Carbon,[=](double U,double V)
			{
				return SideGlass(FMath::Lerp(Start,End,U),Side,Edge+.034*V)+FVector(0,Side*.38,0);
			});
		Skin(2,10,Vinyl,[=](double U,double V)
		{
			return SideGlass(70.+U*7.,Side,V)+FVector(0,Side*.38,0);
		});
		// A deep triangular intake grows from the rocker behind each door.
		Skin(22,8,Carbon,[=](double U,double V)
		{
			const double X=11.+65.4*U;
			return Flank(X,Side,.79-U*(.433*V+.10)-.09*FMath::Sin(U*UE_PI))+FVector(0,Side*.74,.1);
		});
		Use(Coat);
		Skin(22,2,White,[=](double U,double V)
		{
			return Flank(11.+65.4*U,Side,.79-.533*U-.09*FMath::Sin(U*UE_PI)-.039*V)+FVector(0,Side*1.1,.18);
		});
		Use(Trim);
		const FVector Handle=Flank(45.,Side,.116);
		Oval(Handle+FVector(0,Side*.34,0),{10.,1.,1.7},Carbon);
		// Camera pod, arm and turn repeater all move with the door.
		Rod({-62.,Side*73.,76.},{-68.,Side*103.,89.},2.25,Vinyl,8);
		Oval({-68.,Side*104.,90.},{10.,10.2,5.},Carbon,24);
		Use(Coat);
		Oval({-69.,Side*104.,91.5},{10.35,10.6,4.2},White,24);
		Use(Metal);
		Oval({-60.,Side*104.,90.},{1.4,8.,3.6},0x758493);
		Use(Headlamp);
		Rod({-77.,Side*100.,90.},{-75.,Side*111.,90.},.49,White,5);
	}

	void FSurface::Cabin()
	{
		auto Cap=[&](double First,double Last,EFinish Layer,uint32 Tone)
		{
			Use(Layer);
			Skin(48,36,Tone,[=](double U,double V)
			{
				return Roof(FMath::Lerp(First,Last,U),V*2.-1.);
			});
		};
		Cap(-94,-11,Glass,Window);
		Cap(-11,51,Coat,White);
		Cap(51,157,Glass,Window);
		for (double Side : {-1.,1.})
		{
			Use(Coat);
			Skin(37,12,White,[=](double U,double V)
			{
				return SideGlass(FMath::Lerp(79.,157.,U),Side,V);
			});
			Skin(58,5,White,[=](double U,double V)
			{
				const double X=-93.+249.*U;
				const double Band=.061+.19*FMath::SmoothStep(49.,151.,X);
				return Roof(X,Side*(1.-V*Band))+FVector(0,Side*.44,.51);
			});
			Use(Trim);
			for (double X : {-94.,78.})
			{
				Skin(2,20,Carbon,[=](double U,double V)
				{
					return Flank(X+(U-.5)*2.,Side,V)-FVector(0,Side*.13,0);
				});
				Rod({X,Side*71,21},Deck(X,.735*Side),2.9,Charcoal);
			}
			Skin(27,4,Vinyl,[=](double U,double V)
			{
				return SideGlass(80.+V*9.,Side,U)+FVector(0,Side*.5,.15);
			});
			// Each bucket has a separate headrest, padding, harness and two bolsters.
			const double Y=Side*35.;
			Oval({6.,Y,37.},{30.,22.,7.},Vinyl,24);
			Box({27.,Y,65.},{10.,38.,55.},Carbon,FRotator(-15,0,0));
			Oval({33.,Y,92.},{7.5,14.,12.},Charcoal);
			for (double Offset : {-1.,1.})
			{
				Rod({17.,Y+Offset*17.,42.},{29.,Y+Offset*17.,85.},5.3,Charcoal,10);
				Box({20.,Y+Offset*8.,65.},{4.,5.,45.},Red,FRotator(-15,0,0));
			}
		}
		Use(Trim);
		Box({48.,0,52.},{25.,139.,44.},Carbon);
		Box({-72.,0,60.},{37.,138.,18.},Vinyl);
		Box({-21.,0,43.},{93.,15.,17.},Charcoal);
		Rod({-67.,36.,60.},{-41.,36.,65.},3.,Carbon);
		for (int32 I=0; I<22; ++I)
		{
			auto Steering=[](double A) { return FVector(-39.,36.+15.*FMath::Cos(A),65.+14.*FMath::Sin(A)); };
			Rod(Steering(I*UE_TWO_PI/22.),Steering((I+1)*UE_TWO_PI/22.),1.7,Carbon);
		}
		Box({-39.,36.,64.},{4.,28.,4.},Vinyl);
		Use(Emission);
		Box({-51.,0,68.},{1.,33.,9.},0x5688ba);
	}
}
