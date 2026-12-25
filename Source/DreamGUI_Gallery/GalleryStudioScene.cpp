#include "GalleryStudioScene.h"
#include "GalleryStudioMesh.h"
#include "GallerySession.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/Components/DreamWidget.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogAutoStudio, Log, All);

FColor FGalleryStudioState::PaintColor() const
{
	using namespace GalleryStudio;
	if (Color!=INDEX_NONE) return Finishes[Color].Color;
	constexpr int32 Last=UE_ARRAY_COUNT(HueStops)-1;
	const double X=FMath::Clamp(Hue,0.,1.)*Last;
	const int32 I=FMath::Min(FMath::FloorToInt(X),Last-1);
	const auto& A=HueStops[I];
	const auto& B=HueStops[I+1];
	const double T=X-I;
	auto Channel=[T](int32 From,int32 To){return uint8(FMath::RoundToInt(From+T*(To-From)));};
	return FColor(Channel(A.R,B.R),Channel(A.G,B.G),Channel(A.B,B.B));
}

void FGalleryStudioState::Preset(double Target)
{
	bSpin=false;
	TargetAngle=Angle+FMath::FindDeltaAngleDegrees(Angle,Target);
}

bool FGalleryStudioScene::Build()
{
	using namespace GalleryStudio;
	if (!S.Camera.IsValid()) return false;
	Previous=S.Camera->GetActorTransform();
	PreviousFOV=S.Camera->GetCameraComponent()->FieldOfView;
	FActorSpawnParameters Args;
	Args.ObjectFlags |= RF_Transient;
	Rig=S.Owner.GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),FTransform::Identity,Args);
	if (!Rig.IsValid()) return false;
	auto* Origin=NewObject<USceneComponent>(Rig.Get(),NAME_None,RF_Transient);
	Rig->SetRootComponent(Origin);
	Origin->RegisterComponent();
	auto Group=[&](USceneComponent* Parent)
	{
		auto* G=NewObject<USceneComponent>(Rig.Get(),NAME_None,RF_Transient);
		G->SetupAttachment(Parent);
		G->RegisterComponent();
		return G;
	};
	auto Load=[&](const TCHAR* Part) -> UMaterialInstanceDynamic*
	{
		const FString Path=FString::Printf(TEXT("/Game/Gallery/Studio/M_Studio%s.M_Studio%s"),Part,Part);
		auto* Source=LoadObject<UMaterialInterface>(nullptr,*Path);
		return Source?UMaterialInstanceDynamic::Create(Source,Rig.Get()):nullptr;
	};
	BodyMaterial=Load(TEXT("Body"));
	FloorMaterial=Load(TEXT("Floor"));
	auto* Surround=Load(TEXT("Room"));
	if (!BodyMaterial.IsValid() || !FloorMaterial.IsValid() || !Surround) return false;

	auto Install=[&](USceneComponent* Parent, UMaterialInstanceDynamic* Material, const FSurface& Mesh)
	{
		auto* Part=NewObject<UProceduralMeshComponent>(Rig.Get(),NAME_None,RF_Transient);
		Part->SetupAttachment(Parent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetMaterial(0,Material);
		Part->SetProcMeshSection(0,Mesh.Data);
		Part->RegisterComponent();
		Triangles+=Mesh.Data.ProcIndexBuffer.Num()/3;
		return Part;
	};
	{
		FSurface Interior, Floor;
		Interior.Room();
		Floor.Quad({-1500,-1400,0},{1500,-1400,0},{1500,1400,0},{-1500,1400,0},White);
		Install(Origin,Surround,Interior);
		Install(Origin,FloorMaterial.Get(),Floor);
	}
	Podium=Group(Origin);
	FSurface Car, Leaves[2];
	Car.Shell();
	for (int32 Side=0; Side<2; ++Side)
	{
		const double Sign=Side==0?-1.:1.;
		Leaves[Side].Doors(Sign);
		for (double X : {-Axle,Axle})
		{
			TGuardValue<FTransform> Local(Car.Frame,FTransform(FVector(X,Sign*84.,HubZ)));
			Car.Wheel(Sign);
		}
	}
	// The reflected assembly shares the three meshes' paint instance and mirrors
	// their articulation under a translucent platform. No scene capture is needed.
	for (int32 Reflection=0; Reflection<2; ++Reflection)
	{
		auto* Assembly=Group(Podium.Get());
		if (Reflection) Assembly->SetRelativeScale3D({1.,1.,-1.});
		Install(Assembly,BodyMaterial.Get(),Car);
		for (int32 Side=0; Side<2; ++Side)
			Doors[Reflection][Side]=Install(Assembly,BodyMaterial.Get(),Leaves[Side]);
	}
	for (auto* Panel : { &Wall,&Paint,&Controls }) Panel->Mount=Group(Origin);
	Wall.Mount->SetWorldTransform(FTransform(FRotator::ZeroRotator,FVector(493,-50,189),FVector(.635)));
	bBuilt=true;
	Step(0.);
	UE_LOG(LogAutoStudio,Display,TEXT("STUDIO READY triangles=%d meshes=8"),Triangles);
	return true;
}

void FGalleryStudioScene::Step(double Delta)
{
	using namespace GalleryStudio;
	if (!bBuilt || !S.Camera.IsValid() || !Rig.IsValid() || S.Viewport.X<=0 || S.Viewport.Y<=0) return;
	auto& A=State;
	if (A.bSpin) A.TargetAngle=A.Angle+Delta*16.;
	A.Angle=A.bSpin ? A.TargetAngle : FMath::FInterpTo(A.Angle,A.TargetAngle,Delta,6.8);
	if (FMath::Abs(A.Angle)>720.)
	{
		const double Turns=A.Angle-FMath::UnwindDegrees(A.Angle);
		A.TargetAngle-=Turns;
		A.Angle-=Turns;
	}
	A.TargetRange=FMath::Clamp(A.TargetRange,685.,1190.);
	A.Range=FMath::FInterpTo(A.Range,A.TargetRange,Delta,10.);
	A.Elevation=FMath::Clamp(A.Elevation,2.5,32.);
	A.Open=FMath::FInterpConstantTo(A.Open,A.bDoors?1.:0.,Delta,1.24);
	Podium->SetRelativeRotation(FRotator(0,A.Angle,0));
	const double Lift=FMath::SmoothStep(0.,1.,A.Open);
	for (int32 Side=0; Side<2; ++Side)
	{
		const double Sign=Side==0?-1.:1.;
		const FQuat Q=FRotator(44.*Lift,Sign*24.*Lift,-Sign*9.*Lift).Quaternion();
		const FVector H=Pivot(Sign);
		for (auto& Pair : Doors)
			Pair[Side]->SetRelativeLocationAndRotation(H-Q.RotateVector(H),Q);
	}
	auto* Body=BodyMaterial.Get();
	Body->SetVectorParameterValue(TEXT("Pigment"),FLinearColor::FromSRGBColor(A.PaintColor()));
	Body->SetScalarParameterValue(TEXT("Satin"),A.bSatin?1.f:0.f);
	Body->SetScalarParameterValue(TEXT("Alloy"),A.bBronze?1.f:0.f);
	Body->SetScalarParameterValue(TEXT("Lamps"),A.bLights?1.f:0.f);
	FloorMaterial->SetScalarParameterValue(TEXT("Lamps"),A.bLights?1.f:0.f);
	FloorMaterial->SetScalarParameterValue(TEXT("Spin"),float(FMath::DegreesToRadians(A.Angle)));

	constexpr double Focal=2200.;
	const double Fit=GalleryLayout::Fit(S.Viewport);
	const FRotator View(-A.Elevation,0,0);
	const FVector Focus(0,A.bPhoto?0.:A.Range*.081,73.);
	const FVector Eye=Focus-View.Vector()*A.Range;
	S.Camera->SetActorLocationAndRotation(Eye,View);
	S.Camera->GetCameraComponent()->SetFieldOfView(float(FMath::RadiansToDegrees(2.*FMath::Atan(S.Viewport.X*.5/(Fit*Focal)))));
	// The console follows the viewing rail. Both panels remain distinct physical
	// planes in the room with perspective, parallax and depth-tested world rays.
	auto Dock=[&](FPanel& Panel,double Depth,double X,double Y,FRotator Cant)
	{
		const double Scale=Depth/Focal;
		const FVector Center=Eye+View.RotateVector({Depth,(X-960.)*Scale,(540.-Y)*Scale});
		Panel.Mount->SetWorldTransform(FTransform(View.Quaternion()*Cant.Quaternion(),Center,FVector(Scale)));
	};
	Dock(Paint,575.,1650.,528.,FRotator(4.,12.,0.));
	Dock(Controls,467.,769.,951.,FRotator(-18.,0.,0.));
	if (Wall.Root.IsValid()) Wall.Root->SetShown(A.Elevation<13.8);
}

void FGalleryStudioScene::Collect(TArray<UDreamWidget*>& Out) const
{
	for (const FPanel* Panel : { &Wall,&Paint,&Controls })
	{
		if (!Panel->Root.IsValid()) continue;
		TArray<UDreamWidget*> Nodes;
		UDreamWidget::CollectChildrenWidgets(Panel->Root.Get(),Nodes,true);
		Out.Append(Nodes);
	}
}

void FGalleryStudioScene::ClearUI()
{
	for (auto* Panel : { &Wall,&Paint,&Controls })
	{
		if (IsValid(Panel->Root.Get()) && Panel->Root->HasRegistered()) Panel->Root->DestroyWidget();
		Panel->Root.Reset();
	}
	for (auto& Color : Swatches) Color=nullptr;
	for (auto& Choice : Finish) Choice=nullptr;
	for (auto& Camera : Angles) Camera=nullptr;
	Lights=DoorSwitch=Wheels=Spin=HueBar=nullptr;
	Drag=INDEX_NONE;
}

void FGalleryStudioScene::Release()
{
	ClearUI();
	bBuilt=false;
	if (Rig.IsValid()) Rig->Destroy();
	if (S.Camera.IsValid())
	{
		S.Camera->SetActorTransform(Previous);
		S.Camera->GetCameraComponent()->SetFieldOfView(PreviousFOV);
	}
	UE_LOG(LogAutoStudio,Display,TEXT("STUDIO RELEASE restoredFov=%.1f"),PreviousFOV);
}
