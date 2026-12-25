#include "GalleryStudioScene.h"
#include "GalleryStudioMesh.h"
#include "GallerySession.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/Components/DreamWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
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

void FGalleryStudioState::BeginWave(int32 Tone,FVector Center)
{
	if (Tone<0 || Tone>=UE_ARRAY_COUNT(GalleryStudio::Finishes) || Center.ContainsNaN()) return;
	PreviousPaint=PaintColor();
	Color=Tone;
	WaveOrigin=Center;
	WaveAge=0.;
	// Every point of the closed car is in this rest-space envelope. Finish
	// only after even the furthest corner has crossed the feathered front.
	WaveEnd=(Center.GetAbs()+FVector(235.,117.,135.)).Size()+34.;
	bWave=PaintColor()!=PreviousPaint;
}

void FGalleryStudioState::SwitchMode()
{
	bLab=!bLab;
	bPhoto=bExplode=bSpin=bWave=false;
	Separation=0.;
	TargetAngle=Angle;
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
		Room=Install(Origin,Surround,Interior);
		Install(Origin,FloorMaterial.Get(),Floor);
	}
	Podium=Group(Origin);
	FSurface Sections[PartCount];
	Sections[Chassis].Shell();
	Sections[Bonnet].Hood();
	Sections[Wing].Wing();
	for (int32 I=0; I<2; ++I)
	{
		const double Sign=I==0?-1.:1.;
		Sections[DoorL+I].Doors(Sign);
		for (int32 AxleIndex=0; AxleIndex<2; ++AxleIndex)
		{
			auto& Wheel=Sections[FrontL+2*AxleIndex+I];
			Wheel.Frame=FTransform(FVector(AxleIndex==0?-Axle:Axle,Sign*84.,HubZ));
			Wheel.Wheel(Sign);
		}
	}
	// All parts are authored in the same rest frame. Extra UVs carry those
	// coordinates through door hinges, wheel travel and mirrored transforms.
	for (auto& Section : Sections)
	{
		for (auto& V : Section.Data.ProcVertexBuffer)
		{
			V.UV1=FVector2D(V.Position.X,V.Position.Y);
			V.UV2=FVector2D(V.Position.Z,0.);
		}
	}
	for (int32 Reflection=0; Reflection<2; ++Reflection)
	{
		auto* Assembly=Group(Podium.Get());
		if (Reflection) Assembly->SetRelativeScale3D({1.,1.,-1.});
		for (int32 Index=0; Index<PartCount; ++Index)
			Parts[Index].Mesh[Reflection]=Install(Assembly,BodyMaterial.Get(),Sections[Index]);
	}
	for (auto* Panel : { &Wall,&Paint,&Controls }) Panel->Mount=Group(Origin);
	Wall.Mount->SetWorldTransform(FTransform(FRotator::ZeroRotator,FVector(493,-50,189),FVector(.635)));
	bBuilt=true;
	Step(0.);
	UE_LOG(LogAutoStudio,Display,TEXT("STUDIO READY triangles=%d meshes=%d"),Triangles,2+2*int32(PartCount));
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
	const double SpinAngle=A.bLab && !bTracked ? 0. : A.Angle;
	Podium->SetRelativeRotation(FRotator(0,SpinAngle,0));
	Room->SetVisibility(!A.bLab);
	A.Separation=FMath::FInterpConstantTo(A.Separation,A.bExplode?1.:0.,Delta,.90);
	PoseParts();
	auto* Body=BodyMaterial.Get();
	Body->SetVectorParameterValue(TEXT("Pigment"),FLinearColor::FromSRGBColor(A.PaintColor()));
	Body->SetScalarParameterValue(TEXT("Lab"),A.bLab?1.f:0.f);
	Body->SetScalarParameterValue(TEXT("Satin"),A.bSatin?1.f:0.f);
	if (A.bWave)
	{
		A.WaveAge+=Delta;
		if (A.WaveAge>=1.) A.bWave=false;
		Body->SetVectorParameterValue(TEXT("SourcePaint"),FLinearColor::FromSRGBColor(A.PreviousPaint));
		Body->SetVectorParameterValue(TEXT("WaveOrigin"),FLinearColor(float(A.WaveOrigin.X),float(A.WaveOrigin.Y),float(A.WaveOrigin.Z),1.f));
	}
	Body->SetScalarParameterValue(TEXT("WaveRadius"),A.bWave?float(FMath::Max(.001,A.WaveAge*A.WaveEnd)):0.f);
	Body->SetScalarParameterValue(TEXT("Alloy"),A.bBronze?1.f:0.f);
	Body->SetScalarParameterValue(TEXT("Lamps"),A.bLights?1.f:0.f);
	FloorMaterial->SetScalarParameterValue(TEXT("Lamps"),A.bLights?1.f:0.f);
	FloorMaterial->SetScalarParameterValue(TEXT("Spin"),float(FMath::DegreesToRadians(SpinAngle)));
	FloorMaterial->SetScalarParameterValue(TEXT("Lab"),A.bLab?1.f:0.f);
	FloorMaterial->SetScalarParameterValue(TEXT("Separation"),float(FMath::SmoothStep(0.,1.,A.Separation)));

	constexpr double Focal=2200.;
	const double Fit=GalleryLayout::Fit(S.Viewport);
	const double Spread=FMath::SmoothStep(0.,1.,A.Separation);
	// The inspection camera physically circles the vehicle. In a headset keep
	// the player stationary and rotate the display instead.
	const bool bOrbit=A.bLab && !bTracked;
	const FRotator View(bTracked?0.:-(A.Elevation+(A.bLab?6.+7.*Spread:0.)),bOrbit?-A.Angle:0.,0.);
	const double Distance=(A.bLab?.925:1.)*A.Range+Spread*445.;
	FVector Focus(0.,A.bPhoto || A.bLab?0.:A.Range*.081,bTracked?151.:A.bLab?39.+Spread*18.:73.);
	if (A.bLab && !A.bPhoto && !bTracked)
		Focus+=View.RotateVector(FVector(0.,20.*(1.-Spread),0.));
	const FVector Eye=Focus-View.Vector()*Distance;
	S.Camera->SetActorLocationAndRotation(Eye,View);
	S.Camera->GetCameraComponent()->SetFieldOfView(float(FMath::RadiansToDegrees(2.*FMath::Atan(S.Viewport.X*.5/(Fit*Focal)))));
	Viewer=Eye;
	Facing=View.Quaternion();
	if (bTracked && S.Player.IsValid())
	{
		FRotator Head;
		S.Player->GetPlayerViewPoint(Viewer,Head);
		Facing=Head.Quaternion();
	}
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
