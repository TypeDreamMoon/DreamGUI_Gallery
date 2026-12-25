#include "GalleryStudioScene.h"
#include "GalleryStudioMesh.h"

bool FGalleryStudioScene::FContact::IsPaint() const
{
	return Part!=INDEX_NONE && Hit.Tag==int32(GalleryStudio::Coat);
}

bool FGalleryStudioScene::BuildPickers()
{
	for (auto& Part : Parts)
	{
		if (Part.Picker.Num()) continue;
		auto* Geometry=Part.Mesh[0].IsValid()?Part.Mesh[0]->GetProcMeshSection(0):nullptr;
		if (!Geometry) return false;
		TArray<FVector> Positions;
		TArray<int32> Tags;
		Positions.Reserve(Geometry->ProcVertexBuffer.Num());
		Tags.Reserve(Geometry->ProcIndexBuffer.Num()/3);
		for (const auto& V : Geometry->ProcVertexBuffer) Positions.Add(V.Position);
		for (int32 I=0; I<Geometry->ProcIndexBuffer.Num(); I+=3)
			Tags.Add(FMath::RoundToInt(Geometry->ProcVertexBuffer[Geometry->ProcIndexBuffer[I]].UV0.Y));
		if (!Part.Picker.Build(Positions,Geometry->ProcIndexBuffer,Tags)) return false;
	}
	return true;
}

FTransform FGalleryStudioScene::PartPose(int32 Part) const
{
	return Part>=0 && Part<PartCount && Parts[Part].Mesh[0].IsValid()
		? Parts[Part].Mesh[0]->GetComponentTransform() : FTransform::Identity;
}

bool FGalleryStudioScene::Trace(FVector Origin,FVector Direction,FContact& Out,double MaxDistance) const
{
	// Retain the nearest opaque surface even if it has no command. Clicking
	// glass, a tyre or a mirror never paints a door hidden behind it.
	int32 Part=INDEX_NONE;
	FDreamSurfaceHit Nearest;
	for (int32 I=0; I<PartCount; ++I)
	{
		if (!Parts[I].Mesh[0].IsValid()) continue;
		FDreamSurfaceHit Candidate;
		if (Parts[I].Picker.Trace(Origin,Direction,PartPose(I),MaxDistance,Candidate))
		{
			MaxDistance=Candidate.Distance;
			Nearest=Candidate;
			Part=I;
		}
	}
	if (Part==INDEX_NONE) return false;
	Out={Part,Nearest};
	return true;
}

void FGalleryStudioScene::PoseParts()
{
	using namespace GalleryStudio;
	const double Lift=FMath::SmoothStep(0.,1.,State.Open);
	const double Spread=FMath::SmoothStep(0.,1.,State.Separation);
	auto MovePart=[this](int32 Index,FVector Offset,FQuat Rotation=FQuat::Identity)
	{
		for (auto& Part : Parts[Index].Mesh)
			Part->SetRelativeLocationAndRotation(Offset,Rotation);
	};
	for (int32 I=0; I<2; ++I)
	{
		const double Sign=I==0?-1.:1.;
		const FQuat Q=FRotator(44.*Lift*(1.-Spread),Sign*(24.*Lift*(1.-Spread)+11.*Spread),-Sign*9.*Lift).Quaternion();
		const FVector H=Pivot(Sign);
		MovePart(DoorL+I,H-Q.RotateVector(H)+FVector(0,Sign*141.,52.)*Spread,Q);
		MovePart(FrontL+I,FVector(-53.,Sign*96.,9.)*Spread);
		MovePart(RearL+I,FVector(53.,Sign*96.,9.)*Spread);
	}
	const FQuat Hinge=FRotator(-18.*Spread,0.,0.).Quaternion();
	const FVector RearEdge(-94.,0.,73.);
	MovePart(Bonnet,RearEdge-Hinge.RotateVector(RearEdge)+FVector(-44.,0.,110.)*Spread,Hinge);
	MovePart(Wing,FVector(47.,0.,100.)*Spread);
}
