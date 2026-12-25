#pragma once

#include "GalleryDrawing.h"
#include "GalleryStudioScene.h"

struct FGalleryShowcase;
class UDreamRingMenu;
class UDreamPointerEventData;
class UDreamXRPointerComponent;
class UDreamWorldBatch;

// The gallery keeps the vehicle and its values when switching presentations.
// Only this view owns the inspection overlays, active gesture and popup.
struct FGalleryInspection : FGalleryDrawing
{
	using FPanel = FGalleryStudioScene::FPanel;
	using FContact = FGalleryStudioScene::FContact;
	FGalleryInspection(FGalleryShowcase& InApp,FGalleryStudioScene& InScene);
	FGalleryShowcase& App;
	FGalleryStudioScene& Scene;
	FGalleryStudioState& Car;
	TArray<FPanel*> Planes;
	bool Build();
	void Release();
	void Collect(TArray<UDreamWidget*>& Out) const;
	UDreamWidget* Plane(FPanel& Mount,const TCHAR* Name,double W,double H);
	void Update(double Delta);
	void BuildControls();
	void UpdateControls();
	void ToggleExplosion();
	void InspectPart(int32 Part);
	void ViewPanel(FPanel& Panel,double Depth,double X,double Y);
	void Message(const FString& Text,double Duration=1.6);
	double NoticeEnd=0.;
	FString Notice;
	int32 Selected=INDEX_NONE;
	FPanel ActionBoard, ToolBoard;
	UDreamWidget* Actions[3]={};
	UDreamRectBlock* Edges[3]={};
	UDreamText* ActionNames[3]={};
	UDreamText* ActionState[3]={};
	UDreamText* Caption=nullptr;
	UDreamText* CameraAngle=nullptr;
	UDreamText* Annotation=nullptr;
	UDreamRectBlock* PaintSample=nullptr;
	UDreamText* PaintValue=nullptr;
	UDreamText* PhotoLabel=nullptr;
	UDreamText* SpinLabel=nullptr;
	FPanel Radial;
	UDreamRingMenu* Wheel=nullptr;
	UDreamWidget* Hub=nullptr;
	UDreamText* WheelName=nullptr;
	UDreamRectBlock* HubColor=nullptr;
	FContact Contact;
	TWeakObjectPtr<UDreamPointerEventData> Captured;
	FVector2D DownPixel=FVector2D::ZeroVector;
	int32 PhasePick=INDEX_NONE;
	double Phase=0.;
	bool bOpen=false;
	bool bDrag=false;
	bool bSelecting=false;
	bool BuildWheel();
	void OpenAt(const FContact& Hit);
	void Dismiss(int32 Paint=INDEX_NONE);
	void UpdateWheel(double Delta);
	void SelectColor(int32 Color);
	void SurfaceTap(FVector Origin,FVector Direction);
	void BeginPointer(FVector2D Pixel);
	void MovePointer(FVector2D Pixel);
	void EndPointer(bool bCommit);
	void BuildGuides();
	void UpdateGuides();
	FPanel Dial, Hinge, Rims[4], Tags[4], Detail;
	UDreamText* HingeDegrees=nullptr;
	UDreamWidget* TagTarget[4]={};
	UDreamText* TagName[4]={};
	UDreamText* PartTitle=nullptr;
	UDreamText* PartInfo=nullptr;
	FPanel Leaders;
	UDreamWorldBatch* Lines=nullptr;
	void SetupXR();
	void UpdateXR();
	bool TriggerXR(int32 Hand,bool bDown);
	TWeakObjectPtr<UDreamXRPointerComponent> Pointers[2];
	TWeakObjectPtr<USceneComponent> AimOverride;
	bool Pressed[2]={};
	bool PressSurface[2]={};
	FVector AimStart[2]={};
	TWeakObjectPtr<UProceduralMeshComponent> PointerDots[2];
};
