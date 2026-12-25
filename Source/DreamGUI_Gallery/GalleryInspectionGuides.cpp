#include "GalleryInspection.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Extensions/DreamWorldGuide.h"
#include "Math/RotationMatrix.h"

namespace GalleryMarks
{
	const FColor White(242,247,255,175), Thin(218,234,248,101), Gold(253,190,73);
	using E = FGalleryStudioScene;
	constexpr int32 Group[] = { E::Bonnet,E::DoorR,E::FrontR,E::Wing };

	int32 Type(int32 Part)
	{
		if (Part==E::Bonnet) return 0;
		if (Part==E::DoorR || Part==E::DoorL) return 1;
		if (Part>=E::FrontL && Part<=E::RearR) return 2;
		if (Part==E::Wing) return 3;
		return 4;
	}

	UDreamWorldBatch* Draw(UDreamWidget* Parent,const FDreamWorldGuide& Lines)
	{
		auto* B=Parent->CreateNewVisual<UDreamWorldBatch>();
		B->SetRaycastTarget(false);
		RegisterDreamWidgetHierarchy(Parent);
		B->SetItems(Lines.GetItems());
		return B;
	}
}

void FGalleryInspection::BuildGuides()
{
	using namespace GalleryMarks;
	using Align=GalleryInk::HAlign;
	// The dial and dimensions lie in the ground plane. Turn the whole canvas,
	// keeping the per-tick update independent of the number of segments.
	auto* Ground=Plane(Dial,TEXT("TurntableSurvey"),728,728);
	if (!Ground) { App.S.Failure(TEXT("No ground dial")); return; }
	FDreamWorldGuide Track;
	Track.Arc({},273.,0.,360.,.45,White,184);
	Track.Arc({},284.,0.,360.,.61,Thin,128,.57);
	Track.Ticks({},285.,8.5,0.,360.,.68,White,120,5);
	for (double Side : {-1.,1.})
	{
		const double Y=135.*Side;
		Track.Stroke({Y,-143},{Y,143},.68,White);
		for (double X : {-143.,143.})
		{
			Track.Stroke({96.*Side,X},{(146.*Side),X},.62,White);
			Track.Arc({Y,X},1.65,0.,360.,1.4,Gold,10);
			Track.Stroke({Y,X},{Y+2.3,X-FMath::Sign(X)*7.},.58,Gold);
			Track.Stroke({Y,X},{Y-2.3,X-FMath::Sign(X)*7.},.58,Gold);
		}
		Track.Arc({},267.,Side>0.?-10.:170.,20.,1.2,Gold,22);
	}
	for (int32 I=0; I<12; ++I)
	{
		const double A=I*UE_TWO_PI/12.;
		auto* Number=Text(364.+303.*FMath::Sin(A)-12.,364.+303.*FMath::Cos(A),24.,5.8f,
			FString::Printf(TEXT("%03d"),I*30),I%3==0?Gold:White,true,Align::Center,Ground);
		Number->GetWidget()->SetRenderTransformAngle(float(-I*30));
	}
	Draw(Ground,Track);

	for (int32 I=0; I<4; ++I)
	{
		auto* Face=Plane(Rims[I],TEXT("WheelDiameter"),112,112);
		if (!Face) { App.S.Failure(TEXT("No wheel mark")); return; }
		FDreamWorldGuide Size;
		Size.Arc({},39.,-23.,226.,.47,White,68);
		Size.Arc({},35.8,205.,128.,.59,Gold,30,.64);
		Size.Ticks({},39.,2.4,0.,180.,.52,White,18,3);
		Size.Stroke({-34.,-28.},{-34.,28.},.48,Thin);
		Box(31.,3.8,50.,10.,FColor(12,16,21,210),3.,Face);
		Text(31.,8.8,50.,6.6f,TEXT("700 mm"),Gold,true,Align::Center,Face);
		Draw(Face,Size);
	}
	auto* Angle=Plane(Hinge,TEXT("DoorPivot"),182,130);
	if (!Angle) { App.S.Failure(TEXT("No hinge guide")); return; }
	FDreamWorldGuide Sweep;
	Sweep.Arc({},64.,0.,44.,.8,Gold,28);
	Sweep.Ticks({},64.,6.,0.,44.,.54,White,11,11);
	Sweep.Stroke({0,0},{72,0},.5,White);
	Sweep.Stroke({0,0},{52.,50.2},.5,White);
	Sweep.Arc({},2.3,0.,360.,1.15,Gold,14);
	Box(141,38,29,15,FColor(11,15,21,205),4,Angle);
	HingeDegrees=Text(141,45.5,29,8.6f,TEXT("44°"),Gold,true,Align::Center,Angle);
	Draw(Angle,Sweep);

	auto* LinkSurface=Plane(Leaders,TEXT("ComponentLeaders"),1920,1080);
	if (!LinkSurface) { App.S.Failure(TEXT("No leader plane")); return; }
	Lines=Draw(LinkSurface,FDreamWorldGuide());
	const TCHAR* Names[]={L(TEXT("Bonnet"),TEXT("前盖")),L(TEXT("Door"),TEXT("车门")),
		L(TEXT("Wheel"),TEXT("车轮")),L(TEXT("Spoiler"),TEXT("尾翼"))};
	for (int32 I=0; I<4; ++I)
	{
		auto* Tag=Plane(Tags[I],TEXT("Callout"),188,60);
		if (!Tag) { App.S.Failure(TEXT("No part label")); return; }
		auto* Plate=Box(3,3,182,54,FColor(9,13,17,236),12,Tag);
		TagTarget[I]=Plate->GetWidget();
		App.Hit(Plate,[this,I]() { InspectPart(GalleryMarks::Group[I]); },false);
		Border(Plate,White,1.35f);
		Text(12,30,50,19,FString::Printf(TEXT("0%d"),I+1),Gold,true,Align::Center,Tag);
		TagName[I]=Text(61,30,112,22,Names[I],GalleryInk::Paper,true,Align::Left,Tag);
		RegisterDreamWidgetHierarchy(Tag);
	}
	auto* Spec=Plane(Detail,TEXT("PartSpecification"),540,100);
	if (!Spec) { App.S.Failure(TEXT("No part information")); return; }
	Box(0,0,540,100,FColor(10,14,18,235),16,Spec);
	Box(15,17,4,66,Gold,2,Spec);
	PartTitle=Text(36,31,487,24,TEXT(""),Gold,true,Align::Left,Spec);
	PartInfo=Text(36,71,487,19,TEXT(""),GalleryInk::Paper,false,Align::Left,Spec);
	RegisterDreamWidgetHierarchy(Spec);
}

void FGalleryInspection::UpdateGuides()
{
	using namespace GalleryMarks;
	const bool bParts=Car.bExplode && Car.Separation>.87;
	const bool bScale=Car.bGuides && Car.Separation<.045 && !Car.bExplode;
	const auto Chassis=Scene.PartPose(E::Chassis);
	const auto LocalEye=Chassis.InverseTransformPosition(Scene.Viewer);
	const double NearSide=LocalEye.Y>0.?1.:-1.;
	auto Orient=[&](FPanel& P,FVector Location,FVector Right,FVector Up)
	{
		FTransform Local(FRotationMatrix::MakeFromYZ(Right,Up).ToQuat(),Location);
		P.Mount->SetWorldTransform(Local*Chassis);
	};
	Dial.Root->SetShown(bScale);
	if (bScale) Orient(Dial,{0,0,1.8},FVector::RightVector,FVector::ForwardVector);
	const bool bSide=FMath::Abs(LocalEye.Y)>255.;
	for (int32 I=0; I<4; ++I)
	{
		const double Side=I%2?1.:-1.;
		const bool bSee=bScale && bSide && NearSide==Side;
		Rims[I].Root->SetShown(bSee);
		if (bSee) Orient(Rims[I],{I<2?-143.:143.,Side*104.,35.},{Side,0,0},FVector::UpVector);
	}
	const bool bAngle=bScale && bSide && !bOpen && Phase==0.;
	Hinge.Root->SetShown(bAngle);
	if (bAngle)
	{
		Orient(Hinge,{-94.,NearSide*114.,63.},{NearSide,0,0},FVector::UpVector);
		HingeDegrees->GetWidget()->SetRenderTransformAngle(0.f);
		// Reflect the arc when viewed from the opposite side, leaving its label upright.
		auto* Widget=HingeDegrees->GetWidget()->GetParent();
		Widget->SetRenderScale(FVector(1.,NearSide,1.));
		HingeDegrees->GetWidget()->SetRenderScale(FVector(1.,NearSide,1.));
	}
	for (auto& T : Tags) T.Root->SetShown(bParts);
	Leaders.Root->SetShown(bParts);
	Detail.Root->SetShown(bParts && Selected>=0);
	if (!bParts) return;
	const int32 Index=Type(Selected);
	const TCHAR* Titles[]={L(TEXT("01    /    Bonnet"),TEXT("01    /    前盖")),L(TEXT("02    /    Scissor doors"),TEXT("02    /    剪刀门")),
		L(TEXT("03    /    Wheels"),TEXT("03    /    车轮总成")),L(TEXT("04    /    Rear wing"),TEXT("04    /    后扰流翼")),
		L(TEXT("05    /    Body"),TEXT("05    /    车身"))};
	const TCHAR* Values[]={L(TEXT("115 cm panel   /   rear hinge"),TEXT("盖板长 115 cm    /    后缘铰链")),
		L(TEXT("Two hinges   /   44° lift"),TEXT("独立双侧铰链    /    上扬 44°")),
		L(TEXT("700 mm outer diameter   /   5 split spokes"),TEXT("轮胎外径 700 mm    /    五组双辐轮圈")),
		L(TEXT("154 cm span   /   two supports"),TEXT("翼展 154 cm    /    双支架")),
		L(TEXT("2860 mm wheelbase   /   fixed centre"),TEXT("轴距 2860 mm    /    固定基体"))};
	Write(PartTitle,Titles[Index]);
	Write(PartInfo,Values[Index]);
	ViewPanel(Detail,390.,330.,811.);
	ViewPanel(Leaders,412.,960.,540.);
	FDreamWorldGuide Connect;
	const bool bLeft=NearSide>0.;
	const FVector Pts[]={ Scene.PartPose(E::Bonnet).TransformPosition({-158,0,62}),
		Scene.PartPose(bLeft?E::DoorR:E::DoorL).TransformPosition({0,NearSide*88.,56.}),
		Scene.PartPose(bLeft?E::FrontR:E::FrontL).TransformPosition({-143.,NearSide*98.,35.}),
		Scene.PartPose(E::Wing).TransformPosition({200.,0.,91.}) };
	const double Focal=Scene.bTracked?1160.:2200.;
	for (int32 I=0; I<4; ++I)
	{
		const FVector Q=Scene.Facing.UnrotateVector(Pts[I]-Scene.Viewer);
		if (Q.X<=1.) { Tags[I].Root->SetShown(false); continue; }
		const FVector2D P(Q.Y*Focal/Q.X,Q.Z*Focal/Q.X);
		const double X=I==0?-601.:I==1?616.:I==2?-658.:349.;
		const double Y=I==0?292.:I==1?51.:I==2?-116.:351.;
		ViewPanel(Tags[I],395.,960.+X,540.-Y);
		const FVector2D End(X+(X<P.X?91.:-91.),Y);
		const FVector2D Elbow(End.X+(X<P.X?34.:-34.),Y);
		const FColor C=Index==I?Gold:White;
		Connect.Stroke(P,Elbow,1.55,C);
		Connect.Stroke(Elbow,End,1.55,C);
		Connect.Arc(P,6.,0.,360.,2.25,C,15);
		CastChecked<UDreamRectBlock>(TagTarget[I]->GetVisual())->SetBorderColor(C);
	}
	if (Lines->GetBatchStats().ItemCount!=Connect.GetItems().Num()) Lines->ClearItems();
	Lines->SetItems(Connect.GetItems());
}
