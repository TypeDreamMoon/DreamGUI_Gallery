#include "GalleryStudioMesh.h"

namespace GalleryStudio
{
	// One local wheel is reused at both axles. The tyre, friction disc,
	// caliper, bolts and rim retain separate finishes when a paint chip is tapped.
	void FSurface::Wheel(double Side)
	{
		auto At=[=](double A,double R,double Offset)
		{
			return FVector(R*FMath::Cos(A),Side*Offset,R*FMath::Sin(A));
		};
		auto Band=[&](double R,double Y,double R2,double Y2,uint32 Color)
		{
			Skin(68,1,Color,[=](double U,double V){return At(U*UE_TWO_PI,FMath::Lerp(R,R2,V),FMath::Lerp(Y,Y2,V));});
		};
		Use(Tyre);
		Band(24.,-12.,32.,-12.,Vinyl);
		Band(32.,-12.,35.,-9.,Carbon);
		for (int32 I=0; I<4; ++I)
		{
			const double Y=-9.+4.5*I;
			Band(35.,Y,35.,Y+3.84,0x25272a);
			Band(34.84,Y+3.84,34.84,Y+4.5,0x08090a);
		}
		Band(35.,9.,34.6,10.5,0x1c2024);
		Band(34.6,10.5,32.5,12.4,0x282c32);
		Band(32.5,12.4,27.5,12.9,Vinyl);
		Band(27.5,12.9,24.7,12.2,0x202225);
		Band(31.72,12.58,31.5,12.63,Charcoal);
		Band(28.4,12.95,28.,12.95,0x11151c);
		for (int32 I=0; I<49; ++I)
		{
			const double A=I*UE_TWO_PI/49.;
			Quad(At(A,35.07,6.),At(A+.016,35.07,6.),At(A+.084,34.77,10.4),At(A+.066,34.77,10.4),Carbon);
		}

		Use(Trim,.55);
		Band(24.7,-10.,24.7,12.,Carbon);
		Rod({0,-Side*12,0},{0,-Side*6,0},24.85,Carbon,44);
		Use(Metal,.58);
		Rod({0,Side*4.,0},{0,Side*5.5,0},20.7,0x797e84,52);
		Band(19.8,5.58,20.2,5.58,0xafb2b4);
		Band(12.6,5.59,13.4,5.59,0x454948);
		Use(Trim);
		Rod({0,Side*3.,0},{0,Side*6.7,0},9.3,Charcoal,28);
		for (int32 I=0; I<30; ++I)
		{
			const double A=I*UE_TWO_PI/30.;
			const double R=18.-(I%2)*2.1;
			const FVector C=At(A,R,5.69);
			Quad(C+FVector(.56,0,0),C+FVector(0,0,.56),C-FVector(.56,0,0),C-FVector(0,0,.56),Carbon);
		}
		Oval({-17.,Side*6.,2.},{4.9,3.5,9.4},Red,14);
		Use(Rim);
		Band(25.6,13.,23.4,13.,Chrome);
		Band(23.4,13.,22.6,11.3,0x777e85);
		Band(25.6,13.,25.8,12.,0xb7bbbf);
		for (int32 I=0; I<5; ++I)
		{
			const double A=I*UE_TWO_PI/5.+.23;
			for (double Split : {-1.,1.})
			{
				auto RimPoint=[&](double U,double V)
				{
					const double Phi=A+.155*U+Split*(.132+.148*U)+(V-.5)*(.17-.099*U);
					return At(Phi,3.9+U*20.6,11.3+2.5*FMath::Sin(U*2.46));
				};
				Skin(10,3,Chrome,RimPoint);
				Skin(10,1,0x626a76,[&](double U,double V)
				{
					return RimPoint(U,0)-FVector(0,Side*3.6*V,0);
				});
				Skin(10,1,0x858a91,[&](double U,double V)
				{
					return RimPoint(U,1)-FVector(.29,Side*3.6*V,0.);
				});
			}
		}
		Rod({0,Side*7.,0},{0,Side*12.2,0},6.64,0x929aa4,24);
		Use(Trim);
		Rod({0,Side*12.2,0},{0,Side*13.,0},4.0,Carbon,20);
		Use(Metal);
		for (int32 I=0; I<5; ++I)
		{
			const double A=I*UE_TWO_PI/5.;
			Rod(At(A,5.1,12.2),At(A,5.1,12.88),.71,0x3f4a5b,6);
		}
		for (double S : {-1.,1.}) Rod({S*2.2,Side*13.25,1.5},{0,Side*13.25,-2.},.39,Chrome,5);
	}
}
