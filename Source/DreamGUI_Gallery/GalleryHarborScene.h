#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UDreamWidget;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FGallerySession;

struct FGalleryHarborState
{
	bool bNight = false;
	bool bLamp = true;
	bool bWind = true;
	bool bSailing = false;
	bool bOrbit = false;
	bool bPhoto = false;
	double Dusk = 0.;
	double Time = 0.;
	double Wind = 1.;
	double Blade = 28.;
	double Course = 0.;
	double Bearing = 16.;
	double Elevation = 7.;
	double Range = 1660.;
	double TargetRange = 1660.;
};

// Only values in FGalleryHarborState survive leaving the exhibit. The world
// components and DreamGUI roots belong to exactly one mounted view.
struct FGalleryHarborScene
{
	FGalleryHarborScene(FGallerySession& InSession, FGalleryHarborState& InState);
	bool Build();
	void Release();
	void Step(double Delta);
	void Collect(TArray<UDreamWidget*>& Out) const;
	FVector Target(int32 Index) const;
	bool Occluded(int32 Index, FVector Point) const;
	bool ViewPoint(FVector Point, FVector2D& Design, double& Unit) const;

	FGallerySession& S;
	FGalleryHarborState& State;
	TWeakObjectPtr<AActor> Rig;
	TWeakObjectPtr<UProceduralMeshComponent> Rotor, Vessel, Sweep, Bulb, Flock;
	TWeakObjectPtr<UMaterialInstanceDynamic> Paint, Sky, Sea, Glow;
	FTransform OriginalPose;
	float OriginalFOV = 90.f;
	FVector Eye = FVector::ZeroVector;
	FRotator View = FRotator::ZeroRotator;
	double Focal = 1800.;
	double LensWidth = 56.;
	float PreviousDusk = -1.f;
	int32 Faces = 0;
	int32 Drag = INDEX_NONE;
	FVector2D Previous = FVector2D::ZeroVector;
	struct FMarker
	{
		TStrongObjectPtr<UDreamWidget> Root;
		TWeakObjectPtr<USceneComponent> Anchor;
		UDreamWidget* Button = nullptr;
		bool bVisible = false;
	};
	FMarker Pins[3];
};
