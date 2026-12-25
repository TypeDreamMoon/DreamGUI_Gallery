#include "GalleryInspection.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Controls/DreamRingMenu.h"
#include "Controls/DreamRingReveal.h"
#include "Core/Components/DreamCanvas.h"
#include "Extensions/DreamWorldGuide.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/UIButton.h"

void FGalleryInspection::OpenAt(const FContact& Hit)
{
	if (!Wheel || Car.bExplode || Car.Separation>.02 || Car.bWave) return;
	Contact=Hit;
	bOpen=true;
	bSelecting=false;
	Phase=0.;
	PhasePick=INDEX_NONE;
	Car.bSpin=false;
	Car.TargetAngle=Car.Angle;
	Wheel->SetSelectedIndexWithoutNotify(INDEX_NONE);
	Wheel->SetHighlightedIndex(INDEX_NONE);
	Radial.Root->SetShown(true);
	Radial.Root->SetRaycastable(EDreamWidgetRaycastableType::Disabled);
	Wheel->Open();
	UpdateWheel(0.);
	UE_LOG(LogTemp,Display,TEXT("LAB OPEN part=%d local=%s"),Hit.Part,*Hit.Hit.LocalPoint.ToString());
}

void FGalleryInspection::Dismiss(int32 Paint)
{
	if (!bOpen) return;
	bOpen=false;
	bSelecting=Paint>=0 && Paint<UE_ARRAY_COUNT(GalleryStudio::Finishes);
	PhasePick=bSelecting?Paint:INDEX_NONE;
	Radial.Root->SetRaycastable(EDreamWidgetRaycastableType::Disabled);
	Wheel->SetHighlightedIndex(INDEX_NONE);
	// The last pointer may be released just before the first animation tick.
	Phase=FMath::Max(Phase,.001);
}

void FGalleryInspection::SelectColor(int32 Color)
{
	if (!bOpen || Phase<.999 || Color<0 || Color>=UE_ARRAY_COUNT(GalleryStudio::Finishes)) return;
	Dismiss(Color);
}

bool FGalleryInspection::BuildWheel()
{
	using namespace GalleryInk;
	auto* WheelLayer=Plane(Radial,TEXT("SurfaceWheel"),334,334);
	if (!WheelLayer) return false;
	Radial.Root->GetComponent<UDreamCanvas>()->SetSortOrder(200);
	auto* Pad=Dot(167,167,146,FColor(4,7,11,160),WheelLayer);
	Border(Pad,FColor(251,247,226,166),1.8f);
	RegisterDreamWidgetHierarchy(WheelLayer);
	Wheel=CreateDreamWidget<UDreamRingMenu>(App.S.Owner.GetWorld(),UDreamRingMenu::StaticClass(),WheelLayer);
	if (!Wheel) return false;
	Wheel->SetStyleSource(EDreamUIStyleSource::Inline);
	auto Style=Wheel->Style;
	Style.InnerRadius=50.f;
	Style.OuterRadius=132.f;
	Style.HighlightGrowth=12.f;
	Style.ItemGapAngle=2.9f;
	Style.StartAngle=-22.5f;
	Style.WedgeHovered=Paper;
	Style.TransitionDuration=0.f;
	Style.BackdropColor=FColor::Transparent;
	Style.HubColor=FColor::Transparent;
	Style.OpenDuration=0.f;
	Wheel->SetStyle(Style);
	Wheel->SetHubFollowsHighlight(false);
	Wheel->SetShowLabels(false);
	Wheel->SetHubText(FText::GetEmpty());
	Wheel->SetHitArea(EDreamRingHitArea::Ring);
	TArray<FDreamRingMenuItem> Entries;
	for (const auto& Finish : GalleryStudio::Finishes)
	{
		auto& Item=Entries.AddDefaulted_GetRef();
		Item.bOverrideColor=true;
		Item.Color=Finish.Color;
		Item.Tag=FName(Finish.English);
	}
	Wheel->SetItems(Entries);
	Wheel->SetAnchoredPosition(FVector2D::ZeroVector);
	for (int32 I=0; I<Entries.Num(); ++I)
	{
		auto* W=Wheel->GetWedgeWidget(I);
		if (!W || !W->GetVisual()) return false;
		if (auto* Button=W->GetComponent<UUIButton>()) Button->SetTransitionTarget(nullptr);
	}
	// A queued event from a retired view cannot select in its replacement.
	const TWeakPtr<FGalleryShowcase> Weak=App.AsShared();
	const uint32 Epoch=App.Epoch;
	Wheel->GetOnItemActivatedEvent().AddLambda([Weak,Epoch](int32 Slot,FName)
	{
		if (auto View=Weak.Pin(); View && View->Epoch==Epoch && View->Inspection)
			View->Inspection->SelectColor(Slot);
	});
	auto* Centre=Dot(167,167,47,Night,WheelLayer);
	App.Hit(Centre,[this]() { Dismiss(); },false);
	Hub=Centre->GetWidget();
	HubColor=Dot(47,29,9,Car.PaintColor(),Hub);
	WheelName=Text(1,60,92,16,TEXT(""),Paper,true,HAlign::Center,Hub);
	RegisterDreamWidgetHierarchy(Hub);
	Wheel->Close();
	Radial.Root->SetShown(false);
	return true;
}

void FGalleryInspection::UpdateWheel(double Delta)
{
	if ((!bOpen && Phase<=0.) || !Wheel) return;
	const auto& Hit=Contact.Hit;
	const FVector Target=Scene.PartPose(Contact.Part).TransformPosition(Hit.LocalPoint);
	FTransform Facing;
	const bool bVisible=FDreamWorldGuide::FacePoint(Scene.Viewer,Scene.Facing,Target,Scene.bTracked?1280.:2200.,114.,Facing);
	if (!bVisible) { Dismiss(); Radial.Root->SetShown(false); }
	else Radial.Mount->SetWorldTransform(Facing);

	const double Previous=Phase;
	Phase=FMath::Clamp(Phase+(bOpen?Delta/.284:-Delta/.264),0.,1.);
	if (bOpen && Previous<1. && Phase>=1.) Radial.Root->SetRaycastable(EDreamWidgetRaycastableType::Inherit);
	const int32 Highlight=bOpen?Wheel->GetHighlightedIndex():PhasePick;
	const int32 HighlightColor=Highlight!=INDEX_NONE?Highlight:Car.Color;
	const FColor Paint=HighlightColor==INDEX_NONE?Car.PaintColor():GalleryStudio::Finishes[HighlightColor].Color;
	if (Phase!=Previous || Previous==0.)
	{
		FDreamRingReveal::Apply(*Wheel,float(Phase),FMath::Max(0,PhasePick),.50f);
		Hub->SetRenderOpacity(float(FMath::Clamp(Phase*3.,0.,1.)));
		Radial.Root->SetRenderOpacity(float(FMath::Clamp(Phase*1.7,0.,1.)));
	}
	for (int32 I=0; I<UE_ARRAY_COUNT(GalleryStudio::Finishes); ++I)
	{
		auto* W=Wheel->GetWedgeWidget(I);
		FColor Tone=GalleryStudio::Finishes[I].Color;
		if (Highlight==I && bOpen) Tone=GalleryInk::Mix(Tone,FColor::White,.15);
		W->GetVisual()->SetColor(Tone);
	}
	HubColor->SetBodyColor(Paint);
	if (Highlight==INDEX_NONE) Write(WheelName,L(TEXT("Cancel"),TEXT("取消")));
	else
	{
		const auto& Item=GalleryStudio::Finishes[Highlight];
		Write(WheelName,L(Item.English,Item.Chinese));
	}
	if (!bOpen && Phase<=0.)
	{
		Wheel->Close();
		Radial.Root->SetShown(false);
		if (bSelecting)
		{
			Car.BeginWave(PhasePick,Hit.LocalPoint);
			UE_LOG(LogTemp,Display,TEXT("LAB PAINT item=%d point=%s"),PhasePick,*Hit.LocalPoint.ToString());
		}
		bSelecting=false;
		PhasePick=INDEX_NONE;
	}
}
