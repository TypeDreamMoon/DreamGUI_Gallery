#include "GalleryInspection.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"
#include "GalleryStudioMesh.h"

#include "Camera/CameraActor.h"
#include "DreamXRPointerComponent.h"
#include "Event/DreamPointerEventData.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

void FGalleryInspection::SetupXR()
{
	if (!App.S.Camera.IsValid()) return;
	for (int32 I=0; I<2; ++I)
	{
		if (App.bLabTest && I==0) continue;
		auto* Ray=NewObject<UDreamXRPointerComponent>(App.S.Camera.Get(),NAME_None,RF_Transient);
		Ray->Mode=EDreamXRPointerMode::Controller;
		Ray->Hand=I==0?EDreamXRPointerHand::Left:EDreamXRPointerHand::Right;
		App.S.Camera->AddInstanceComponent(Ray);
		Ray->RegisterComponent();
		Pointers[I]=Ray;
		if (App.bLabTest)
		{
			auto* Proxy=NewObject<USceneComponent>(Scene.Rig.Get(),NAME_None,RF_Transient);
			Proxy->SetupAttachment(Scene.Rig->GetRootComponent());
			Proxy->RegisterComponent();
			Proxy->SetWorldLocationAndRotation(Scene.Viewer,FVector::UpVector.Rotation());
			Ray->SetPoseComponent(Proxy);
			AimOverride=Proxy;
			continue;
		}
		GalleryStudio::FSurface Cursor;
		Cursor.Use(GalleryStudio::Emission);
		Cursor.Oval(FVector::ZeroVector,FVector(.78),I==0?0x70dbff:0xffc242,12);
		auto* DotMesh=NewObject<UProceduralMeshComponent>(Scene.Rig.Get(),NAME_None,RF_Transient);
		DotMesh->SetupAttachment(Scene.Rig->GetRootComponent());
		DotMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DotMesh->SetCastShadow(false);
		DotMesh->SetVisibility(false);
		DotMesh->SetMaterial(0,Scene.BodyMaterial.Get());
		DotMesh->SetProcMeshSection(0,Cursor.Data);
		DotMesh->RegisterComponent();
		PointerDots[I]=DotMesh;
	}
}

bool FGalleryInspection::TriggerXR(int32 Hand,bool bDown)
{
	if (Hand<0 || Hand>1 || !Pointers[Hand].IsValid() || !App.S.Input.IsValid()) return false;
	auto* Ray=Pointers[Hand].Get();
	if (!Ray->RefreshPointer()) return false;
	auto* Pointer=App.S.Input->FindPointerEventData(Ray->GetXRPointerID());
	FVector Start,Direction,End;
	float Length=0;
	if (!Pointer || !Ray->GenerateRay(Pointer,Start,Direction,End,Length)) return false;
	if (Pressed[Hand]==bDown) return true;
	if (!Ray->SetTriggerPressed(bDown)) return false;
	Pressed[Hand]=bDown;
	if (bDown)
	{
		AimStart[Hand]=Direction;
		PressSurface[Hand]=!Pointer->EnterWidget;
	}
	else
	{
		// The world raycaster already sends widget presses to the ring. A
		// controller release over a widget must never pick through it.
		if (PressSurface[Hand] && !Pointer->EnterWidget && !Pointer->PressWidget &&
			FVector::DotProduct(Direction,AimStart[Hand])>.995)
			SurfaceTap(Start,Direction);
		PressSurface[Hand]=false;
	}
	return true;
}

void FGalleryInspection::UpdateXR()
{
	if (App.bLabTest || !App.S.Player.IsValid() || !App.S.Input.IsValid()) return;
	auto* Player=App.S.Player.Get();
	for (int32 I=0; I<2; ++I)
	{
		auto* Ray=Pointers[I].Get();
		if (!Ray || !Ray->IsPointerTracked())
		{
			Pressed[I]=PressSurface[I]=false;
			if (PointerDots[I].IsValid()) PointerDots[I]->SetVisibility(false);
			continue;
		}
		const auto& Key=I==0?EKeys::OculusTouch_Left_Trigger_Click:EKeys::OculusTouch_Right_Trigger_Click;
		const auto& Axis=I==0?EKeys::OculusTouch_Left_Trigger_Axis:EKeys::OculusTouch_Right_Trigger_Axis;
		const bool Down=Player->IsInputKeyDown(Key) || Player->GetInputAnalogKeyState(Axis)>(Pressed[I]?.35f:.7f);
		if (Pressed[I]!=Down) TriggerXR(I,Down);

		if (!PointerDots[I].IsValid()) continue;
		UDreamWidget* Widget=nullptr;
		FVector Point,Normal;
		bool bHit=Ray->GetPointerHit(Widget,Point,Normal) && Widget;
		if (!bHit)
		{
			FVector Origin,Direction,End;
			float Length=0;
			FContact Hit;
			auto* Pointer=App.S.Input->FindPointerEventData(Ray->GetXRPointerID());
			if (Ray->GenerateRay(Pointer,Origin,Direction,End,Length) && Scene.Trace(Origin,Direction,Hit,Length))
			{
				bHit=true;
				Point=Hit.Hit.WorldPoint;
			}
		}
		PointerDots[I]->SetVisibility(bHit);
		if (bHit) PointerDots[I]->SetWorldLocation(Point+(Scene.Viewer-Point).GetSafeNormal()*1.4);
	}
	if (Player->WasInputKeyJustPressed(EKeys::OculusTouch_Right_B_Click)) Dismiss();
	if (Player->WasInputKeyJustPressed(EKeys::OculusTouch_Right_A_Click)) ToggleExplosion();
}
