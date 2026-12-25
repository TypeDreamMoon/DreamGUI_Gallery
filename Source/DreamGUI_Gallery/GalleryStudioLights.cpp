#include "GalleryStudioMesh.h"

namespace GalleryStudio
{
	namespace
	{
		FVector Fascia(bool Front,double U,double V)
		{
			const FVector Edge=Deck(Front?-229.:227.,U);
			const double Inset=FMath::Sin(V*UE_PI)*(Front?2.:3.)+(1.-V)*(Front?3.:6.);
			return {Edge.X+(Front?1.:-1.)*Inset,Edge.Y*(.957+.043*V),FMath::Lerp(11.,Edge.Z,V)};
		}
	}

	void FSurface::Front()
	{
		Use(Coat);
		Skin(98,16,White,[](double U,double V){ return Fascia(true,2.*U-1.,V); });
		Use(Trim);
		Skin(64,4,Carbon,[](double U,double V)
		{
			const FVector P=Fascia(true,U*2.-1.,0.);
			return P+FVector(V*22.-7.,(U-.5)*6.,-.42+V*1.3);
		});
		Skin(64,1,Vinyl,[](double U,double V)
		{
			return Fascia(true,U*2.-1.,0.)+FVector(-7.,(U-.5)*6.,-.42-3.*V);
		});
		// An inverted trapezoid below the nose, with separate front brake ducts.
		Skin(38,8,Carbon,[](double U,double V)
		{
			return Fascia(true,(2.*U-1.)*(.708-.20*V),.041+.528*V)-FVector(.6,0,0);
		});
		for (int32 I=-11; I<=11; ++I)
		{
			const double T=I*.043;
			Rod(Fascia(true,T,.072)-FVector(1,0,0),Fascia(true,T,.521)-FVector(1,0,0),.58,Charcoal,5);
		}
		for (double Side : {-1.,1.})
		{
			Skin(23,7,Carbon,[=](double U,double V)
			{
				const double T=Side*(.771+U*.208-.14*V*(1.-U));
				return Fascia(true,T,.035+V*(.625+.158*U))-FVector(.76,0,0);
			});
			for (int32 Row=0; Row<3; ++Row)
			{
				const double V=.152+Row*.155;
				Rod(Fascia(true,.752*Side,V)-FVector(.94,0,0),
					Fascia(true,.956*Side,V+.05)-FVector(1.,0,0),.93,Charcoal);
			}
			// Each DRL follows the bonnet surface back around the front wheel.
			auto Lamp=[=](double U,double V,double Raise)
			{
				const double X=-228.4+19.*U*U+V*(12.-6.*U);
				const double T=.39+U*.571+(.044-.047*U)*V;
				return Deck(X,T*Side)+FVector(-.75,0,Raise*1.2);
			};
			Use(Glass);
			Skin(42,5,Window,[=](double U,double V)
			{
				return Fascia(true,Side*(.39+U*.57),1.0-V*(.065+.095*U))+FVector(-1.12,0,.57);
			});
			Skin(44,10,Window,[=](double U,double V){return Lamp(U,V,.79);});
			Use(Headlamp);
			Skin(42,2,White,[=](double U,double V)
			{
				return Fascia(true,Side*(.43+.485*U),.998-.054*V)+FVector(-1.45,0,.68);
			});
			Skin(42,3,White,[=](double U,double V){return Lamp(.012+.96*U,.077+.132*V,1.28);});
			Skin(34,2,White,[=](double U,double V){return Lamp(.12+.794*U,.42+.088*V,1.46);});
			for (int32 I=0; I<3; ++I)
				Skin(4,2,White,[=](double U,double V){return Lamp(.57+.099*I+.051*U,.62+.21*V,1.2);});
			Use(Trim);
			// Painted wheel arch end caps meet a carbon chin splitter.
			Box({-205,Side*83.,10.5},{43,12,5},Carbon,FRotator(0,Side*8.,0));
			Skin(21,2,Vinyl,[=](double U,double V)
			{
				return Flank(-215.+30.*U,Side,.79+.06*V)+FVector(0,Side*.4,0);
			});
		}
		Use(Metal);
		for (double Side : {-1.,1.}) Rod(Deck(-219,.058*Side)+FVector(0,0,.4),Deck(-224,0)+FVector(0,0,.5),.91,Chrome);
	}

	void FSurface::Tail()
	{
		Use(Coat);
		Skin(80,14,White,[](double U,double V){ return Fascia(false,2.*U-1.,V); });
		Use(Trim);
		Skin(64,4,Carbon,[](double U,double V)
		{
			return Fascia(false,(U*2.-1.)*(.90-.077*V),.011+V*.421)+FVector(.8,0,0);
		});
		for (int32 I=-5; I<=5; ++I)
		{
			Box({211.,I*14.,16.},{31.,1.8,13.},Vinyl,FRotator(12.,0,0));
		}
		Skin(80,6,Carbon,[](double U,double V)
		{
			return Fascia(false,U*1.95-.975,.647+V*.209)+FVector(.94,0,0);
		});
		for (double Side : {-1.,1.})
		{
			Use(TailLamp);
			for (int32 Row=0; Row<2; ++Row)
				Skin(42,2,White,[=](double U,double V)
				{
					const double T=Side*(.033+.90*U);
					return Fascia(false,T,.696+Row*.073+.024*V)+FVector(1.6,0,0);
				});
			Skin(24,2,White,[=](double U,double V)
			{
				return Flank(191.+36.*U,Side,(.201+.021*V)*U)+FVector(0,Side*.53,0);
			});
		}
	}

	void FSurface::Wing()
	{
		for (double Side : {-1.,1.})
		{
			Use(Trim);
			Box({196.,Side*57.,86.},{9,4,12},Vinyl,FRotator(-18,0,0));
		}
		// A thin raised aerofoil with a contrasting trailing edge.
		Skin(38,5,Carbon,[](double U,double V)
		{
			const double K=2*U-1;
			return FVector(190.+V*21.+6.*K*K,77.*K,91.+1.33*V*V+2.33*K*K);
		});
		Skin(38,2,Charcoal,[](double U,double V)
		{
			const double K=2*U-1;
			return FVector(211.+6.*K*K,77.*K,92.33+2.33*K*K-1.7*V);
		});
	}
}
