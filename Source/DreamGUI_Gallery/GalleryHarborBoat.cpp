#include "GalleryHarborMesh.h"

namespace GalleryHarbor
{
	void Boat(FMesh& M)
	{
		// The hull narrows both towards the keel and the bow. The waterline
		// cuts the lowest strake while the boat rolls about its own centre.
		struct FStation { double X, Beam, Sheer; };
		constexpr FStation Stations[] = {
			{-77,22,4}, {-48,31,1}, {-12,35,0}, {33,30,3}, {69,17,8}, {94,.6,15}
		};
		for (double Side : {-1.,1.})
		{
			auto Hull = [Side](FStation Cut, double Z, double Width)
			{
				return FVector(Cut.X,Side*Cut.Beam*Width,Z+Cut.Sheer);
			};
			for (int32 I=1; I<UE_ARRAY_COUNT(Stations); ++I)
			{
				const auto P=Stations[I-1], Q=Stations[I];
				auto Plank = [&](double Z, double W, double Top, double Spread, uint32 Color)
				{
					M.Quad(Hull(P,Z,W),Hull(Q,Z,W),Hull(Q,Top,Spread),Hull(P,Top,Spread),Color);
				};
				Plank(-27.,.51,4.,.8,Ink);
				Plank(4.,.8,20.,1.,Coral);
				Plank(20.,1.,26.,1.,Chalk);
				Plank(26.,1.,28.,1.03,Wood);
				Plank(28.,1.03,28.,0.,Oak);
				M.Rod(Hull(P,28.,.97),Hull(P,42.,.97),1.3,Ivory);
				M.Rod(Hull(P,42.,.97),Hull(Q,42.,.97),1.1,Ivory);
			}
			M.Rod({4,0,153},{-65,Side*25,31},.85,Wood,4);
			if (Side > 0) M.Rod({4,0,156},{90,0,43},.96,Ink,4);
			for (int32 I=0; I<3; ++I)
				M.Rod({-37.+I*26,Side*30,14},{-37.+I*26,Side*35,14},4.,Ink,9);
		}
		M.Box({-76,0,11},{3,42,40},Brick);
		M.Box({-34,0,33},{53,38,13},Ivory);
		M.Box({-34,0,41},{58,41,4},0x177589);
		M.Rod({4,0,28},{4,0,174},2.5,Wood);
		M.Rod({4,0,57},{-71,1,57},2.,Wood);
		for (int32 I=0; I<7; ++I)
		{
			auto Cloth = [](double U, double T)
			{
				const double Width = 67*(1.-T);
				return FVector(1.-Width*U,-Width*.23*FMath::Sin(U*UE_PI),60.+98.*T);
			};
			const double Lo=I/7., Hi=(I+1)/7.;
			const uint32 Color = I==2 ? Coral : (I==1 ? Brass : Chalk);
			if (I<6) M.Quad(Cloth(0,Lo),Cloth(1,Lo),Cloth(1,Hi),Cloth(0,Hi),Color);
			else M.Tri(Cloth(0,Lo),Cloth(1,Lo),Cloth(0,1.),Color);
		}
		M.Tri({10,0,150},{11,2,61},{76,1,58},Ivory);
		M.Tri({10,0,146},{10,-1,85},{63,0,80},0xff912b);
		M.Tri({4,0,174},{-31,5,165},{4,0,157},Coral);
		M.Glow=1.;
		M.Taper({4,0,173},4,3,2,Light,8);
		M.Glow=0.;
	}

	void Beam(FMesh& M)
	{
		// Two orthogonal, soft-edged light volumes. They rotate around the
		// actual lantern and are depth-tested against the roofs and cliffs.
		for (double Side : {-1.,1.})
		{
			for (int32 I=0; I<4; ++I)
			{
				const FQuat R(FVector::ForwardVector,I*UE_HALF_PI);
				const FVector Start(26*Side,0,0), End(1320*Side,0,-88);
				M.GlowQuad(Start,End,End+R.RotateVector({0,0,113}),Start+R.RotateVector({0,0,9}),0xffdd84);
			}
		}
	}

	void Birds(FMesh& M)
	{
		for (int32 I=0; I<5; ++I)
		{
			const FVector Base(I*34.-64.,FMath::Sin(I*2.2)*84.,FMath::Cos(I*.9)*14.);
			TGuardValue<FTransform> Local(M.Frame,FTransform(FRotator(-7,I*7.,I*9.-21.),Base));
			M.Rod({-6,0,0},{6,0,0},2.2,Ivory,5);
			for (double S : {-1.,1.})
			{
				M.Quad({5,0,1},{4,S*10,5},{-3,S*10,5},{-4,0,0},Chalk);
				M.Tri({4,S*10,5},{-4,S*23,3},{-3,S*10,5},Ink);
			}
		}
	}
}
