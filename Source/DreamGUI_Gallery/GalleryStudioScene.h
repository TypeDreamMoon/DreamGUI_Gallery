#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UDreamWidget;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FGallerySession;

namespace GalleryStudio
{
	struct FPaint
	{
		FColor Color;
		const TCHAR* English;
		const TCHAR* Chinese;
	};
	inline const FPaint Finishes[]={
		{{255,87,22},TEXT("Solar orange"),TEXT("日耀橙")},
		{{200,12,34},TEXT("Carmine"),TEXT("深绯红")},
		{{56,113,255},TEXT("Ion blue"),TEXT("离子蓝")},
		{{28,177,156},TEXT("Jade"),TEXT("翡翠青")},
		{{233,238,246},TEXT("Pearl"),TEXT("珍珠白")},
		{{98,104,117},TEXT("Graphite"),TEXT("石墨灰")},
		{{172,110,235},TEXT("Iris"),TEXT("鸢尾紫")},
		{{247,196,32},TEXT("Sunburst"),TEXT("向阳黄")}
	};
}

struct FGalleryStudioState
{
	int32 Color = 0;
	bool bSatin = false;
	bool bBronze = false;
	bool bLights = true;
	bool bDoors = false;
	bool bSpin = false;
	bool bPhoto = false;
	double Open = 0.;
	double Angle = 41.;
	double TargetAngle = 41.;
	double Elevation = 8.2;
	double Range = 884.;
	double TargetRange = 884.;
	void Preset(double Target);
};

struct FGalleryStudioScene
{
	FGallerySession& S;
	FGalleryStudioState& State;
	explicit FGalleryStudioScene(FGallerySession& Session, FGalleryStudioState& Setup) : S(Session), State(Setup) {}
	TWeakObjectPtr<AActor> Rig;
	TWeakObjectPtr<USceneComponent> Podium;
	TWeakObjectPtr<USceneComponent> Doors[2][2];
	TWeakObjectPtr<UMaterialInstanceDynamic> BodyMaterial, FloorMaterial;
	FTransform Previous;
	float PreviousFOV = 90.f;
	int32 Triangles = 0;
	int32 Drag = INDEX_NONE;
	FVector2D Last = FVector2D::ZeroVector;
	bool bBuilt = false;
	bool Build();
	void Step(double Delta);
	void ClearUI();
	void Release();
	void Collect(TArray<UDreamWidget*>& Out) const;
	struct FPanel
	{
		TWeakObjectPtr<USceneComponent> Mount;
		TStrongObjectPtr<UDreamWidget> Root;
	};
	FPanel Wall, Paint, Controls;
	UDreamWidget* Swatches[8] = {};
	UDreamWidget* Finish[2] = {};
	UDreamWidget* Lights = nullptr;
	UDreamWidget* DoorSwitch = nullptr;
	UDreamWidget* Wheels = nullptr;
	UDreamWidget* Spin = nullptr;
	UDreamWidget* Angles[3] = {};
};
