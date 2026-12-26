#pragma once

#include "GalleryDrawing.h"
#include "GalleryRelicMesh.h"
#include "UObject/StrongObjectPtr.h"

class UDreamSpatialSurfaceSnapshot;
class UProceduralMeshComponent;
class UDreamSpatialInteractionComponent;
class UDreamSpatialCalloutSolver;
class UDreamWorldBatch;
class UMaterialInstanceDynamic;
class UDreamPointerEventData;
struct FGalleryShowcase;
struct FGalleryWorkshopXR;

struct FGalleryKit
{
	int32 Modules[GalleryRelic::PartCount]={};
	int32 Finish=0;

	bool operator==(const FGalleryKit& Other) const
	{
		for (int32 I=1; I<GalleryRelic::PartCount; ++I)
			if (Modules[I]!=Other.Modules[I]) return false;
		return Finish==Other.Finish;
	}
};

struct FGalleryWorkshopState
{
	FGalleryKit Working;
	FGalleryKit Saved;
	bool bSaved=false;
	bool bPreview=false;
	bool bTurn=false;
	bool bExploded=false;
	bool bNames=true;
	bool bPhoto=false;
	int32 Slot=GalleryRelic::Core;
	double Angle=-10.;
	double Tilt=7.;
	double Zoom=1.;
	double TargetZoom=1.;
	double Spread=0.;
	double Clock=0.;
	const FGalleryKit& Current() const { return bSaved && bPreview?Saved:Working; }
};

struct FGalleryWorkshop : FGalleryDrawing
{
	using EPart=GalleryRelic::EPart;
	explicit FGalleryWorkshop(FGalleryShowcase& Parent,FGalleryWorkshopState& InState);
	FGalleryShowcase& App;
	FGalleryWorkshopState& State;
	TWeakObjectPtr<AActor> Rig;
	TSharedPtr<FGalleryWorkshopXR> XR;
	TWeakObjectPtr<USceneComponent> Pivot;
	TWeakObjectPtr<UMaterialInstanceDynamic> Stars;
	TWeakObjectPtr<UDreamSpatialInteractionComponent> Zones;
	TStrongObjectPtr<UDreamSpatialCalloutSolver> Solver;
	struct FSection
	{
		TWeakObjectPtr<UProceduralMeshComponent> Part;
		TWeakObjectPtr<UMaterialInstanceDynamic> Material;
		TStrongObjectPtr<UDreamSpatialSurfaceSnapshot> Picker;
		int32 Installed=INDEX_NONE;
		double Swap=0.;
		double Shine=0.;
	};
	FSection Mesh[GalleryRelic::PartCount];
	FTransform LastView;
	float LastFov=90.f;
	FVector Eye=FVector::ZeroVector;
	FRotator Look=FRotator::ZeroRotator;
	double Focal=1750.;
	int32 ShownLabels=0;
	int32 ChangedMeshes=0;
	int32 LastHit=INDEX_NONE;
	int32 Hover=INDEX_NONE;
	int32 Drag=INDEX_NONE;
	TWeakObjectPtr<UDreamPointerEventData> Finger;
	FVector2D StartPoint=FVector2D::ZeroVector;
	FVector2D LastPoint=FVector2D::ZeroVector;
	bool bDragged=false;
	bool bOwnProfiler=false;
	bool bRepaint=true;
	double StatWait=0.;
	FString Message;
	double Until=0.;
	FString Photo;
	int32 SaveStep=-1;
	bool bPhotoDone=false;
	bool WasClean=false;
	bool WasTurning=false;
	uint64 ProfileSession=0;
	UDreamText* Pause=nullptr;
	FString HistoryPath;

	UDreamWorldBatch* Strokes=nullptr;
	UDreamWidget* Controls=nullptr;
	UDreamWidget* CalloutRoot=nullptr;
	UDreamText* LabelSwitch=nullptr;
	UDreamText* PartName=nullptr;
	UDreamText* Name=nullptr;
	UDreamText* Active=nullptr;
	UDreamText* Turn=nullptr;
	UDreamText* Explode=nullptr;
	UDreamText* ZoomLabel=nullptr;
	UDreamText* Caption=nullptr;
	UDreamText* Save=nullptr;
	UDreamText* Compare=nullptr;
	UDreamText* Hue=nullptr;
	UDreamText* ProfileButton=nullptr;
	UDreamText* ExportButton=nullptr;
	UDreamText* ProfileLabel=nullptr;
	UDreamText* PartInfo=nullptr;
	UDreamRectBlock* Options[3]={};
	UDreamRectBlock* SlotTabs[4]={};
	UDreamText* SlotLabels[4]={};
	UDreamText* OptionNames[3]={};
	UDreamText* OptionStates[3]={};
	UDreamRectBlock* Palette[6]={};
	UDreamWidget* Icons[4][3]={};
	UDreamWidget* ReturnTap=nullptr;
	UDreamWidget* Bars[3]={};
	UDreamWidget* Dots[3]={};
	UDreamText* Readings[3]={};
	UDreamWidget* StatGraph[32]={};
	UDreamWidget* Monitor=nullptr;
	UDreamWidget* Action(EPart Index) const;
	bool Build();
	bool Geometry();
	bool Install(int32 Part,int32 Variant);
	void CreateControls();
	void CreateProfilePanel();
	void Update(double Delta);
	void UpdateGeometry(double Delta);
	void UpdateCallouts(double Delta);
	void UpdateInterface();
	void UpdateProfile(double Delta);
	void HandleInput();
	void ShowProfile();
	void ToggleProfile();
	void ExportProfile();
	void CloseProfile();
	void RequestPhoto();
	void UpdatePhoto();
	void Release();
	void Collect(TArray<UDreamWidget*>& Out) const;
	void Icon(double X,double Y,int32 Design,double K,FColor Ink,UDreamWidget* Parent);
	void Notify(FString Text);
	void Select(int32 Slot);
	void SetModule(int32 Choice);
	void SetFinish(int32 Style);
	void ToggleCompare();
	void Pin();
	void ToggleExploded();
	void SetPhotoMode(bool bClean);
	int32 Pick(const FVector& Pointer) const;
	int32 PickRay(FVector Origin,FVector Ray,double& Distance) const;
	const TCHAR* ProfileTitle() const;
	bool ToDesign(FVector World,FVector2D& Point) const;
	FVector PartPoint(EPart Index) const;
	FVector2D Pixel(double X,double Y) const;
	static FName Key(int32 Index);
	static FColor Tint(int32 Swatch);
	static FColor Glow(int32 Swatch);
	static int32 Rating(const FGalleryKit& Kit,int32 Axis);
	const TCHAR* SlotTitle(int32 Index) const;
	const TCHAR* PartTitle(int32 Slot,int32 Variant) const;
};
