#include "GalleryHarborMesh.h"

namespace GalleryHarbor
{
	namespace
	{
		// Matched, uneven rings form the grass lip, dark soil, jointed basalt and shore.
		void Islet(FMesh& M, FRandomStream& R, FVector Center, double XRadius, double YRadius, int32 Count)
		{
			struct FSlice { FVector Top, Lip, Soil, Cliff, Foot; };
			TArray<FSlice> Slices;
			for (int32 I=0; I<Count; ++I)
			{
				const double A = I*UE_TWO_PI/Count;
				const FVector P(XRadius*FMath::Cos(A),YRadius*FMath::Sin(A),0);
				const double W = R.FRandRange(.92f,1.06f);
				auto At = [&](double Scale, double Down)
				{
					return Center + P * (W*Scale) - FVector(0,0,Down);
				};
				Slices.Add({At(.73,0),At(.81,R.FRandRange(6,13)),At(.8,R.FRandRange(16,23)),
					At(R.FRandRange(.79f,.94f),Center.Z*R.FRandRange(.33f,.64f)),At(1.,Center.Z+18)});
			}
			const uint32 Cliffs[] = {0x617882,0x596980,0x737d8e,0x627488,0x878991,0x627889};
			for (int32 I=0; I<Count; ++I)
			{
				const auto& A = Slices[I];
				const auto& B = Slices[(I+1)%Count];
				M.Tri(Center,A.Top,B.Top,0x8fbc50);
				M.Quad(A.Lip,B.Lip,B.Top,A.Top,I%3 ? 0x85b043 : 0xb0c64c);
				M.Quad(A.Soil,B.Soil,B.Lip,A.Lip,0x655441);
				const uint32 Stone = Cliffs[I%UE_ARRAY_COUNT(Cliffs)];
				M.Tri(A.Cliff,B.Cliff,B.Soil,Stone);
				M.Tri(A.Cliff,B.Soil,A.Soil,Cliffs[R.RandRange(0,5)]);
				M.Tri(A.Foot,B.Foot,A.Cliff,0x394f68);
				M.Tri(B.Foot,B.Cliff,A.Cliff,Stone);
				const FVector Crag = FMath::Lerp(A.Foot,B.Foot,.5);
				const double Size=R.FRandRange(18,46);
				M.Taper(Crag,Center.Z*R.FRandRange(.25f,.8f),Size,Size*.54,Stone,5);
				if (I%3==0)
				{
					FVector Reef=Crag+(Crag-Center).GetSafeNormal2D()*R.FRandRange(50,133);
					M.Taper(Reef,Size*.91,Size,Size*.48,0x465a70,6,1.31);
					Reef.Y += Size*1.37;
					M.Taper(Reef,Size*.78,Size*.6,Size*.23,0x65818c,5);
				}
			}
		}

		void Fir(FMesh& M, FVector Base, double H, int32 Tint)
		{
			const uint32 Leaves[][3] = {{0x144e4c,0x12645b,0x20806b},{0x1a5756,0x258166,0x49a16b},
				{0x195762,0x217574,0x47a77f},{0x226552,0x4a964f,0x83b64b}};
			const auto& Palette = Leaves[Tint];
			M.Taper(Base+FVector(-H*.055,-H*.08,.13),.28,H*.19,H*.19,0x487540,7,1.35);
			M.Taper(Base,H*.54,H*.036,H*.023,Wood,6);
			for (int32 I=0; I<3; ++I)
				M.Taper(Base+FVector(0,0,H*(.2+I*.19)),H*(.48-I*.03),H*(.245-I*.043),0,Palette[I],7);
		}

		void Landing(FMesh& M)
		{
			// A continuous flight from the grass lip to the pilings.
			const double Y = 41.;
			for (int32 I=0; I<22; ++I)
			{
				const double X = -91.-10.*I, Z = 166.-6.38*I;
				M.Box({X,Y,Z-6.},{11.,47.,12.},I%3? Oak : 0xe3aa60);
				if (I%3==0)
					for (double Side : {-1.,1.})
						M.Box({X,Y+Side*24,Z-8},{3.7,3.7,63},Wood);
			}
			for (double Sign : {-1.,1.})
			{
				const double Edge=Y+23*Sign;
				M.Rod({-91,Edge,189},{-301,Edge,55},2.5,Oak);
				M.Rod({-91,Edge,153},{-301,Edge,19},3.8,Wood);
			}
			for (int32 I=0; I<14; ++I)
				M.Box({-310.-I*10.2,Y,24.},{9.7,66.,5.},I%4==0?0xe3a768:Oak);
			for (double Edge : {Y-31., Y+31.})
			{
				M.Box({-376,Edge,17},{147,6,10},Wood);
				for (int32 I=0; I<4; ++I)
				{
					const FVector Base(-307.-I*46.,Edge,-9.);
					M.Taper(Base,52,5.,5.,Wood,8);
					M.Taper(Base+FVector(0,0,47),6,5.6,5.6,Ivory,8);
				}
			}
			M.Box({-395,Y-9,39},{24,23,24},Wood);
			M.Box({-395,Y-9,51},{25,24,3},Oak);
			M.Taper({-416,Y+16,27},25,10,10,0xcf6541,8);
			for (double Z : {31.,45.}) M.Taper({-416,Y+16,Z},3,10.5,10.5,Ink,8);
			M.Rod({-353,Y-28,26},{-353,Y-28,98},2.3,Slate);
			M.Glow = 1.4;
			M.Box({-353,Y-28,100},{10,10,15},Light);
			M.Glow = 0;
			M.Taper({-353,Y-28,108},8,10,2,Ink,6);
		}
	}

	void Coast(FMesh& M)
	{
		FRandomStream R(9307);
		Islet(M,R,{30,-120,166},283,331,27);
		Islet(M,R,Mill-FVector(0,0,2),153,164,18);
		Landing(M);
		// Leave a clear sightline to the tower door, keeper's cottage and dock.
		for (const FVector& P : TArray<FVector>{{35,-320,126},{88,-291,97},{-24,-312,87},{-54,-269,132},
			{-76,-232,67},{138,-234,106},{166,-185,105},{161,-98,151},{147,-40,112},
			{188,-33,86},{115,28,92},{73,47,62},{46,78,98},{-25,71,52},{-105,-156,60}})
			Fir(M,{P.X,P.Y,166.},P.Z,R.RandRange(0,3));
		for (const FVector& P : TArray<FVector>{{168,444,92},{200,416,70},{125,438,66},{208,294,91},{140,275,58}})
			Fir(M,{P.X,P.Y,93.},P.Z,R.RandRange(0,3));
		for (int32 I=0; I<143; ++I)
		{
			const double A=R.FRand()*UE_TWO_PI;
			const double Dist=R.FRandRange(.35f,1.f);
			const FVector Base(30.+182.*Dist*FMath::Cos(A),-120.+215.*Dist*FMath::Sin(A),166.1);
			if (Base.X < -80 && Base.Y > 12) continue;
			const double Size=R.FRandRange(1.5f,5.7f);
			M.Taper(Base,1.7*Size,Size,Size*.26,I%3==0?0xd1db53:0x61a842,5);
			if (I%5==0) M.Taper(Base+FVector(0,0,Size*1.56),2.,Size*.74,Size*.52,I%2?Ivory:Brass,5);
		}
		// Hand-placed stepping stones and a break in the fencing at the stairs.
		for (int32 I=0; I<9; ++I)
			M.Taper({-70.+I*3.,41.-I*24.,166.2},1.3,13.,13.,0xe9cd8d,6,.79);
		for (int32 I=0; I<10; ++I)
		{
			const FVector P(-149.-FMath::Sin(I*.37)*13.,6.-I*22.,166.);
			M.Box(P+FVector(0,0,11),{3.5,3.5,23},Ivory);
			if (I==0) continue;
			const FVector Q(-149.-FMath::Sin((I-1)*.37)*13.,P.Y+22.,166.);
			for (double H : {9.,18.}) M.Rod(P+FVector(0,0,H),Q+FVector(0,0,H),1.34,Ivory,4);
		}
		// The receding rock chains are meshes, so the skyline changes with the camera.
		for (int32 Ring=0; Ring<2; ++Ring)
		{
			for (int32 I=0; I<63; ++I)
			{
				const double A=(I+R.FRand())*UE_TWO_PI/63.;
				if (FMath::Abs(A-.30)<.17 || R.FRand()<.31f) continue;
				const FVector Foot=Circle(A,3800.+Ring*3860.+R.FRandRange(-710,720),-185.);
				const double H=R.FRandRange(225,570)*(1.+Ring*.78);
				const double Size=R.FRandRange(250,700)*(1.+Ring*.79);
				M.Taper(Foot,H,Size,Size*.105,0x486c85,6,1.22);
				M.Taper(Foot+FVector(114,Size*.66,0),H*.68,Size*.61,Size*.16,0x425c75,5);
			}
		}
	}
}
