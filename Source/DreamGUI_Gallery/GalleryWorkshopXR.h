#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UDreamWidget;
class UDreamXRPointerComponent;
class UProceduralMeshComponent;
struct FGalleryWorkshop;

/** The same exhibit mounted on a fixed plane. The projection for leaders
 * follows the head, while the workbench remains in place in the room. */
struct FGalleryWorkshopXR
{
	explicit FGalleryWorkshopXR(FGalleryWorkshop& InBench) : Bench(InBench) {}
	FGalleryWorkshop& Bench;
	static constexpr double Depth=175.;
	TStrongObjectPtr<UDreamWidget> Console;
	TWeakObjectPtr<USceneComponent> Mount;
	struct FController
	{
		TWeakObjectPtr<UDreamXRPointerComponent> Ray;
		TWeakObjectPtr<USceneComponent> Override;
		TWeakObjectPtr<UProceduralMeshComponent> Tip;
		FVector InitialDirection=FVector::ForwardVector;
		bool bPressed=false;
		bool bMesh=false;
	};
	FController Hands[2];
	int32 Ticks=0;
	bool bPreview=false;
	bool bRecenter=false;
	FString Shots;

	bool Build();
	void Release();
	void Place();
	void Update(double Delta);
	void PoseModel(double Distance,double Float);
	bool Project(FVector Point,FVector2D& At) const;
	bool Submit(int32 Hand,bool bDown);
	void Preview();
};
