#include "GalleryHarborScene.h"
#include "GalleryHarborMesh.h"
#include "GallerySession.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/Components/DreamWidget.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogBeaconBay, Log, All);

FGalleryHarborScene::FGalleryHarborScene(FGallerySession& InSession, FGalleryHarborState& InState)
	: S(InSession), State(InState)
{
}

bool FGalleryHarborScene::Build()
{
	using namespace GalleryHarbor;
	if (!S.Camera.IsValid()) return false;
	OriginalPose = S.Camera->GetActorTransform();
	OriginalFOV = S.Camera->GetCameraComponent()->FieldOfView;
	FActorSpawnParameters Args;
	Args.ObjectFlags |= RF_Transient;
	Rig = S.Owner.GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Args);
	if (!Rig.IsValid()) return false;
	auto* Pivot = NewObject<USceneComponent>(Rig.Get(), NAME_None, RF_Transient);
	Rig->SetRootComponent(Pivot);
	Pivot->RegisterComponent();
	auto Material = [this](const TCHAR* Name) -> UMaterialInstanceDynamic*
	{
		const FString Asset = FString::Printf(TEXT("/Game/Gallery/Harbor/M_Harbor%s.M_Harbor%s"), Name, Name);
		auto* Parent = LoadObject<UMaterialInterface>(nullptr, *Asset);
		return Parent ? UMaterialInstanceDynamic::Create(Parent, Rig.Get()) : nullptr;
	};
	Paint = Material(TEXT("Paint"));
	Sky = Material(TEXT("Sky"));
	Sea = Material(TEXT("Sea"));
	Glow = Material(TEXT("Glow"));
	if (!Paint.IsValid() || !Sky.IsValid() || !Sea.IsValid() || !Glow.IsValid()) return false;

	auto Install = [&](const TCHAR* Name, UMaterialInstanceDynamic* Mat, const FMesh& Mesh)
	{
		auto* Part = NewObject<UProceduralMeshComponent>(Rig.Get(), Name, RF_Transient);
		Part->SetupAttachment(Pivot);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetMaterial(0,Mat);
		Part->SetProcMeshSection(0,Mesh.Data);
		Part->RegisterComponent();
		Faces += Mesh.Data.ProcIndexBuffer.Num()/3;
		return Part;
	};
	{
		FMesh Dome, Water;
		Dome.Box({0,0,0},{260000,260000,260000},Chalk);
		Water.Quad({-100000,-100000,0},{100000,-100000,0},{100000,100000,0},{-100000,100000,0},Chalk);
		Install(TEXT("Sky"),Sky.Get(),Dome);
		Install(TEXT("Sea"),Sea.Get(),Water);
	}
	{
		FMesh Landscape;
		Coast(Landscape);
		Village(Landscape);
		Windmill(Landscape);
		Install(TEXT("Islands"),Paint.Get(),Landscape);
	}
	FMesh Vanes, Hull, Shafts, Gulls, Lamp;
	Sails(Vanes);
	Boat(Hull);
	Beam(Shafts);
	Birds(Gulls);
	Lamp.Glow=2.3;
	Lamp.Taper({0,0,-17},34,28,28,0xffcd63,18);
	Rotor = Install(TEXT("Vanes"),Paint.Get(),Vanes);
	Vessel = Install(TEXT("Ship"),Paint.Get(),Hull);
	Sweep = Install(TEXT("Shafts"),Glow.Get(),Shafts);
	Flock = Install(TEXT("Gulls"),Paint.Get(),Gulls);
	Bulb = Install(TEXT("Lamp"),Paint.Get(),Lamp);
	Bulb->SetWorldLocation(Lantern);
	for (auto& Pin : Pins)
	{
		auto* Component=NewObject<USceneComponent>(Rig.Get(),NAME_None,RF_Transient);
		Component->SetupAttachment(Pivot);
		Component->RegisterComponent();
		Pin.Anchor = Component;
	}
	Step(0.);
	UE_LOG(LogBeaconBay, Display, TEXT("HARBOR READY triangles=%d meshes=8"), Faces);
	return true;
}

void FGalleryHarborScene::Release()
{
	for (auto& Pin : Pins)
	{
		if (IsValid(Pin.Root.Get()) && Pin.Root->HasRegistered()) Pin.Root->DestroyWidget();
		Pin.Root.Reset();
		Pin.Button = nullptr;
	}
	if (Rig.IsValid()) Rig->Destroy();
	if (S.Camera.IsValid())
	{
		S.Camera->SetActorTransform(OriginalPose);
		S.Camera->GetCameraComponent()->SetFieldOfView(OriginalFOV);
	}
	UE_LOG(LogBeaconBay, Display, TEXT("HARBOR RELEASE restoredFov=%.1f"), OriginalFOV);
}

void FGalleryHarborScene::Collect(TArray<UDreamWidget*>& Out) const
{
	for (const auto& Pin : Pins)
	{
		if (!Pin.Root.IsValid()) continue;
		TArray<UDreamWidget*> Children;
		UDreamWidget::CollectChildrenWidgets(Pin.Root.Get(), Children, true);
		Out.Append(Children);
	}
}

void FGalleryHarborScene::Step(double Delta)
{
	using namespace GalleryHarbor;
	if (!Rig.IsValid() || !S.Camera.IsValid()) return;
	auto& B=State;
	B.Time+=Delta;
	B.Dusk=FMath::FInterpConstantTo(B.Dusk,B.bNight?1.:0.,Delta,.87);
	B.Wind=FMath::FInterpConstantTo(B.Wind,B.bWind?1.:0.,Delta,1.2);
	B.Blade=FMath::Fmod(B.Blade+Delta*42.*B.Wind,360.);
	if (B.bSailing) B.Course=FMath::Fmod(B.Course+Delta*.30,UE_TWO_PI);
	if (B.bOrbit) B.Bearing+=Delta*8.;
	B.Bearing=FMath::UnwindDegrees(B.Bearing);
	B.Elevation=FMath::Clamp(B.Elevation,3.,55.);
	B.TargetRange=FMath::Clamp(B.TargetRange,970.,2450.);
	B.Range=FMath::FInterpTo(B.Range,B.TargetRange,Delta,9.);
	View=FRotator(-B.Elevation,B.Bearing,0.);
	Eye=FVector(0.,0.,207.)-View.Vector()*B.Range;
	// Hold the same projection in design units on a 16:9 screen and ultrawide.
	const double Fit=FMath::Max(.001,GalleryLayout::Fit(S.Viewport));
	LensWidth=FMath::RadiansToDegrees(2.*FMath::Atan(S.Viewport.X*.5/(Focal*Fit)));
	S.Camera->SetActorLocationAndRotation(Eye,View);
	S.Camera->GetCameraComponent()->SetFieldOfView(float(LensWidth));
	Rotor->SetWorldLocationAndRotation(Hub,FRotator(0,0,B.Blade));
	Bulb->SetVisibility(B.bLamp);
	Sweep->SetVisibility(B.bLamp);
	Sweep->SetWorldLocationAndRotation(Lantern,FRotator(0,FMath::Fmod(B.Time*27.+59.,360.),0));

	const double Sn=FMath::Sin(B.Course), Cs=FMath::Cos(B.Course);
	const FVector Center(-373.-93.*(1.-Cs)-20.*Sn,198.+134.*Sn+126.*(1.-Cs),2.+2.1*FMath::Sin(1.4*B.Time));
	const double Angle=FMath::Atan2(134.*Cs+126.*Sn,-93.*Sn-20.*Cs);
	Vessel->SetWorldLocationAndRotation(Center,FRotator(1.6*FMath::Cos(B.Time*1.35),
		FMath::RadiansToDegrees(Angle),2.9*FMath::Sin(1.82*B.Time)));
	const double Arc=FMath::Fmod(B.Time*.13+1.34,UE_TWO_PI);
	Flock->SetWorldLocationAndRotation(Circle(Arc,645.,412.+27.*FMath::Sin(B.Time*1.44)),
		FRotator(5.*FMath::Sin(B.Time*2.),90.+FMath::RadiansToDegrees(Arc),-12.));
	const float Twilight=float(FMath::SmoothStep(0.,1.,B.Dusk));
	Sea->SetVectorParameterValue(TEXT("Wake"),FLinearColor(float(Center.X),float(Center.Y),float(Angle),0.f));
	if (Twilight != PreviousDusk)
	{
		PreviousDusk = Twilight;
		for (auto* Mat : { Paint.Get(),Sky.Get(),Sea.Get(),Glow.Get() })
			Mat->SetScalarParameterValue(TEXT("Dusk"),Twilight);
	}
	for (auto* Mat : { Sky.Get(),Sea.Get() }) Mat->SetScalarParameterValue(TEXT("Clock"),float(B.Time));
}

FVector FGalleryHarborScene::Target(int32 Index) const
{
	if (Index==0) return GalleryHarbor::Lantern;
	if (Index==1) return GalleryHarbor::Hub;
	return Vessel->GetComponentTransform().TransformPosition(FVector(4,0,91));
}

bool FGalleryHarborScene::ViewPoint(FVector Point,FVector2D& Design,double& Unit) const
{
	const FVector P=View.UnrotateVector(Point-Eye);
	if (P.X<10.) return false;
	Unit=P.X/Focal;
	Design=FVector2D(960.+P.Y/Unit,540.-P.Z/Unit);
	return true;
}

bool FGalleryHarborScene::Occluded(int32 Index,FVector Point) const
{
	// Scene depth clips the pixels. These coarse blockers also retire the
	// click targets when the camera flies behind terrain. No physics cook.
	const FBox Blockers[] = {
		FBox(FVector(-135,-320,0), FVector(189,78,152)), FBox(FVector(56,260,0), FVector(246,443,88)),
		FBox(FVector(-35,-205,166), FVector(78,-129,382)), FBox(FVector(112,317,95), FVector(187,395,280)),
		FBox(FVector(-62,-111,166), FVector(42,33,253))
	};
	for (int32 J=0; J<UE_ARRAY_COUNT(Blockers); ++J)
	{
		if (J==Index+2 && Index<2) continue;
		if (FMath::LineBoxIntersection(Blockers[J],Eye,Point,Point-Eye)) return true;
	}
	return false;
}
