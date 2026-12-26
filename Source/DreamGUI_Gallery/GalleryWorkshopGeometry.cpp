#include "GalleryWorkshop.h"
#include "GalleryWorkshopXR.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Event/DreamUIInputUser.h"
#include "Extensions/DreamSpatialAnchor.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "Extensions/DreamSpatialCallouts.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace GalleryWorkshopGeometry
{
	UProceduralMeshComponent* AddSection(AActor* Owner, USceneComponent* Parent, UMaterialInstanceDynamic* Material)
	{
		auto* Part=NewObject<UProceduralMeshComponent>(Owner, NAME_None, RF_Transient);
		Part->SetupAttachment(Parent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetMaterial(0,Material);
		Part->RegisterComponent();
		return Part;
	}
}

FGalleryWorkshop::FGalleryWorkshop(FGalleryShowcase& Parent, FGalleryWorkshopState& InState)
	: FGalleryDrawing(Parent), App(Parent), State(InState)
{
}

bool FGalleryWorkshop::Install(int32 Part,int32 Variant)
{
	if (Part<0 || Part>=GalleryRelic::PartCount || Variant<0 || Variant>2) return false;
	auto& Section=Mesh[Part];
	if (Section.Installed==Variant) return true;
	GalleryStudio::FSurface Shape;
	GalleryRelic::Build(Shape,EPart(Part),Variant);
	auto& Geometry=Shape.Data;
	TArray<FVector> Vertices;
	TArray<int32> Indices;
	Vertices.Reserve(Geometry.ProcVertexBuffer.Num());
	Indices.Reserve(Geometry.ProcIndexBuffer.Num());
	for (const auto& V : Geometry.ProcVertexBuffer) Vertices.Add(V.Position);
	for (const auto Index : Geometry.ProcIndexBuffer) Indices.Add(int32(Index));
	if (!Section.Part.IsValid() || !Section.Picker.IsValid() ||
		!Section.Picker->BuildTriangles(Vertices,Indices,{})) return false;
	Section.Part->SetProcMeshSection(0,Geometry);
	if (Section.Installed!=INDEX_NONE) Section.Swap=1.;
	Section.Installed=Variant;
	++ChangedMeshes;
	return true;
}

bool FGalleryWorkshop::Geometry()
{
	using namespace GalleryWorkshopGeometry;
	if (!App.S.Camera.IsValid()) return false;
	LastView=App.S.Camera->GetActorTransform();
	LastFov=App.S.Camera->GetCameraComponent()->FieldOfView;
	FActorSpawnParameters Args;
	Args.ObjectFlags|=RF_Transient;
	Rig=App.S.Owner.GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),FTransform::Identity,Args);
	if (!Rig.IsValid()) return false;
	auto* Origin=NewObject<USceneComponent>(Rig.Get(),NAME_None,RF_Transient);
	Rig->SetRootComponent(Origin);
	Origin->RegisterComponent();
	Pivot=NewObject<USceneComponent>(Rig.Get(),NAME_None,RF_Transient);
	Pivot->SetupAttachment(Origin);
	Pivot->RegisterComponent();
	auto* Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Gallery/Workshop/M_WorkshopRelic.M_WorkshopRelic"));
	auto* Sky=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Gallery/Workshop/M_WorkshopStars.M_WorkshopStars"));
	if (!Metal || !Sky) return false;
	Stars=UMaterialInstanceDynamic::Create(Sky,Rig.Get());
	if (!Stars.IsValid()) return false;
	GalleryStudio::FSurface Backdrop;
	Backdrop.Quad({535,-2700,-1900},{535,2700,-1900},{535,2700,1900},{535,-2700,1900},GalleryStudio::White);
	AddSection(Rig.Get(),Origin,Stars.Get())->SetProcMeshSection(0,Backdrop.Data);
	int32 Faces=0;
	for (int32 I=0; I<GalleryRelic::PartCount; ++I)
	{
		auto& Section=Mesh[I];
		Section.Material=UMaterialInstanceDynamic::Create(Metal,Rig.Get());
		if (!Section.Material.IsValid()) return false;
		Section.Part=AddSection(Rig.Get(),Pivot.Get(),Section.Material.Get());
		Section.Picker.Reset(NewObject<UDreamSpatialSurfaceSnapshot>(Rig.Get(),NAME_None,RF_Transient));
		if (!Install(I,State.Current().Modules[I])) return false;
		Faces+=Section.Part->GetProcMeshSection(0)->ProcIndexBuffer.Num()/3;
	}
	UpdateGeometry(0.);
	UE_LOG(LogTemp,Display,TEXT("WORKSHOP GEOMETRY parts=%d triangles=%d"),int32(GalleryRelic::PartCount),Faces);
	return true;
}

void FGalleryWorkshop::UpdateGeometry(double Delta)
{
	if (!Rig.IsValid() || !App.S.Camera.IsValid() || App.S.Viewport.X<1 || App.S.Viewport.Y<1) return;
	const auto& Kit=State.Current();
	State.Clock+=Delta;
	if (State.bTurn) State.Angle+=Delta*17.5;
	State.Angle=FMath::UnwindDegrees(State.Angle);
	State.Tilt=FMath::Clamp(State.Tilt,-48.,56.);
	State.TargetZoom=FMath::Clamp(State.TargetZoom,.63,1.31);
	State.Zoom=FMath::FInterpTo(State.Zoom,State.TargetZoom,Delta,10.);
	State.Spread=FMath::FInterpConstantTo(State.Spread,State.bExploded?1.:0.,Delta,1.53);
	const double K=FMath::SmoothStep(0.,1.,State.Spread);
	const double Scale=GalleryLayout::Fit(App.S.Viewport);
	const double Distance=(479.+167.*K)/(State.Zoom*(State.bPhoto?1.17:1.));
	const double Float=1.7*FMath::Sin(State.Clock*.95);
	if (XR)
	{
		// Keep the viewer stationary. Magnification and separation affect the
		// object behind the physical console, never the tracking origin.
		XR->PoseModel(Distance,Float);
	}
	else
	{
		const FVector Aim(0.,State.bPhoto?0.:Distance*.144,State.bPhoto?1.:Distance*.008);
		Eye=Aim-FVector(Distance,0,0);
		Look=FRotator::ZeroRotator;
		App.S.Camera->SetActorLocationAndRotation(Eye,Look);
		const double Fov=2.*FMath::RadiansToDegrees(FMath::Atan(App.S.Viewport.X*.5/(Scale*Focal)));
		App.S.Camera->GetCameraComponent()->SetFieldOfView(float(Fov));
		Pivot->SetRelativeLocationAndRotation({0.,0.,Float},FRotator(State.Tilt,State.Angle,0.));
	}
	const FLinearColor Spark=FLinearColor::FromSRGBColor(Glow(Kit.Finish));
	const FLinearColor Dye=FLinearColor::FromSRGBColor(Tint(Kit.Finish));
	const auto Inlay=FLinearColor::FromSRGBColor(Kit.Finish%2?FColor(179,203,233):FColor(249,179,78));
	Stars->SetVectorParameterValue(TEXT("Spark"),Spark);
	Stars->SetScalarParameterValue(TEXT("Clock"),float(State.Clock));
	for (int32 I=0; I<GalleryRelic::PartCount; ++I)
	{
		auto& Section=Mesh[I];
		if (!Section.Part.IsValid() || !Section.Material.IsValid()) continue;
		if (Section.Installed!=Kit.Modules[I] && !Install(I,Kit.Modules[I]))
		{
			App.S.Failure(TEXT("A workshop module failed to rebuild"));
			return;
		}
		Section.Swap=FMath::Max(0.,Section.Swap-Delta*2.7);
		const double Pulse=Section.Swap*Section.Swap;
		const double Light=(State.bPhoto?0.:State.Slot==I?.33:Hover==I?.46:0.)+Pulse*.75;
		Section.Shine=FMath::FInterpTo(Section.Shine,Light,Delta,13.);
		const FVector Shift=GalleryRelic::Offset(EPart(I))*K + FVector(-8.*Pulse,0.,12.*Pulse);
		Section.Part->SetRelativeLocation(Shift);
		auto* Mat=Section.Material.Get();
		Mat->SetVectorParameterValue(TEXT("Pigment"),Dye);
		Mat->SetVectorParameterValue(TEXT("Inlay"),Inlay);
		Mat->SetVectorParameterValue(TEXT("Spark"),Spark);
		Mat->SetScalarParameterValue(TEXT("Clock"),float(State.Clock*(1.+Kit.Modules[GalleryRelic::Core]*.39)));
		Mat->SetScalarParameterValue(TEXT("Highlight"),float(Section.Shine));
	}
}

FVector FGalleryWorkshop::PartPoint(EPart Index) const
{
	return Mesh[Index].Part->GetComponentTransform().TransformPosition(GalleryRelic::Center(Index));
}

bool FGalleryWorkshop::ToDesign(FVector P,FVector2D& Point) const
{
	if (XR) return XR->Project(P,Point);
	const FVector Local=Look.UnrotateVector(P-Eye);
	if (Local.X<2.) return false;
	Point=FVector2D(960.+Focal*Local.Y/Local.X,540.-Focal*Local.Z/Local.X);
	return true;
}

FVector2D FGalleryWorkshop::Pixel(double X,double Y) const
{
	const double K=GalleryLayout::Fit(App.S.Viewport);
	return {App.S.Viewport.X*.5+(X-960.)*K,App.S.Viewport.Y*.5+(Y-540.)*K};
}

int32 FGalleryWorkshop::Pick(const FVector& Cursor) const
{
	const double K=GalleryLayout::Fit(App.S.Viewport);
	if (K<=0. || Cursor.X<0. || Cursor.Y<0. || Cursor.X>=App.S.Viewport.X || Cursor.Y>=App.S.Viewport.Y) return INDEX_NONE;
	const double U=(Cursor.X-App.S.Viewport.X*.5)/K;
	const double V=(Cursor.Y-App.S.Viewport.Y*.5)/K;
	if (!State.bPhoto && (U>370. || V<-344. || V>331.)) return INDEX_NONE;
	const FVector Ray=Look.RotateVector({Focal,U,-V}).GetSafeNormal();
	double Distance=3000.;
	return PickRay(Eye,Ray,Distance);
}

int32 FGalleryWorkshop::PickRay(FVector Origin,FVector Ray,double& Distance) const
{
	int32 First=INDEX_NONE;
	for (int32 I=0; I<GalleryRelic::PartCount; ++I)
	{
		FDreamSpatialHit Hit;
		FDreamSpatialAnchor Where;
		if (Mesh[I].Part.IsValid() && Mesh[I].Picker.IsValid() &&
			Mesh[I].Picker->Trace(Mesh[I].Part.Get(),Origin,Ray,Distance,Where,Hit))
		{
			First=I;
			Distance=Hit.Distance;
		}
	}
	return First;
}

void FGalleryWorkshop::Release()
{
	CloseProfile();
	if (XR) {XR->Release(); XR.Reset();}
	if (Zones.IsValid()) Zones->DestroyComponent();
	for (auto& Section : Mesh) Section.Picker.Reset();
	Solver.Reset();
	if (Rig.IsValid()) Rig->Destroy();
	if (App.S.Camera.IsValid())
	{
		App.S.Camera->SetActorTransform(LastView);
		App.S.Camera->GetCameraComponent()->SetFieldOfView(LastFov);
	}
	State.bPhoto=false;
}
