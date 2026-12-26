#include "GalleryWorkshopXR.h"
#include "GalleryWorkshop.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/Components/DreamCanvas.h"
#include "DreamUIBPLibrary.h"
#include "DreamXRPointerComponent.h"
#include "Engine/World.h"
#include "Event/DreamPointerEventData.h"
#include "Event/DreamUIInputUser.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

bool FGalleryWorkshopXR::Build()
{
	auto& S=Bench.App.S;
	if (!S.Camera.IsValid() || !S.Input.IsValid() || !Bench.Rig.IsValid()) return false;
	Bench.Focal=1350.;
	S.Camera->SetActorTransform(Bench.LastView);
	S.Camera->GetCameraComponent()->SetFieldOfView(81.f);
	bPreview=S.bWorkshopXRPreview;
	auto* Scene=Bench.Rig.Get();
	auto* Board=NewObject<USceneComponent>(Scene,NAME_None,RF_Transient);
	Mount=Board;
	Board->SetupAttachment(Scene->GetRootComponent());
	Board->RegisterComponent();
	Console.Reset(UDreamUIBPLibrary::ConstructWidget(Scene->GetWorld(),TEXT("VesperConsole"),nullptr));
	if (!Console.IsValid()) return false;
	Console->SetSizeDelta({1920.,1080.});
	auto* Canvas=Console->AddComponent<UDreamCanvas>();
	Canvas->SetRenderMode(EDreamRenderMode::WorldSpace_DreamUI);
	Canvas->SetBlendDepth(0.f);
	if (!UDreamUIBPLibrary::AttachWidgetToSceneComponent(Console.Get(),Board)) return false;
	Board->SetRelativeTransform(FTransform(FQuat::Identity,FVector(Depth,0.,0.),FVector(Depth/Bench.Focal)));
	Place();
	for (int32 I=0; I<2; ++I)
	{
		auto& Hand=Hands[I];
		auto* Ray=NewObject<UDreamXRPointerComponent>(S.Camera.Get(),NAME_None,RF_Transient);
		Ray->Mode=EDreamXRPointerMode::Controller;
		Ray->Hand=I?EDreamXRPointerHand::Right:EDreamXRPointerHand::Left;
		Hand.Ray=Ray;
		S.Camera->AddInstanceComponent(Ray);
		Ray->RegisterComponent();
		if (bPreview)
		{
			auto* Pose=NewObject<USceneComponent>(Scene,NAME_None,RF_Transient);
			Pose->SetupAttachment(Scene->GetRootComponent());
			Pose->SetRelativeRotation(FVector::UpVector.Rotation());
			Pose->RegisterComponent();
			Ray->SetPoseComponent(Pose);
			Hand.Override=Pose;
		}
		GalleryStudio::FSurface Shape;
		Shape.Use(GalleryStudio::Emission);
		Shape.Oval(FVector::ZeroVector,FVector(.78),I?0xffc242:0x70dbff,12);
		auto* Tip=NewObject<UProceduralMeshComponent>(Scene,NAME_None,RF_Transient);
		Tip->SetupAttachment(Scene->GetRootComponent());
		Tip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Tip->SetCanEverAffectNavigation(false);
		Tip->SetCastShadow(false);
		Tip->SetVisibility(false);
		Tip->SetMaterial(0,Bench.Mesh[0].Material.Get());
		Tip->SetProcMeshSection(0,Shape.Data);
		Tip->RegisterComponent();
		Hand.Tip=Tip;
	}
	UE_LOG(LogTemp,Display,TEXT("WORKSHOP XR ready hands=2 preview=%d"),int32(bPreview));
	return true;
}

void FGalleryWorkshopXR::Release()
{
	for (auto& Hand : Hands)
	{
		if (auto* Ray=Hand.Ray.Get()) { Ray->CancelPointer(); Ray->DestroyComponent(); }
		if (Hand.Override.IsValid()) Hand.Override->DestroyComponent();
		if (Hand.Tip.IsValid()) Hand.Tip->DestroyComponent();
	}
	if (Console.IsValid() && Console->HasRegistered()) Console->DestroyWidget();
	Console.Reset();
	if (Mount.IsValid()) Mount->DestroyComponent();
}

void FGalleryWorkshopXR::Place()
{
	FRotator Head;
	FVector Eye;
	Bench.App.S.Player->GetPlayerViewPoint(Eye,Head);
	if (bPreview) { Eye=FVector::ZeroVector; Head=FRotator::ZeroRotator; }
	Bench.Rig->SetActorLocationAndRotation(Eye,FRotator(0.,Head.Yaw,0.));
	bRecenter=false;
}

void FGalleryWorkshopXR::PoseModel(double Distance,double Float)
{
	constexpr double DisplayDepth=252.;
	const double Scale=DisplayDepth*1750./(Bench.Focal*Distance);
	Bench.Pivot->SetRelativeScale3D(FVector(Scale));
	Bench.Pivot->SetRelativeLocationAndRotation({DisplayDepth,-252.*DisplayDepth/Bench.Focal,-3.+Float*Scale},
		FRotator(Bench.State.Tilt,Bench.State.Angle,0.));
	Bench.App.S.Player->GetPlayerViewPoint(Bench.Eye,Bench.Look);
	if (bPreview) { Bench.Eye=FVector::ZeroVector; Bench.Look=FRotator::ZeroRotator; }
}

bool FGalleryWorkshopXR::Project(FVector Point,FVector2D& At) const
{
	if (!Mount.IsValid()) return false;
	const auto& World=Mount->GetComponentTransform();
	const auto From=World.InverseTransformPosition(Bench.Eye);
	const auto Travel=World.InverseTransformPosition(Point)-From;
	if (From.X>=0. || Travel.X<=.01) return false;
	const auto Intersection=From+Travel*(-From.X/Travel.X);
	At={960.+Intersection.Y,540.-Intersection.Z};
	return true;
}

bool FGalleryWorkshopXR::Submit(int32 Index,bool bDown)
{
	auto& Hand=Hands[Index];
	auto* Ray=Hand.Ray.Get();
	if (!Ray || !Ray->RefreshPointer()) return false;
	auto* Pointer=Bench.App.S.Input->FindPointerEventData(Ray->GetXRPointerID());
	FVector Origin,Direction,End;
	float Range=0.f;
	if (!Pointer || !Ray->GenerateRay(Pointer,Origin,Direction,End,Range)) return false;
	if (bDown==Hand.bPressed) return true;
	if (!Ray->SetTriggerPressed(bDown)) return false;
	Hand.bPressed=bDown;
	if (bDown)
	{
		Hand.InitialDirection=Direction;
		Hand.bMesh=!Pointer->EnterWidget;
	}
	else
	{
		if (Hand.bMesh && !Pointer->EnterWidget && !Pointer->PressWidget &&
			FVector::DotProduct(Hand.InitialDirection,Direction)>.995)
		{
			double Distance=Range;
			Bench.LastHit=Bench.PickRay(Origin,Direction,Distance);
			if (Bench.LastHit==GalleryRelic::Frame) Bench.SetFinish((Bench.State.Current().Finish+1)%6);
			else if (Bench.LastHit>0) Bench.Select(Bench.LastHit);
			Bench.Zones->DismissContext();
		}
		Hand.bMesh=false;
	}
	return true;
}

void FGalleryWorkshopXR::Update(double Delta)
{
	auto& S=Bench.App.S;
	if (!S.Input.IsValid() || !S.Player.IsValid() || !Mount.IsValid()) return;
	auto* Player=S.Player.Get();
	if (bRecenter || (!bPreview && Ticks==15)) Place();
	if (bPreview && S.bExit) Preview();
	++Ticks;
	Bench.Hover=INDEX_NONE;
	for (int32 I=0; I<2; ++I)
	{
		auto& Hand=Hands[I];
		auto* Ray=Hand.Ray.Get();
		if (!Ray || !Hand.Tip.IsValid()) continue;
		if (!Ray->IsPointerTracked())
		{
			Hand.Tip->SetVisibility(false);
			Hand.bPressed=Hand.bMesh=false;
			continue;
		}
		if (!bPreview)
		{
			const auto& Key=I?EKeys::OculusTouch_Right_Trigger_Click:EKeys::OculusTouch_Left_Trigger_Click;
			const auto& Axis=I?EKeys::OculusTouch_Right_Trigger_Axis:EKeys::OculusTouch_Left_Trigger_Axis;
			const bool bHeld=Player->IsInputKeyDown(Key) || Player->GetInputAnalogKeyState(Axis)>(Hand.bPressed?.35f:.70f);
			if (bHeld!=Hand.bPressed) Submit(I,bHeld);
		}
		UDreamWidget* Widget=nullptr;
		FVector At,Normal;
		bool bFound=Ray->GetPointerHit(Widget,At,Normal) && Widget;
		if (!bFound)
		{
			auto* Pointer=S.Input->FindPointerEventData(Ray->GetXRPointerID());
			FVector Origin,Direction,End;
			float Range=0.f;
			if (Pointer && Ray->GenerateRay(Pointer,Origin,Direction,End,Range))
			{
				double Distance=Range;
				const int32 Part=Bench.PickRay(Origin,Direction,Distance);
				if (Part!=INDEX_NONE) {Bench.Hover=Part; At=Origin+Direction*Distance; bFound=true;}
				else
				{
					const auto& Plane=Mount->GetComponentTransform();
					const auto Local=Plane.InverseTransformPosition(Origin);
					const auto Aim=Plane.InverseTransformVector(Direction);
					if (Aim.X>0.01 && Local.X<0. && -Local.X/Aim.X<Range)
					{
						const auto Cross=Local-Aim*(Local.X/Aim.X);
						bFound=FMath::Abs(Cross.Y)<=960. && FMath::Abs(Cross.Z)<=540.;
						At=Plane.TransformPosition(Cross);
					}
				}
			}
		}
		Hand.Tip->SetVisibility(bFound);
		if (bFound) Hand.Tip->SetWorldLocation(At+(Bench.Eye-At).GetSafeNormal()*1.55);
	}
	if (bPreview) return;
	const double Stick=Player->GetInputAnalogKeyState(EKeys::OculusTouch_Right_Thumbstick_X);
	if (FMath::Abs(Stick)>.14) { Bench.State.Angle+=Stick*Delta*84.; Bench.State.bTurn=false; Bench.bRepaint=true; }
	if (Player->WasInputKeyJustPressed(EKeys::OculusTouch_Right_A_Click)) Bench.ToggleExploded();
	if (Player->WasInputKeyJustPressed(EKeys::OculusTouch_Right_B_Click)) Place();
}
