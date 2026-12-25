#include "GalleryHarborMesh.h"

namespace GalleryHarbor
{
	namespace
	{
		void Railing(FMesh& M, FVector Origin, double R, double H, int32 Count)
		{
			for (int32 I=0; I<Count; ++I)
			{
				const double A=I*UE_TWO_PI/Count, B=(I+1)*UE_TWO_PI/Count;
				M.Rod(Origin+Circle(A,R),Origin+Circle(A,R,H),1.2,Ink,5);
				for (double Z : {H*.44,H})
					M.Rod(Origin+Circle(A,R,Z),Origin+Circle(B,R,Z),1.15,Ink,5);
			}
		}

		void Window(FMesh& M, FVector P, double Width, double H)
		{
			M.Box(P,{5,Width+5,H+5},Slate);
			M.Glow = .89;
			M.Box(P-FVector(2.4,0,0),{2,Width,H},Light);
			M.Glow = 0.;
			M.Box(P-FVector(4,0,0),{1.5,1.9,H},Wood);
			M.Box(P-FVector(4,0,-H*.12),{1.5,Width,2},Wood);
			M.Box(P-FVector(2,0,H*.5+2.),{9,Width+7,3},Ivory);
		}

		void Cottage(FMesh& M)
		{
			TGuardValue<FTransform> Local(M.Frame,FTransform(FRotator(0,14,0),{-7,-40,166.}));
			M.Taper({-6,-5,.23},.48,81,81,0x647835,8,1.17);
			M.Box({0,0,6},{94,128,12},Slate);
			M.Box({0,0,39},{88,124,56},0xffcd7c);
			for (double J : {-1.,1.})
			{
				const double Y=J*62;
				M.Tri({-44,Y,66},{0,Y,110},{44,Y,66},Ivory);
				// Overlapping strips give the tiled roof a real thickness in silhouette.
				for (int32 Row=0; Row<8; ++Row)
				{
					const double DX=3.5+Row*6.9;
					M.Box({J*DX,0,112.-DX},{12.7,141,6.1},Row%3?Coral:0xd64032,
						FRotator(-J*45.,0,0));
				}
				M.Box({J*50,0,58},{8,143,6},Brick);
				for (double X : {-42.,42.}) M.Box({X,Y,38},{6,6,55},Ivory);
			}
			M.Rod({0,-72,114},{0,72,114},5,Brick,8);
			M.Box({13,-29,104},{16,18,59},Brick);
			M.Box({13,-29,131},{20,22,7},Ivory);
			M.Box({13,-29,135},{14,16,3},Ink);
			for (double Y : {-37.,37.})
			{
				Window(M,{-45,Y,36},18,24);
				for (double Side : {-1.,1.}) M.Box({-46,Y+Side*16,37},{4,7,28},0x237373);
			}
			M.Box({-46,0,31},{6,22,46},0x146675);
			M.Box({-50,0,37},{3,13,14},Glass);
			M.Box({-52,0,10},{17,26,7},0xc5ada0);
			M.Box({-60,0,4},{21,30,6},Slate);
			M.Box({-51,0,56},{18,33,5},Coral,FRotator(14,0,0));
			for (double Y : {-63.,63.})
				M.Rod({0,Y-1,78},{0,Y+1,78},8,Glass,10);
		}
	}

	void Village(FMesh& M)
	{
		Cottage(M);
		TGuardValue<FTransform> Local(M.Frame,FTransform(Tower));
		auto Ring = [&](double Z, double H, double R, double R2, uint32 C)
		{
			M.Taper({0,0,Z},H,R,R2,C,18);
		};
		Ring(-2,8,74,71,Slate);
		Ring(6,10,65,63,0xe0d0b9);
		Ring(16,8,62,59,Brick);
		for (int32 I=0; I<4; ++I)
		{
			const double Z=24.+I*47, R=58.-I*5.;
			Ring(Z,47.,R,R-5,I%2? Coral : Chalk);
			Ring(Z,2.6,R+1.,R+.3,I%2? Brick : Ivory);
			for (int32 J=0; J<3; ++J)
			{
				const FRotator Rot(0,120.*J + (I%2 ? 20. : 0.),0);
				TGuardValue<FTransform> Turn(M.Frame,FTransform(Rot)*M.Frame);
				if (!I && !J) continue;
				Window(M,{-R+3.2,0,Z+23},10.,17.);
			}
		}
		M.Box({-57,0,44},{8,29,42},Ink);
		M.Box({-61,0,42},{3,21,39},0x199198);
		M.Rod({-63,0,49},{-65,0,49},6.3,Glass,12);
		for (int32 I=0; I<4; ++I)
			M.Box({-63.-I*7.,0,19.-I*5.7},{14,37,7},0xc3c7bd);
		Ring(210,10,40,55,Ink);
		Ring(220,6,57,57,Slate);
		Ring(226,4,57,55,Coral);
		Railing(M,{0,0,230},52,20,16);
		Ring(230,8,33,32,Ink);
		M.Glow=2.3;
		Ring(238,34,28,28,0xffcd63);
		M.Glow=0.;
		for (int32 I=0; I<10; ++I)
			M.Rod(Circle(I*UE_TWO_PI/10.,29,237),Circle(I*UE_TWO_PI/10.,29,273),1.9,Ink);
		Ring(270,4,31,34,Ink);
		Ring(274,4,44,44,Brick);
		Ring(278,31,43,6,Coral);
		Ring(309,7,6,4,Brass);
		Ring(314,27,1.8,1.8,Ink);
		M.Tri({0,0,341},{-1,34,334},{0,0,326},Coral);
	}

	void Windmill(FMesh& M)
	{
		TGuardValue<FTransform> Local(M.Frame,FTransform(Mill));
		M.Taper({0,0,-3},15,63,60,Slate);
		M.Taper({0,0,12},113,55,34,Ivory,12);
		M.Taper({0,0,92},6,42,42,0x37949c,12);
		M.Taper({0,0,124},7,47,47,Ink,12);
		M.Taper({0,0,131},45,43,33,0xf0d596,12);
		M.Taper({0,0,176},33,46,5,0x237283,12);
		M.Taper({0,0,205},10,6,2,Brass,8);
		M.Box({-53,0,29},{7,24,38},Wood);
		for (int32 I=0; I<4; ++I)
		{
			TGuardValue<FTransform> Turn(M.Frame,FTransform(FRotator(0,90*I,0))*M.Frame);
			Window(M,{-43,0,75},12,15);
		}
		M.Rod({-25,0,171},{-64,0,171},6.4,Ink,10);
		Railing(M,{0,0,130},44,15,12);
	}

	void Sails(FMesh& M)
	{
		for (int32 I=0; I<4; ++I)
		{
			TGuardValue<FTransform> Blade(M.Frame,FTransform(FRotator(0,0,I*90.)));
			M.Box({0,0,62},{5,6,132},Wood);
			M.Box({0,16,82},{2.5,27,86},Ivory);
			M.Box({0,16,120},{3,27,11},Coral);
			for (int32 R=0; R<6; ++R) M.Box({-1.5,15,40.+R*17},{2,31,2.2},Oak);
			M.Box({0,30,82},{3,3,89},Wood);
		}
		M.Rod({-10,0,0},{8,0,0},15,Brick,12);
		M.Rod({-15,0,0},{-10,0,0},11,Brass,10);
	}
}
