#pragma once

#include "CoreMinimal.h"
#include "Extensions/DreamSurfacePicker.h"
#include "UObject/StrongObjectPtr.h"

class UDreamWidget;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FGallerySession;

namespace GalleryStudio
{
	inline const FColor HueStops[]={
		{249,38,54},{255,202,27},{116,240,44},{32,216,170},{29,161,255},{84,48,251},{218,40,248},{249,38,54}
	};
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
	double Hue = 0.;
	FColor PaintColor() const;
	bool bSatin = false;
	bool bBronze = false;
	bool bLights = true;
	bool bDoors = false;
	bool bSpin = false;
	bool bPhoto = false;
	double Open = 0.;
	bool bLab = false;
	bool bGuides = true;
	bool bExplode = false;
	bool bWave = false;
	FColor PreviousPaint = FColor::White;
	FVector WaveOrigin = FVector::ZeroVector;
	double WaveAge = 0.;
	double WaveEnd = 500.;
	void BeginWave(int32 Tone,FVector Center);
	void SwitchMode();
	double Separation = 0.;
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
	TWeakObjectPtr<UProceduralMeshComponent> Room;
	FVector Viewer = FVector::ZeroVector;
	FQuat Facing = FQuat::Identity;
	bool bTracked = false;
	enum EPart : uint8 { Chassis, Bonnet, DoorL, DoorR, FrontL, FrontR, RearL, RearR, Wing, PartCount };
	struct FComponent
	{
		TWeakObjectPtr<UProceduralMeshComponent> Mesh[2];
		FDreamSurfacePicker Picker;
	};
	struct FContact
	{
		int32 Part = INDEX_NONE;
		FDreamSurfaceHit Hit;
		bool IsPaint() const;
	};
	FComponent Parts[PartCount];
	bool BuildPickers();
	bool Trace(FVector Origin,FVector Direction,FContact& Out,double MaxDistance=10000.) const;
	FTransform PartPose(int32 Part) const;
	void PoseParts();
	TWeakObjectPtr<UMaterialInstanceDynamic> BodyMaterial, FloorMaterial;
	FTransform Previous;
	float PreviousFOV = 90.f;
	int32 Triangles = 0;
	int32 Drag = INDEX_NONE;
	FVector2D Last = FVector2D::ZeroVector;
	bool bBuilt = false;
	int32 SaveFrame = -1;
	double NoticeUntil = 0.;
	bool bSaved = false;
	FString PhotoFile;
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
	UDreamWidget* HueBar = nullptr;
	UDreamWidget* Finish[2] = {};
	UDreamWidget* Lights = nullptr;
	UDreamWidget* DoorSwitch = nullptr;
	UDreamWidget* Wheels = nullptr;
	UDreamWidget* Spin = nullptr;
	UDreamWidget* Angles[3] = {};
};
