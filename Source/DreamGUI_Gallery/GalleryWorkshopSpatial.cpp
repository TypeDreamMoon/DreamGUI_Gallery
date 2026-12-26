#include "GalleryWorkshop.h"
#include "GalleryWorkshopXR.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Core/Components/DreamCanvas.h"
#include "Extensions/DreamSpatialAnchor.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "Extensions/DreamSpatialCallouts.h"
#include "Extensions/DreamWorldBatch.h"
#include "GameFramework/PlayerController.h"

namespace WorkshopMarks
{
	const FColor Mint(123,242,218), Plate(18,39,59), Brass(254,197,107);
	const FVector2D Offsets[]={{0.,0.},{74.,-169.},{126.,-134.},{-103.,-124.},{-127.,108.}};
}

FName FGalleryWorkshop::Key(int32 Index)
{
	static const FName Keys[]={TEXT("Housing"),TEXT("Prism"),TEXT("Wings"),TEXT("Crest"),TEXT("Loop")};
	return (Index>=0 && Index<UE_ARRAY_COUNT(Keys))?Keys[Index]:NAME_None;
}

bool FGalleryWorkshop::Build()
{
	if (!Geometry()) return false;
	if (App.S.bWorkshopXR)
	{
		XR=MakeShared<FGalleryWorkshopXR>(*this);
		if (!XR->Build()) return false;
		// ConstructWidget returned an already registered world root. Register only its new subtree.
		Root=Node(0,0,1920,1080,XR->Console.Get());
		UpdateGeometry(0.);
	}
	Solver.Reset(NewObject<UDreamSpatialCalloutSolver>(Rig.Get(),NAME_None,RF_Transient));
	auto* Layer=Node(0,0,1920,1080);
	CalloutRoot=Layer;
	CalloutRoot->SetDisplayName(TEXT("WorkshopGuides"));
	Strokes=Layer->CreateNewVisual<UDreamWorldBatch>();
	Strokes->SetRaycastTarget(false);
	auto* Ports=NewObject<UDreamSpatialInteractionComponent>(Rig.Get(),NAME_None,RF_Transient);
	Zones=Ports;
	Ports->SetupAttachment(Rig->GetRootComponent());
	Ports->TargetComponent=Rig->GetRootComponent();
	Ports->LabelFont=bChinese?HanFont.Get():StrongFont.Get();
	Ports->ContextCloseLabel=FText::FromString(L(TEXT("Close"),TEXT("关闭")));
	const TWeakPtr<FGalleryShowcase> Weak=App.AsShared();
	const uint32 Token=App.Epoch;
	for (int32 I=1; I<GalleryRelic::PartCount; ++I)
	{
		auto& Zone=Ports->Zones.AddDefaulted_GetRef();
		Zone.Id=Key(I);
		Zone.Label=FText::FromString(FString::Printf(TEXT("0%d   %s"),I,SlotTitle(I)));
		Zone.Size=FVector2D(172.,50.);
		Zone.Color=FLinearColor::FromSRGBColor(WorkshopMarks::Plate);
		Zone.Anchor.LocalPosition=Rig->GetActorTransform().InverseTransformPosition(PartPoint(EPart(I)));
		Zone.Anchor.Scale3D=FVector(.15);
		for (int32 J=0; J<3; ++J)
		{
			auto& Choice=Zone.ContextActions.AddDefaulted_GetRef();
			Choice.Id=FName(*FString::Printf(TEXT("Item%d"),J));
			Choice.Label=FText::FromString(PartTitle(I,J));
			Choice.Color=FLinearColor::FromSRGBColor(FColor(29,55,78));
		}
	}
	Ports->OnZoneActivatedNative.AddLambda([Weak,Token](FName Id)
	{
		auto View=Weak.Pin();
		if (!View || View->Epoch!=Token || !View->Workshop) return;
		for (int32 I=1; I<GalleryRelic::PartCount; ++I)
			if (Id==Key(I)) View->Workshop->Select(I);
	});
	Ports->OnContextActionNative.AddLambda([Weak,Token](FName Id,const FDreamSpatialAction& Action)
	{
		auto View=Weak.Pin();
		if (!View || View->Epoch!=Token || !View->Workshop) return;
		for (int32 I=1; I<GalleryRelic::PartCount; ++I)
		{
			if (Id!=Key(I)) continue;
			View->Workshop->Select(I);
			for (int32 J=0; J<3; ++J)
				if (Action.Id==FName(*FString::Printf(TEXT("Item%d"),J))) View->Workshop->SetModule(J);
		}
	});
	Ports->RegisterComponent();
	Ports->RefreshZones();
	for (int32 I=1; I<GalleryRelic::PartCount; ++I)
	{
		auto* Label=Ports->GetZoneWidget(Key(I));
		if (!Label) return false;
		Label->SetDisplayName(FString(TEXT("Zone."))+Key(I).ToString());
	}
	CreateControls();
	CreateProfilePanel();
	if (XR) RegisterDreamWidgetHierarchy(Root);
	return true;
}

UDreamWidget* FGalleryWorkshop::Action(EPart Index) const
{
	return Zones.IsValid()?Zones->GetZoneWidget(Key(Index)):nullptr;
}

void FGalleryWorkshop::Collect(TArray<UDreamWidget*>& Out) const
{
	if (!Zones.IsValid()) return;
	for (int32 I=1; I<GalleryRelic::PartCount; ++I)
	{
		TArray<UDreamWidget*> Widgets;
		if (auto* Host=Action(EPart(I))) UDreamWidget::CollectChildrenWidgets(Host,Widgets,true);
		Out.Append(Widgets);
	}
}

void FGalleryWorkshop::UpdateCallouts(double Delta)
{
	using namespace WorkshopMarks;
	if (!Zones.IsValid() || !Solver.IsValid()) return;
	const bool bVisible=State.bNames && !State.bPhoto;
	Zones->SetZonesVisible(bVisible);
	CalloutRoot->SetShown(bVisible);
	if (!bVisible) { ShownLabels=0; return; }
	const double K=FMath::SmoothStep(0.,1.,State.Spread);
	const auto ModelToWorld=Pivot->GetComponentTransform();
	const double Side=ModelToWorld.InverseTransformPosition(Eye).X<0.?1.:-1.;
	TArray<FDreamSpatialCallout> Input;
	FDreamSpatialCalloutSettings Rules;
	Rules.SafeRect=FBox2D(FVector2D(69,226),FVector2D(1298,830));
	Rules.Padding=13.f;
	Rules.Response=12.f;
	Rules.OccludedOpacity=.57f;
	Rules.Reserved.Add(FBox2D(FVector2D(69,226),FVector2D(324,273)));
	if (bOwnProfiler) Rules.Reserved.Add(FBox2D(FVector2D(62,650),FVector2D(624,832)));
	for (int32 I=1; I<GalleryRelic::PartCount; ++I)
	{
		FVector2D P;
		const auto Point=PartPoint(EPart(I));
		if (!ToDesign(Point,P)) continue;
		FDreamSpatialCallout& C=Input.AddDefaulted_GetRef();
		C.Id=I;
		C.Priority=State.Slot==I?50:5-I;
		C.Anchor=P;
		C.Size=Zones->Zones[I-1].Size;
		C.PreferredOffset=FVector2D(Side*Offsets[I].X,Offsets[I].Y*(1.-K*.39));
		C.Distance=float(FVector::Dist(Point,Eye));
		// Keep obscured targets reachable, while communicating the missing line
		// of sight with dashed leaders. Mesh snapshots also serve tap selection.
		double Range=C.Distance+3.;
		const int32 First=PickRay(Eye,(Point-Eye).GetSafeNormal(),Range);
		C.bOccluded=First!=INDEX_NONE && First!=I && I!=State.Slot;
	}
	const auto Positions=Solver->Solve(Input,Rules,float(Delta));
	ShownLabels=Positions.Num();
	FDreamWorldGuide Guide(10);
	bool bPlaced[GalleryRelic::PartCount]={};
	const double Depth=XR?FGalleryWorkshopXR::Depth:199.;
	const double Units=Depth/Focal;
	for (const auto& P : Positions)
	{
		if (P.Id<1 || P.Id>=GalleryRelic::PartCount) continue;
		bPlaced[P.Id]=true;
		auto& Zone=Zones->Zones[P.Id-1];
		const FVector Offset(Depth,(P.Center.X-960.)*Units,(540.-P.Center.Y)*Units);
		const FVector At=XR?Offset:Eye+Look.RotateVector(Offset);
		// The flyout occupies 220 design units plus a gap beyond the label.
		Zone.bContextOnLeft=P.Center.X+Zone.Size.X*.5+232.>Rules.SafeRect.Max.X;
		Zone.Anchor.LocalPosition=At;
		Zone.Anchor.LocalRotation=XR?FRotator::ZeroRotator:Look;
		Zone.Anchor.Scale3D=FVector(Units);
		const bool bCurrent=State.Slot==P.Id;
		if (auto* W=Action(EPart(P.Id)))
		{
			W->SetShown(true);
			W->SetRenderOpacity(P.Opacity);
			const auto Value=FLinearColor::FromSRGBColor(bCurrent?Mint:Plate);
			if (!Zone.Color.Equals(Value)) Zones->SetZoneAppearance(Zone.Id,Zone.Label,Value);
		}
		const FColor LineTint=bCurrent?Mint:FColor(162,216,233,200);
		P.AppendLeader(Guide,bCurrent?2.5:1.75,LineTint,{960.,540.},true);
		const FVector2D Target(P.Anchor.X-960.,540.-P.Anchor.Y);
		Guide.Arc(Target,bCurrent?11.:7.,0.,360.,2.,LineTint,20);
		if (bCurrent)
			Guide.Arc(Target,15.+2.5*FMath::Sin(State.Clock*4.),0.,360.,1.2,GalleryInk::Alpha(Mint,125),28);
		Guide.Stroke(Target-FVector2D(2,0),Target+FVector2D(2,0),4.,bCurrent?Brass:Mint);
	}
	for (int32 I=1; I<GalleryRelic::PartCount; ++I)
		if (!bPlaced[I]) if (auto* W=Action(EPart(I))) W->SetShown(false);
	if (Strokes->GetBatchStats().ItemCount>Guide.GetItems().Num()) Strokes->ClearItems();
	Strokes->SetItems(Guide.GetItems());
}
