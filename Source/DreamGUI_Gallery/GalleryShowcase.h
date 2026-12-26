#pragma once

#include "GalleryDrawing.h"
#include "GalleryTypes.h"
#include "GalleryHarborScene.h"
#include "GalleryStudioScene.h"
#include "GalleryWorkshop.h"
#include "DreamUIRender/DreamUIRenderStats.h"
#include "UObject/StrongObjectPtr.h"

struct FGallerySession;
struct FGalleryInspection;
class UDreamWorldBatch;
class UDreamPointerEventData;
class UDreamProgressBar;

struct FGalleryFlight
{
	float Power = .66f;
	float Altitude = .46f;
	bool bStars = true;
	int32 Hull = 0;
	double Boost = 0;
	int32 Launches = 0;
};

struct FGalleryMotionLab
{
	int32 Curve = 2;
	int32 Rate = 1;
	double Progress = .34;
	bool bPlaying = true;
	bool bReturning = false;
};

struct FGallerySignals
{
	int32 Focus = 2;
	bool bTilt = true;
	bool bLive = true;
	int32 Pings = 0;
	double Pulse = 0.;
	double Time = 0.;
	float Charge[5] = { .53f, .78f, .36f, .87f, .61f };
};

struct FGalleryPrint
{
	FString Headline = TEXT("ORBIT");
	float Size = 138.f;
	int32 Palette = 0;
	int32 Align = 1;
	bool bBold = true;
};

struct FGalleryCargo
{
	// Item IDs, never physical slots. Empty slots can receive a drag or a tap.
	TArray<int32> Items = { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1, -1, -1 };
	int32 Selected = INDEX_NONE;
	int32 Last = 2;
	int32 Moves = 0;
	int32 Drag = INDEX_NONE;
	int32 Drop = INDEX_NONE;
	int32 DragPointer = INDEX_NONE;
};

struct FGalleryShowcase : FGalleryDrawing, TSharedFromThis<FGalleryShowcase>
{
	explicit FGalleryShowcase(FGallerySession& InSession) : S(InSession) {}
	FGallerySession& S;
	EGalleryPage Page = EGalleryPage::Home;
	TOptional<EGalleryPage> Next;
	TStrongObjectPtr<UDreamWidget> Display;
	TStrongObjectPtr<UDreamWidget> WorldDisplay;
	// Text entry, input callbacks and native control creation must never run on
	// a tree that the next page has already replaced.
	uint32 Epoch = 0;
	// A pair of controllers or touches may release on different controls in the same tick.
	TArray<TFunction<void()>,TInlineAllocator<2>> DeferredActions;
	TArray<TFunction<void()>> AfterRegister;
	TArray<TFunction<void(double)>> Animate;
	bool bRebuild = false;
	bool bHelp = false;
	bool bInspect = false;
	UDreamText* InfoLeft = nullptr;
	UDreamText* InfoRight = nullptr;
	int32 InspectedNodes = 0;
	int32 InspectFrames = 0;
	double InspectStart = 0.;
	DreamUIRenderStats::FSnapshot InspectStats;
	TWeakObjectPtr<UDreamWidget> LastTarget;
	void BeginInspection();
	void UpdateInspection(bool bFirst);
	int32 LastVisited = 1;
	int32 HoverCard = -1;
	int32 KeyCard = -1;
	double Age = 0.;
	FGalleryFlight Flight;
	FGalleryMotionLab Motion;
	FGallerySignals Signals;
	FGalleryPrint Print;
	FGalleryCargo Cargo;
	FGalleryHarborState Bay;
	TSharedPtr<FGalleryHarborScene> Harbor;
	void HarborBay();
	void HarborInput(double Delta);
	void Spotlights();
	void HarborTestTick();
	bool bHarborTest = false;
	FGalleryStudioState Car;
	TSharedPtr<FGalleryStudioScene> Studio;
	bool bStudioTest = false;
	bool bLabTest = false;
	bool bLabMovie = false;
	bool bWorkshopTest = false;
	bool bWorkshopMovie = false;
	bool IsTour() const {return bTest || bHarborTest || bStudioTest || bLabTest || bWorkshopTest;}
	FGalleryWorkshopState Loadout;
	TSharedPtr<FGalleryWorkshop> Workshop;
	void WorkshopTestTick();
	void WorkshopReel();
	FGalleryWorkshopState BeforeReel;
	uint64 WorkshopTestSession=0;
	TSharedPtr<FGalleryInspection> Inspection;
	void LabTestTick();
	void ResetStudio();
	void StudioInput(double Delta);
	void Showroom();
	void StudioTestTick();
	void StudioReel();
	void SaveStudioPhoto();
	void UpdateStudioPhoto();
	TSharedPtr<class FSceneViewExtensionBase, ESPMode::ThreadSafe> SceneSmoothing;
	UDreamSlider* Faders[2] = {};
	UDreamToggle* Switch = nullptr;
	UDreamTextInput* Field = nullptr;
	UDreamProgressBar* Gauge = nullptr;
	UDreamWorldBatch* Batch = nullptr;
	UDreamWidget* Beacons[5] = {};
	UDreamWidget* Ghost = nullptr;
	UDreamRectBlock* Slots[12] = {};

	bool Start(const TCHAR* Args);
	bool Tick(float Seconds);
	void Shutdown();
	void Go(EGalleryPage Destination);
	void Mount(EGalleryPage Destination);
	void Release(bool bKeepStudio = false);
	void ResetPage();
	void Header();
	void Footer();
	void Help();
	void NavKeys();
	void Home();
	void Cover(int32 Index, UDreamWidget* Art);
	void FlightDeck();
	void MotionLab();
	void SignalMap();
	void TypeLab();
	void UpdatePrint(UDreamText* Headline, UDreamText* Status, UDreamText* Export);
	int32 PrintWait = -1;
	double PrintMessageUntil = 0.;
	FString PrintFile;
	bool bPrintSaved = false;
	void CargoBay();
	void SetSignalPose();
	void CargoPick(int32 Slot);
	void CargoDrag(int32 Slot, UDreamPointerEventData* Event, bool bEnd);
	static FVector2D SlotPosition(int32 Index);
	static double Ease(int32 Curve, double T);
	static FColor Accent(EGalleryPage Destination);
	FString Title(EGalleryPage Destination) const;
	FString Subtitle(EGalleryPage Destination) const;
	UDreamWidget* Ship(double X, double Y, double K, FColor Hull, UDreamWidget* Parent);
	void Emblem(double X, double Y, double K, int32 Id, UDreamWidget* Parent);
	UUIEventTrigger* Hit(UDreamRectBlock* Face, TFunction<void()> Action, bool bTint = true);
	UDreamText* Button(double X, double Y, double W, double H, const FString& Caption,
		TFunction<void()> Action, FColor Fill = GalleryInk::Chip, FColor Foreground = GalleryInk::Paper, float Size = 23.f);
	void Choice(double X, double Y, double W, double H, const FString& Caption, bool bActive, TFunction<void()> Action);
	void Slider(int32 Id, double X, double Y, double W, float Low, float High, float Value, FColor Color);
	void Toggle(double X, double Y, bool bOn, FColor Color);
	void Meter(double X, double Y, double W, FColor Color);
	void TextField(double X, double Y, double W);
	FVector2D PointerPosition(const UDreamPointerEventData* Event) const;

	// In-process tour of the same DreamGUI pointer path used by a player.
	bool bTest = false;
	bool bReel = false;
	int32 ReelFrames = 0;
	int32 HoldFrames = 0;
	int32 Frame = 0;
	FString Shots;
	int32 Assertions = 0;
	void TestTick();
};
