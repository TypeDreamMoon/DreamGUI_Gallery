#include "GalleryHarborMesh.h"

namespace GalleryHarbor
{
	void FMesh::Face(FVector A, FVector B, FVector C, const FVector* D, uint32 Color)
	{
		const FVector Normal = FVector::CrossProduct(B-A, C-A).GetSafeNormal();
		if (Normal.IsNearlyZero()) return;
		const FVector N = Frame.TransformVectorNoScale(Normal);
		const FVector T = Frame.TransformVectorNoScale((B-A).GetSafeNormal());
		const uint32 First = Data.ProcVertexBuffer.Num();
		auto Put = [&](FVector P)
		{
			auto& V = Data.ProcVertexBuffer.AddDefaulted_GetRef();
			V.Position = Frame.TransformPosition(P);
			V.Normal = N;
			V.Tangent = FProcMeshTangent(T, false);
			V.Color = FColor(uint8(Color>>16), uint8(Color>>8), uint8(Color), 255);
			V.UV0 = FVector2D(AO, Glow);
			Data.SectionLocalBox += V.Position;
		};
		Put(A);
		Put(B);
		Put(C);
		// Caller specifies outward normals by right-hand rule. UE front faces are clockwise.
		Data.ProcIndexBuffer.Append({ First, First+2, First+1 });
		if (D)
		{
			Put(*D);
			Data.ProcIndexBuffer.Append({ First, First+3, First+2 });
		}
	}

	void FMesh::Tri(FVector A, FVector B, FVector C, uint32 Color)
	{
		Face(A, B, C, nullptr, Color);
	}

	void FMesh::Quad(FVector A, FVector B, FVector C, FVector D, uint32 Color)
	{
		Face(A, B, C, &D, Color);
	}

	void FMesh::GlowQuad(FVector A, FVector B, FVector C, FVector D, uint32 Color)
	{
		const int32 I = Data.ProcVertexBuffer.Num();
		Quad(A,B,C,D,Color);
		if (Data.ProcVertexBuffer.Num() != I+4) return;
		Data.ProcVertexBuffer[I].UV0 = {0.,0.};
		Data.ProcVertexBuffer[I+1].UV0 = {1.,0.};
		Data.ProcVertexBuffer[I+2].UV0 = {1.,1.};
		Data.ProcVertexBuffer[I+3].UV0 = {0.,1.};
	}

	void FMesh::Box(FVector Center, FVector Size, uint32 Color, FRotator R)
	{
		const FQuat Q = R.Quaternion();
		const FVector X = Q.GetAxisX() * (Size.X*.5);
		const FVector Y = Q.GetAxisY() * (Size.Y*.5);
		const FVector Z = Q.GetAxisZ() * (Size.Z*.5);
		auto Plane = [&](FVector C, FVector U, FVector V)
		{
			Quad(C-U-V,C+U-V,C+U+V,C-U+V,Color);
		};
		Plane(Center+X,Y,Z); Plane(Center-X,Z,Y);
		Plane(Center+Y,Z,X); Plane(Center-Y,X,Z);
		Plane(Center+Z,X,Y); Plane(Center-Z,Y,X);
	}

	void FMesh::Taper(FVector Base, double Height, double Radius, double Top, uint32 Color, int32 Sides, double StretchY)
	{
		auto Point = [&](int32 Index, double R, double Z)
		{
			FVector P = Circle((Index+.5)*UE_TWO_PI/Sides,R,Z);
			P.Y *= StretchY;
			return P+Base;
		};
		const FVector Crown = Base + FVector(0,0,Height);
		for (int32 I = 0; I < Sides; ++I)
		{
			const FVector A=Point(I,Radius,0), B=Point(I+1,Radius,0);
			const FVector C=Point(I+1,Top,Height), D=Point(I,Top,Height);
			if (Top > .001)
			{
				Quad(A,B,C,D,Color);
				Tri(Crown,D,C,Color);
			}
			else Tri(A,B,Crown,Color);
			Tri(Base,B,A,Color);
		}
	}

	void FMesh::Rod(FVector A, FVector B, double Radius, uint32 Color, int32 Sides)
	{
		const FVector Span = B-A;
		if (Span.IsNearlyZero()) return;
		TGuardValue<FTransform> Local(Frame, FTransform(FQuat::FindBetweenNormals(FVector::UpVector,
			Span.GetSafeNormal()), A) * Frame);
		Taper(FVector::ZeroVector,Span.Size(),Radius,Radius,Color,Sides);
	}
}
