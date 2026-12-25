#include "GalleryInspection.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Core/Components/DreamCanvas.h"
#include "DreamUIBPLibrary.h"
#include "DreamXRPointerComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"

FGalleryInspection::FGalleryInspection(FGalleryShowcase& InApp,FGalleryStudioScene& InScene)
	: FGalleryDrawing(InApp),App(InApp),Scene(InScene),Car(InScene.State)
{
}

UDreamWidget* FGalleryInspection::Plane(FPanel& Panel,const TCHAR* Name,double W,double H)
{
	auto* Anchor=NewObject<USceneComponent>(Scene.Rig.Get(),NAME_None,RF_Transient);
	Anchor->SetupAttachment(Scene.Rig->GetRootComponent());
	Anchor->RegisterComponent();
	Panel.Mount=Anchor;
	Planes.Add(&Panel);
	auto* Base=UDreamUIBPLibrary::ConstructWidget(App.S.Owner.GetWorld(),Name,nullptr);
	if (!Base) return nullptr;
	Panel.Root.Reset(Base);
	Base->SetSizeDelta({W,H});
	auto* Canvas=Base->AddComponent<UDreamCanvas>();
	Canvas->SetRenderMode(EDreamRenderMode::WorldSpace_DreamUI);
	Canvas->SetBlendDepth(0.f);
	if (!UDreamUIBPLibrary::AttachWidgetToSceneComponent(Base,Anchor)) return nullptr;
	return Node(0,0,W,H,Base);
}

bool FGalleryInspection::Build()
{
	if (!Scene.BuildPickers()) return false;
	if (Car.bPhoto)
	{
		App.Hit(Box(0,0,276,164,FColor::Transparent),[this]()
		{
			if (Scene.SaveFrame<0) { Car.bPhoto=false; App.bRebuild=true; }
		},false);
		return true;
	}
	BuildControls();
	BuildGuides();
	if (!BuildWheel()) return false;
	if (Scene.bTracked || App.bLabTest) SetupXR();
	return App.S.Error.IsEmpty();
}

void FGalleryInspection::Release()
{
	for (auto& Pointer : Pointers)
	{
		if (!Pointer.IsValid()) continue;
		Pointer->CancelPointer();
		Pointer->DestroyComponent();
	}
	if (AimOverride.IsValid()) AimOverride->DestroyComponent();
	for (auto& DotMesh : PointerDots) if (DotMesh.IsValid()) DotMesh->DestroyComponent();
	for (auto* Panel : Planes)
	{
		if (IsValid(Panel->Root.Get()) && Panel->Root->HasRegistered()) Panel->Root->DestroyWidget();
		Panel->Root.Reset();
		if (Panel->Mount.IsValid()) Panel->Mount->DestroyComponent();
	}
	Planes.Reset();
}

void FGalleryInspection::Collect(TArray<UDreamWidget*>& Out) const
{
	for (const FPanel* Panel : Planes)
	{
		if (!Panel->Root.IsValid()) continue;
		TArray<UDreamWidget*> Branch;
		UDreamWidget::CollectChildrenWidgets(Panel->Root.Get(),Branch,true);
		Out.Append(Branch);
	}
}

void FGalleryInspection::ViewPanel(FPanel& Panel,double Depth,double X,double Y)
{
	const double K=Depth/(Scene.bTracked?1160.:2200.);
	const FVector Offset(Depth,(X-960.)*K,(540.-Y)*K);
	Panel.Mount->SetWorldTransform(FTransform(Scene.Facing,Scene.Viewer+Scene.Facing.RotateVector(Offset),FVector(K)));
}

void FGalleryInspection::Update(double Delta)
{
	if (Car.bPhoto) return;
	if (Scene.bTracked || App.bLabTest) UpdateXR();
	UpdateGuides();
	UpdateWheel(Delta);
	UpdateControls();
}

void FGalleryInspection::ToggleExplosion()
{
	Dismiss();
	Car.bSpin=false;
	Car.bExplode=!Car.bExplode;
	Car.bDoors=false;
	Selected=Car.bExplode?int32(FGalleryStudioScene::Bonnet):INDEX_NONE;
	NoticeEnd=0.;
}

void FGalleryInspection::InspectPart(int32 Part)
{
	Selected=Part;
	NoticeEnd=0.;
	Dismiss();
}

void FGalleryInspection::Message(const FString& Text,double Duration)
{
	Notice=Text;
	NoticeEnd=App.Age+Duration;
}

void FGalleryInspection::SurfaceTap(FVector Origin,FVector Direction)
{
	if (bOpen || Phase>0.) { Dismiss(); return; }
	FContact Hit;
	if (!Scene.Trace(Origin,Direction,Hit)) { Selected=INDEX_NONE; return; }
	if (Car.bExplode)
	{
		InspectPart(Hit.Part);
		return;
	}
	if (Hit.Part>=FGalleryStudioScene::FrontL && Hit.Part<=FGalleryStudioScene::RearR)
	{
		Car.bBronze=!Car.bBronze;
		Message(Car.bBronze?L(TEXT("Bronze wheels"),TEXT("已切换古铜轮毂")):L(TEXT("Silver wheels"),TEXT("已切换银色轮毂")));
		return;
	}
	if (Hit.IsPaint())
	{
		OpenAt(Hit);
		return;
	}
	Message(L(TEXT("Choose a painted surface"),TEXT("请点选有车漆的表面")));
}

void FGalleryInspection::BeginPointer(FVector2D Pixel)
{
	DownPixel=Pixel;
	bDrag=false;
}

void FGalleryInspection::MovePointer(FVector2D Pixel)
{
	if ((Pixel-DownPixel).SizeSquared()>9.*9.)
	{
		if (!bDrag) Dismiss();
		bDrag=true;
	}
}

void FGalleryInspection::EndPointer(bool bCommit)
{
	if (!bCommit || bDrag || Car.bPhoto || !App.S.Player.IsValid()) return;
	const double K=GalleryLayout::Fit(App.S.Viewport);
	const double X=App.S.Viewport.X*.5+(DownPixel.X-960.)*K;
	const double Y=App.S.Viewport.Y*.5+(DownPixel.Y-540.)*K;
	FVector Origin,Direction;
	if (App.S.Player->DeprojectScreenPositionToWorld(float(X),float(Y),Origin,Direction))
		SurfaceTap(Origin,Direction);
}
