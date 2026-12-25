#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

// A mesh per independently moving part, never an actor per brick, railing or tree.
// Local Z is up, and the initial view looks along +X. All dimensions are in cm.
namespace GalleryHarbor
{
	inline constexpr uint32 Ivory = 0xffefc9, Chalk = 0xfffae9, Coral = 0xea4b34, Brick = 0xb63232;
	inline constexpr uint32 Ink = 0x23354c, Slate = 0x364d61, Wood = 0x85492f, Oak = 0xc88048;
	inline constexpr uint32 Brass = 0xffb345, Glass = 0x19354d, Light = 0xffb34f;
	inline const FVector Tower(37, -171, 168);
	inline const FVector Mill(151, 356, 95);
	inline const FVector Hub = Mill + FVector(-57, 0, 171);
	inline const FVector Lantern = Tower + FVector(0, 0, 255);

	struct FMesh
	{
		FProcMeshSection Data;
		FTransform Frame = FTransform::Identity;
		double AO = 1.;
		double Glow = 0.;

		void Tri(FVector A, FVector B, FVector C, uint32 Color);
		void Quad(FVector A, FVector B, FVector C, FVector D, uint32 Color);
		void Box(FVector Center, FVector Size, uint32 Color, FRotator R = FRotator::ZeroRotator);
		void Rod(FVector A, FVector B, double Radius, uint32 Color, int32 Sides = 6);
		void Taper(FVector Base, double Height, double Radius, double Top, uint32 Color,
			int32 Sides = 12, double StretchY = 1.);
		void GlowQuad(FVector A, FVector B, FVector C, FVector D, uint32 Color);
	private:
		void Face(FVector A, FVector B, FVector C, const FVector* D, uint32 Color);
	};

	inline FVector Circle(double T, double R, double Z = 0.)
	{
		return {R * FMath::Cos(T), R * FMath::Sin(T), Z};
	}

	void Coast(FMesh& M);
	void Village(FMesh& M);
	void Windmill(FMesh& M);
	void Sails(FMesh& M);
	void Beam(FMesh& M);
	void Boat(FMesh& M);
	void Birds(FMesh& M);
}
