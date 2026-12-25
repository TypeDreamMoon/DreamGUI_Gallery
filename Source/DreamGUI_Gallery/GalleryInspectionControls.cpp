#include "GalleryInspection.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"
#include "Extensions/DreamWorldGuide.h"

namespace GalleryLabPalette
{
	const FColor Amber(255,192,77), Milk(243,243,238), Pewter(178,187,195);
	const FColor Plate(23,25,28,237), Hairline(159,170,182,102);
}

void FGalleryInspection::BuildControls()
{
	using namespace GalleryLabPalette;
	using A=GalleryInk::HAlign;
	if (!Scene.bTracked)
	{
		auto* Home=Box(46,42,158,59,Plate,29);
		App.Hit(Home,[this]() { App.Go(EGalleryPage::Home); });
		Text(46,71,158,21,L(TEXT("<   Gallery"),TEXT("<   展厅")),Milk,true,A::Center);
		Text(231,70,342,30,TEXT("A U R A    G T"),Milk,true);
		Box(511,52,1,37,Hairline);
		Text(538,71,366,18,L(TEXT("INTERACTIVE LAB"),TEXT("交互实验室")),Amber,true);
		App.Button(1232,42,201,59,L(TEXT("Showroom"),TEXT("切换到展台")),[this]()
		{
			Car.SwitchMode();
			App.bRebuild=true;
		},Plate,Amber,21);
		App.Button(1445,42,119,59,L(TEXT("Reset"),TEXT("复位")),[this](){App.ResetPage();},Plate,Milk,20);
		App.Button(1576,42,119,59,L(TEXT("Hide UI"),TEXT("净屏")),[this]() {Car.bPhoto=true; App.bRebuild=true;},Plate,Milk,20);
		auto* Language=App.Button(1707,42,164,59,L(TEXT("简体中文"),TEXT("English")),[this]()
		{
			App.bChinese=!App.bChinese;
			App.bRebuild=true;
		},Plate,Milk,20);
		if (!bChinese && HanFont.IsValid()) Language->SetFont(HanFont.Get());
		if (App.bInspect)
		{
			Box(54,1003,1812,60,Plate,14);
			App.InfoLeft=Text(75,1034,857,20,TEXT(""),Milk);
			App.InfoRight=Text(946,1034,893,20,TEXT(""),Amber,true,A::Right);
		}
	}
	auto* Right=Plane(ActionBoard,TEXT("InspectionDials"),340,706);
	auto* Bottom=Plane(ToolBoard,TEXT("InspectionRail"),1840,142);
	if (!Right || !Bottom) { App.S.Failure(TEXT("Inspection controls unavailable")); return; }
	const FVector2D Centers[]={{240.,114.},{215.,339.},{139.,558.}};
	const TCHAR* Titles[]={L(TEXT("LIGHTS"),TEXT("车灯")),L(TEXT("DOORS"),TEXT("车门")),L(TEXT("ASSEMBLY"),TEXT("零件拆展"))};
	FDreamWorldGuide Trim;
	for (int32 I=0; I<3; ++I)
	{
		const double X=Centers[I].X,Y=Centers[I].Y;
		const FVector2D C(X-170.,353.-Y);
		Trim.Arc(C,68.,36.,211.,1.6,Milk,58);
		Trim.Arc(C,68.,259.,105.,1.3,Hairline,24);
		Trim.Ticks(C,71.,6.,-16.,82.,1.85,Amber,12,4);
		Trim.Arc(C,73.,159.,33.,3.,Amber,12);
		auto* Disc=Dot(X,Y,59,Plate,Right);
		Actions[I]=Disc->GetWidget();
		Edges[I]=Disc;
		Border(Disc,Hairline,1.5f);
		App.Hit(Disc,[this,I]()
		{
			Dismiss();
			if (I==0) Car.bLights=!Car.bLights;
			else if (I==1)
			{
				Car.bExplode=false;
				Car.bDoors=!Car.bDoors;
			}
			else ToggleExplosion();
		});
		ActionState[I]=Text(X-58,Y,116,25,TEXT(""),Amber,true,A::Center,Right);
		Box(X-61,Y+78,122,36,FColor(11,15,19,216),14,Right);
		ActionNames[I]=Text(X-61,Y+96,122,19,Titles[I],Milk,true,A::Center,Right);
	}
	auto* Marks=Right->CreateNewVisual<UDreamWorldBatch>();
	Marks->SetRaycastTarget(false);
	RegisterDreamWidgetHierarchy(Right);
	Marks->SetItems(Trim.GetItems());

	// Leave the entire body free of rectangular menus. The rail is another
	// real world plane and never participates in picking a vehicle surface.
	Box(549,10,742,45,FColor(10,15,22,206),19,Bottom);
	Box(0,69,1840,1,Hairline,0,Bottom);
	Box(0,78,571,60,FColor(15,19,24,219),13,Bottom);
	PaintSample=Dot(24,105,14,Car.PaintColor(),Bottom);
	Border(PaintSample,Milk,1.2f);
	PaintValue=Text(54,105,333,20,TEXT(""),Milk,true,A::Left,Bottom);
	CameraAngle=Text(371,105,184,18,TEXT(""),Pewter,false,A::Left,Bottom);
	Caption=Text(554,33,732,21,TEXT(""),Milk,true,A::Center,Bottom);
	auto Button=[&](double X,double Width,const TCHAR* Label,TFunction<void()> Action)
	{
		auto* Target=Box(X,78,Width,60,FColor(24,27,30,235),13,Bottom);
		App.Hit(Target,MoveTemp(Action));
		return Text(X+4,108,Width-8,20,Label,Milk,true,A::Center,Bottom);
	};
	Annotation=Button(657,168,TEXT(""),[this](){Car.bGuides=!Car.bGuides;});
	SpinLabel=Button(839,180,TEXT(""),[this](){Car.bSpin=!Car.bSpin; Dismiss();});
	Button(1033,77,TEXT("-"),[this](){ Car.TargetRange+=87.; });
	Button(1124,77,TEXT("+"),[this](){ Car.TargetRange-=87.; });
	Button(1265,148,L(TEXT("Finish"),TEXT("切换漆面")),[this](){ Car.bSatin=!Car.bSatin; });
	if (!Scene.bTracked)
	{
		Button(1427,160,L(TEXT("Inspect   D"),TEXT("查看组件")),[this]() { App.bInspect=!App.bInspect; App.bRebuild=true; });
		PhotoLabel=Button(1601,236,TEXT(""),[this]() { App.SaveStudioPhoto(); });
	}
	else
	{
		Button(1427,175,L(TEXT("Reset"),TEXT("复位")),[this](){ App.ResetPage(); });
		Button(1615,219,L(TEXT("简体中文"),TEXT("English")),[this]() { App.bChinese=!App.bChinese; App.bRebuild=true; });
	}
	RegisterDreamWidgetHierarchy(Bottom);
}

void FGalleryInspection::UpdateControls()
{
	using namespace GalleryLabPalette;
	ViewPanel(ActionBoard,362.,1697.,533.);
	ViewPanel(ToolBoard,330.,960.,App.bInspect?897.:976.);
	const bool On[]={Car.bLights,Car.bDoors,Car.bExplode};
	for (int32 I=0; I<3; ++I)
	{
		Edges[I]->SetBorderColor(On[I]?Amber:Hairline);
		ActionState[I]->SetColor(On[I]?Amber:Milk);
	}
	Write(ActionState[0],Car.bLights?L(TEXT("ON"),TEXT("亮")):L(TEXT("OFF"),TEXT("灭")));
	Write(ActionState[1],Car.bDoors?L(TEXT("OPEN"),TEXT("已开")):L(TEXT("SHUT"),TEXT("已关")));
	Write(ActionState[2],Car.bExplode?L(TEXT("JOIN"),TEXT("合拢")):L(TEXT("SPLIT"),TEXT("拆解")));
	Write(Annotation,Car.bGuides?L(TEXT("Marks on"),TEXT("标注已开")):L(TEXT("Marks off"),TEXT("标注已关")));
	Write(SpinLabel,Car.bSpin?L(TEXT("Stop spin"),TEXT("暂停环绕")):L(TEXT("Auto turn"),TEXT("自动环绕")));
	if (PhotoLabel)
		Write(PhotoLabel,App.Age<Scene.NoticeUntil ? (Scene.bSaved?L(TEXT("Photo saved"),TEXT("照片已保存")):
			L(TEXT("Save failed"),TEXT("保存失败"))) : L(TEXT("Save photo   P"),TEXT("保存照片  P")));
	const FColor Paint=Car.PaintColor();
	PaintSample->SetBodyColor(Paint);
	FString Name=TEXT("#")+Paint.ToHex().Left(6);
	if (Car.Color!=INDEX_NONE)
	{
		const auto& Match=GalleryStudio::Finishes[Car.Color];
		Name=L(Match.English,Match.Chinese);
	}
	Write(PaintValue,Name+(Car.bSatin?L(TEXT("   /   Satin"),TEXT("   /   哑光")):L(TEXT("   /   Gloss"),TEXT("   /   亮面"))));
	Write(CameraAngle,FString::Printf(TEXT("%03d°    /    %d%%"),(FMath::RoundToInt(Car.Angle)%360+360)%360,FMath::RoundToInt(88400./Car.Range)));
	if (bOpen || bSelecting)
		Write(Caption,L(TEXT("Pick a colour    /    Select the centre to cancel"),TEXT("选择扇区换漆    /    点中心取消")));
	else if (Car.bExplode)
		Write(Caption,L(TEXT("Select a part or label for details"),TEXT("点选零件或标签查看参数")));
	else if (Car.bWave)
		Write(Caption,L(TEXT("Applying paint from the picked point"),TEXT("车漆扩散中")));
	else if (App.Age<NoticeEnd) Write(Caption,Notice);
	else if (Scene.bTracked) Write(Caption,L(TEXT("Aim and squeeze to paint    /    Stick to turn"),TEXT("瞄准车身按扳机换漆    /    摇杆旋转")));
	else Write(Caption,L(TEXT("Body to paint   /   Wheel for rims   /   Drag to orbit"),TEXT("点车身换漆    /    点车轮换轮毂    /    拖动环绕")));
}
