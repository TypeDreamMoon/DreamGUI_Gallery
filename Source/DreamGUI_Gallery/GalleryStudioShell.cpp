#include "GalleryStudioMesh.h"

namespace GalleryStudio
{
	namespace
	{
		// The silhouette is defined only once, in centimetres. The bonnet, doors,
		// glass and rear quarters all meet on curves evaluated from these stations.
		struct FSection { double X, Width, Spine, Hip, Canopy; };
		constexpr FSection Profile[]={
			{-229,82,40,45,0}, {-223,87,49,54,0}, {-207,92,55,66,0},
			{-181,97,60,73,0}, {-143,99,64,80,0}, {-113,97,69,77,0},
			{-94,94,73,73,0}, {-78,92,74,72,10}, {-42,90,74,70,34},
			{-9,89,74,70,49}, {25,90,75,71,52}, {51,92,76,73,49},
			{82,95,77,75,38}, {106,98,79,78,26}, {143,102,82,82,5},
			{157,102,83,82,0}, {181,101,84,81,0}, {213,96,82,76,0}, {227,90,77,69,0}
		};
		double Sample(double X,double FSection::* Field)
		{
			int32 I=1;
			constexpr int32 Last=UE_ARRAY_COUNT(Profile)-1;
			while (I<Last && Profile[I].X<X) ++I;
			const auto &A=Profile[I-1], &B=Profile[I], &Prev=Profile[FMath::Max(0,I-2)], &Next=Profile[FMath::Min(Last,I+1)];
			const double Span=B.X-A.X, T=FMath::Clamp((X-A.X)/Span,0.,1.);
			const double M0=(B.*Field-Prev.*Field)/(B.X-Prev.X);
			const double M1=(Next.*Field-A.*Field)/(Next.X-A.X);
			return FMath::Lerp(A.*Field,B.*Field,T*T*(3.-2.*T))+Span*T*(1.-T)*((1.-T)*M0-T*M1);
		}
		double Bow(double X, double T)
		{
			return (13.5*FMath::SmoothStep(175.,229.,-X)-10.*FMath::SmoothStep(179.,227.,X))*T*T*T*T;
		}
		double Arch(double X)
		{
			const double D=FMath::Abs(FMath::Abs(X)-Axle);
			if (D<39.4) return HubZ+FMath::Sqrt(39.4*39.4-D*D);
			return 12.+23.*(1.-FMath::SmoothStep(39.4,40.8,D));
		}
	}

	FVector Deck(double X,double SideT)
	{
		const double W=Sample(X,&FSection::Width), H=Sample(X,&FSection::Spine), Peak=Sample(X,&FSection::Hip);
		const double U=FMath::Abs(SideT), Wedge=FMath::SmoothStep(.47,.895,U);
		const double Ridge=FMath::SmoothStep(.61,.78,U)*(1.-FMath::SmoothStep(.78,.96,U));
		const double Z=FMath::Lerp(H-2.7*U*U,Peak+5.,Wedge)-5.*FMath::Pow(U,29.)+1.05*Ridge;
		return {X+Bow(X,U),W*SideT,Z};
	}

	FVector Flank(double X,double Side,double V)
	{
		const FVector Shoulder=Deck(X,Side);
		const double Low=Arch(X), Z=FMath::Lerp(Shoulder.Z,Low,V);
		const double Lower=1.-FMath::SmoothStep(12.,68.,Z);
		const double Scoop=FMath::SmoothStep(-102.,45.,X)*(1.-FMath::SmoothStep(50.,101.,X));
		const double Inset=Lower*(5.+4.*Scoop)+FMath::Sin(V*UE_PI)*Scoop*4.-1.15*FMath::Sin(V*UE_PI*2.);
		return {Shoulder.X,Shoulder.Y-Side*Inset,Z};
	}

	FVector Roof(double X,double SideT)
	{
		const double Height=Sample(X,&FSection::Canopy);
		const FVector Base=Deck(X,SideT*.73);
		const double Sq=SideT*SideT;
		return Base + FVector(0,-SideT*Height*.308, Height*(1.-.13*Sq-.088*Sq*Sq));
	}

	FVector SideGlass(double X,double Side,double V)
	{
		const FVector A=Deck(X,Side*.73), B=Roof(X,Side);
		const double Camber=FMath::Min(1.,(B.Z-A.Z)*.15);
		return FMath::Lerp(A,B,V)+FVector(0,Side*1.7*FMath::Sin(V*UE_PI)*Camber,0);
	}

	FVector Pivot(double Side)
	{
		return {HingeX,Side*87.,63.};
	}

	void FSurface::Oval(FVector Center,FVector Extent,uint32 Color,int32 Steps)
	{
		Skin(Steps,Steps/2,Color,[=](double U,double V)
		{
			const double A=U*UE_TWO_PI, B=(V-.5)*3.139;
			return Center+Extent*FVector(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Cos(B),FMath::Sin(B));
		});
	}

	void FSurface::Shell()
	{
		for (double Side : {-1.,1.})
		{
			auto Panel=[&](double Begin,double End,int32 N,bool bWhole)
			{
				Use(Coat);
				Skin(N,bWhole?32:14,White,[=](double U,double V)
				{
					return Deck(FMath::Lerp(Begin,End,U),Side*FMath::Lerp(bWhole?0.:.73,1.,V));
				});
				Skin(N,13,White,[=](double U,double V){ return Flank(FMath::Lerp(Begin,End,U),Side,V); });
			};
			// Match the bonnet edge at |t|=.73 along the deck.
			Panel(-229,-209,19,true);
			Panel(-209,-94,78,false);
			Panel(78,157,64,false);
			Panel(157,227,64,true);
			Use(Trim);
			for (double X0 : {-Axle,Axle})
			{
				// Recessed inner housings, not painted circles on top of the wings.
				Skin(72,3,Carbon,[=](double U,double V)
				{
					const double X=X0+40.8*(2.*U-1.);
					const FVector P=Flank(X,Side,1.);
					return P-FVector(0,Side*34.*V,1.4*V);
				});
				Skin(72,1,Carbon,[=](double U,double V)
				{
					const double X=X0+40.75*(2.*U-1.);
					return Flank(X,Side,1.-.027*V)+FVector(0,Side*.42,.1);
				});
				Rod({X0,Side*68,HubZ},{X0,Side*72,HubZ},36.5,Carbon,48);
			}
			Use(Trim);
			Box({-1,Side*83,11.6},{201.,13.,7.6},Carbon);
			Use(Coat,.74);
			Box({1.,Side*90.,13.},{202.,2.8,2.6},White,FRotator(.86,0,0));
		}
		Use(Trim,.50);
		Box({0,0,15},{442.,132.,12.},Carbon);
		Box({0,0,23},{185.,153.,15.},Charcoal);
		for (double X : {-Axle,Axle}) Box({X,0,30},{95.,129.,39.},Carbon);
		Front();
		Tail();
		Cabin();
		UnderHood();
	}

	void FSurface::Hood()
	{
		for (double Side : {-1.,1.})
		{
			Use(Coat);
			Skin(78,24,White,[=](double U,double V)
			{
				return Deck(-209.+115.*U,.73*V*Side);
			});
			Use(Trim,.66);
			Skin(56,16,Vinyl,[=](double U,double V)
			{
				return Deck(-209.+115.*U,.73*V*Side)-FVector(0,0,2.1);
			});
			for (double X : {-209.,-94.})
				Skin(24,1,Carbon,[=](double U,double V)
				{
					return Deck(X,.73*U*Side)-FVector(0,0,2.1*V);
				});
			Skin(60,1,Charcoal,[=](double U,double V)
			{
				return Deck(-209.+115.*U,.73*Side)-FVector(0,0,2.1*V);
			});
			// Two narrow recessed cooling channels following the bonnet crease.
			Use(Trim);
			Skin(43,3,Carbon,[=](double U,double V)
			{
				const double X=-207.+U*108.;
				const double T=.466+.118*U+.008*V;
				return Deck(X,T*Side)+FVector(0,0,.21);
			});
			Skin(24,5,Vinyl,[=](double U,double V)
			{
				const double X=-155.+U*39.+V*6.;
				const double T=.49+U*.046+V*.145*(1.-U*.57);
				return Deck(X,T*Side)+FVector(0,0,.37);
			});
			for (int32 I=0; I<4; ++I)
			{
				const double X=-148.+I*8.;
				Rod(Deck(X,Side*.545)+FVector(0,0,.7),Deck(X+2.,Side*.627)+FVector(0,0,.86),.54,Charcoal,5);
			}
		}
	}

	void FSurface::UnderHood()
	{
		// Filled service bay when the bonnet lifts. Keep the tray clear of the outer body at rest.
		Use(Trim);
		Box({-151.,0.,39.},{114.,118.,21.},Carbon);
		Box({-148.,0.,51.},{81.,83.,6.},Vinyl);
		for (double Side : {-1.,1.})
		{
			Box({-145.,Side*49.,52.},{82.,8.,9.},Charcoal);
			Box({-146.,Side*35.,54.5},{69.,6.,2.},0xf16c28);
			Rod({-169.,Side*24.,55.},{-109.,Side*24.,56.},2.,0x606a77);
		}
		for (int32 I=0; I<10; ++I)
			Box({-173.+I*6.,0.,55.8},{2.5,36,2.8},0x46505b);
	}
}
