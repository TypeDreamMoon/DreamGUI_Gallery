#include "GalleryStudioMesh.h"

namespace GalleryStudio
{
	void FSurface::Room()
	{
		// Curved cyclorama, acoustic fins and real aluminium kick plates.
		auto Wall=[](double A,double Radius,double H)
		{
			return FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius*1.24,H);
		};
		auto Strip=[&](double A,double B,double Radius,double Z0,double Z1,uint32 Color,double Strength)
		{
			Glow=Strength;
			Skin(96,1,Color,[=](double U,double V)
			{
				return Wall(FMath::Lerp(A,B,U),Radius,FMath::Lerp(Z0,Z1,V));
			});
			Glow=0.;
		};
		Strip(-1.68,1.68,645.,-180.,510.,0x263243,0.);
		Strip(-1.68,1.68,637.,-20.,24.,0x18202c,0.);
		Strip(-1.68,1.68,636.,23.,24.7,0x96c8f9,.82);
		Strip(-1.68,1.68,636.,29.,30.,0x5a768f,.21);
		Strip(-1.68,1.68,637.,232.,235.,0x415168,.08);
		Strip(-1.68,1.68,636.,238.,242.,0xb5c9dd,.91);
		Strip(-1.68,1.68,636.,246.,249.,0x66778f,.13);
		for (int32 I=0; I<86; ++I)
		{
			const double A=I*.032-1.36;
			if (FMath::Abs(A)<.50) continue;
			Box(Wall(A,634.,135.),{19.,9.4,269.},0x35455b,FRotator(0,FMath::RadiansToDegrees(A),0));
		}
		for (double Sign : {-1.,1.})
		{
			for (int32 I=0; I<4; ++I)
			{
				const double Y=Sign*(345.+47.*I), X=518.-I*35.;
				const FVector A(X,Y,0.), B(X-59.,Y+Sign*75.,296.);
				Rod(A,B,13.,0x131b2a,6);
				Glow=I==0?3.8:(I==3?1.1:.16);
				Rod(A-FVector(13,0,0),B-FVector(13,0,0),2.3,0xaddefb,6);
				Glow=0.;
			}
			for (int32 I=0; I<9; ++I)
			{
				const FVector Base(385.-I*95.,Sign*621,0);
				Box(Base+FVector(0,0,130),{91.,13.,260.},0x131d28);
				Glow=I%3==0?1.6:.16;
				Box(Base+FVector(0,-Sign*7,130),{5.,6.,256.},0xa7ccff);
				Glow=0.;
			}
		}
		// Light banks and the overhead softbox are visible at low viewing angles.
		Box({0,0,421},{2110,1760,12},0x121924);
		for (double Y : {-148.,148.})
		{
			Box({0,Y,380},{724,62,14},0x414651);
			Glow=1.9;
			Box({0,Y,371},{633,52,4},0xe1edff);
			Glow=0.;
		}
		for (double H : {325.,337.})
		{
			Glow=H>330.?1.28:.14;
			Skin(120,1,0xc0dcf8,[=](double U,double V)
			{
				return GalleryHarbor::Circle(U*UE_TWO_PI,392.+15.*V,H);
			});
		}
		Glow=0.;
		Box({0,0,-335},{2950,2800,10},0x0b1119);
	}
}
