#pragma once

#include "GalleryHarborMesh.h"

// Reuse the gallery's procedural section builder. Studio UV.y is a surface
// selector for a single draw, so changing the finish never re-tessellates the car.
namespace GalleryStudio
{
	inline constexpr uint32 White=0xffffff, Carbon=0x141820, Vinyl=0x262b30, Charcoal=0x363a42;
	inline constexpr uint32 Window=0x0a2230, Chrome=0xd9e1e7, Red=0xe12c20, Neon=0x85eaf7;
	inline constexpr double Axle=143., HubZ=35., HingeX=-94.;
	enum EFinish : uint8 { Trim, Coat, Glass, Metal, Tyre, Headlamp, TailLamp, Rim, Emission };

	struct FSurface : GalleryHarbor::FMesh
	{
		void Use(EFinish Id, double Shade=1.) { Glow=Id; AO=Shade; }

		// Regular patches share vertices inside the patch, with smooth normals.
		// Explicit boundaries preserve panel gaps and the wheel-arch crease.
		template<class F>
		void Skin(int32 U,int32 V,uint32 Tone,F&& Evaluate)
		{
			auto& Vertices=Data.ProcVertexBuffer;
			auto& Indices=Data.ProcIndexBuffer;
			const int32 Start=Vertices.Num(), Row=U+1;
			Vertices.AddDefaulted((U+1)*(V+1));
			for (int32 Y=0; Y<=V; ++Y)
			{
				for (int32 X=0; X<=U; ++X)
				{
					const int32 I=Start+Y*Row+X;
					auto& Vertex=Vertices[I];
					Vertex.Position=Frame.TransformPosition(Evaluate(double(X)/U,double(Y)/V));
					Vertex.Color=FColor(uint8(Tone>>16),uint8(Tone>>8),uint8(Tone),255);
					Vertex.UV0={AO,Glow};
					Data.SectionLocalBox+=Vertex.Position;
					if (X==U || Y==V) continue;
					const uint32 A=uint32(I), B=A+Row;
					Indices.Append({A,B,A+1,A+1,B,B+1});
				}
			}
			for (int32 Y=0; Y<=V; ++Y)
				for (int32 X=0; X<=U; ++X)
				{
					const int32 I=Start+Y*Row+X;
					const FVector T=Vertices[I+(X<U)].Position-Vertices[I-(X>0)].Position;
					const FVector B=Vertices[I+(Y<V?Row:0)].Position-Vertices[I-(Y>0?Row:0)].Position;
					auto& Vertex=Vertices[I];
					Vertex.Normal=FVector::CrossProduct(T,B).GetSafeNormal(UE_DOUBLE_SMALL_NUMBER,FVector::UpVector);
					Vertex.Tangent=FProcMeshTangent(T.GetSafeNormal(UE_DOUBLE_SMALL_NUMBER,FVector::ForwardVector),false);
				}
		}

		void Oval(FVector Center, FVector Extent, uint32 Color, int32 Steps=16);
		void Wheel(double Side);
		void Doors(double Side);
		void Shell();
		void Hood();
		void UnderHood();
		void Wing();
		void Front();
		void Tail();
		void Cabin();
		void Room();
	};

	FVector Deck(double X, double SideT);
	FVector Flank(double X, double Side, double V);
	FVector Roof(double X, double SideT);
	FVector SideGlass(double X, double Side, double V);
	FVector Pivot(double Side);
}
