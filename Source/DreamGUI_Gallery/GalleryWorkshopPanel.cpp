#include "GalleryWorkshop.h"
#include "GalleryWorkshopXR.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "Extensions/DreamWorldBatch.h"

namespace WorkshopArt
{
	const FColor Snow(238,247,249), Sea(115,243,216), Ink(8,21,32), Muted(154,177,195), Brass(247,193,99);
	const FColor Plate(13,26,41,243), Rule(48,69,89), Chip(27,45,63), Dark(10,21,36);
	const TCHAR* ToneNames[][2]={
		{TEXT("Moonstone"),TEXT("月白")},{TEXT("Obsidian"),TEXT("黑曜")},{TEXT("Verdigris"),TEXT("松石")},
		{TEXT("Solar flare"),TEXT("赤霞")},{TEXT("Iris"),TEXT("鸢尾")},{TEXT("Sunrise"),TEXT("日冕")}
	};
}

FColor FGalleryWorkshop::Tint(int32 I)
{
	const FColor T[]={{218,238,252},{58,72,96},{43,207,169},{233,73,63},{151,118,241},{248,169,47}};
	return T[FMath::Clamp(I,0,5)];
}

FColor FGalleryWorkshop::Glow(int32 I)
{
	const FColor T[]={{54,238,252},{255,123,63},{209,255,127},{255,180,64},{250,94,233},{123,192,255}};
	return T[FMath::Clamp(I,0,5)];
}

const TCHAR* FGalleryWorkshop::SlotTitle(int32 Index) const
{
	const TCHAR* T[]={L(TEXT("Body"),TEXT("本体")), L(TEXT("Crystal"),TEXT("晶核")),L(TEXT("Wings"),TEXT("前翼")),
		L(TEXT("Crest"),TEXT("尾鳍")),L(TEXT("Grip"),TEXT("握柄"))};
	return T[FMath::Clamp(Index,0,4)];
}

const TCHAR* FGalleryWorkshop::PartTitle(int32 Slot,int32 Variant) const
{
	const TCHAR* T[][3]={
		{TEXT("Vesper"),TEXT("Vesper"),TEXT("Vesper")},
		{L(TEXT("Polar star"),TEXT("北辰")),L(TEXT("Solstice"),TEXT("至日")),L(TEXT("Triad"),TEXT("三星"))},
		{L(TEXT("Kestrel"),TEXT("红隼")),L(TEXT("Crosswind"),TEXT("纵风")),L(TEXT("Crescent"),TEXT("弦月"))},
		{L(TEXT("Swift"),TEXT("雨燕")),L(TEXT("Zenith"),TEXT("天顶")),L(TEXT("Twin plume"),TEXT("双翎"))},
		{L(TEXT("Flow"),TEXT("流线")),L(TEXT("Facet"),TEXT("棱面")),L(TEXT("Orbit"),TEXT("星环"))}
	};
	return T[FMath::Clamp(Slot,0,4)][FMath::Clamp(Variant,0,2)];
}

int32 FGalleryWorkshop::Rating(const FGalleryKit& Kit,int32 Axis)
{
	// In-game style ratings describe this fictional artifact. They have no physical units.
	constexpr int32 Traits[4][3][3]={
		{{16,9,12},{9,18,8},{15,12,19}},
		{{16,15,8},{19,7,12},{10,14,18}},
		{{11,17,12},{16,8,17},{17,14,7}},
		{{14,9,15},{9,18,14},{16,15,10}}
	};
	int32 Value=15;
	for (int32 I=0; I<4; ++I) Value+=Traits[I][Kit.Modules[I+1]][Axis];
	return Value;
}

void FGalleryWorkshop::Icon(double X,double Y,int32 Design,double K,FColor Color,UDreamWidget* Parent)
{
	const auto Stroke=[&](double A,double B,double C,double D,float T=2.4f)
	{
		Line(X+K*A,Y+K*B,X+K*C,Y+K*D,float(T*K),Color,Parent);
	};
	if (State.Slot==1)
	{
		const double Width=Design==0?17.:11.;
		const double H=Design==0?11.:17.;
		for (double Side : {-1.,1.})
		{
			Stroke(0,-H,Width*Side,0);
			Stroke(Width*Side,0,0,H);
		}
		if (Design==1) Stroke(0,-14,0,14,1.6f);
		if (Design==2) for (double S : {-1.,1.}) Stroke(11*S,13,18*S,-7);
		Dot(X,Y,K*3.,Color,Parent);
	}
	else if (State.Slot==2)
	{
		for (double S : {-1.,1.})
		{
			Stroke(-16,1*S,-4,10*S);
			Stroke(-4,S*10,16,Design==2?S*3:16*S);
			Stroke(-14,0,11,0,1.5f);
			if (Design==1) Stroke(2,S*4,15,S*9,2.f);
		}
	}
	else if (State.Slot==3)
	{
		Stroke(-17,-12,-2,8);
		Stroke(-17,-12,16,-3);
		Stroke(-2,8,16,-3);
		if (Design==1) Stroke(-14,-16,-7,-6);
		if (Design==2) Stroke(-12,0,-3,15);
	}
	else
	{
		Stroke(-14,-15,11,-15);
		Stroke(-10,-14,-15,11);
		Stroke(11,-14,4,14);
		Stroke(-15,11,4,14);
		if (Design==1) for (int32 I=-2; I<=1; ++I) Stroke(-8,5*I,1,5*I+4,1.f);
		if (Design==2) Ring(X+K*11,Y,K*10,2.3f,Color,Parent);
	}
}

void FGalleryWorkshop::CreateControls()
{
	using namespace WorkshopArt;
	using Align=GalleryInk::HAlign;
	Controls=Node(0,0,1920,1080);
	Controls->SetDisplayName(TEXT("Workshop"));
	auto* Layer=Controls;
	auto Button=[&](const TCHAR* Id,double X,double Y,double W,double H,const FString& Title,TFunction<void()> Click,
		FColor Bg,FColor Fg,float Font=21.f)
	{
		auto* Face=Box(X,Y,W,H,Bg,12,Layer);
		App.Hit(Face,MoveTemp(Click));
		Face->GetWidget()->SetDisplayName(Id);
		auto* Label=Text(X+5,Y+H*.5,W-10,Font,Title,Fg,true,Align::Center,Layer);
		Label->GetWidget()->SetDisplayName(FString(Id)+TEXT(".Caption"));
		return Label;
	};
	if (XR)
		Button(TEXT("Recenter"),57,32,168,63,L(TEXT("Recenter  B"),TEXT("居中   B")),[this](){XR->bRecenter=true;},Chip,Snow);
	else
		Button(TEXT("Home"),57,32,168,63,L(TEXT("<   Gallery"),TEXT("<    展厅")), [this]() {App.Go(EGalleryPage::Home);},Chip,Snow);
	Text(256,62,424,21,L(TEXT("09    /    WEAPON WORKSHOP"),TEXT("09    /    武器改装工坊")),Sea,true,Align::Left,Layer);
	if (XR)
		Button(TEXT("RotateLeft"),548,32,152,63,L(TEXT("Turn left"),TEXT("左旋")),[this](){State.Angle-=18.;},Chip,Snow);
	else
		Button(TEXT("CleanView"),548,32,152,63,L(TEXT("Hide UI  H"),TEXT("净屏  H")),[this](){SetPhotoMode(true);},Chip,Snow);
	LabelSwitch=Button(TEXT("Labels"),712,32,196,63,TEXT(""),[this](){State.bNames=!State.bNames; bRepaint=true;},Chip,Snow);
	ProfileButton=Button(TEXT("Profiler"),920,32,213,63,TEXT(""),[this](){ToggleProfile();},Chip,Sea);
	if (XR)
		Button(TEXT("RotateRight"),1146,32,158,63,L(TEXT("Turn right"),TEXT("右旋")),[this](){State.Angle+=18.;},Chip,Snow);
	else
		Button(TEXT("Inspect"),1146,32,158,63,L(TEXT("Inspect  D"),TEXT("检查器  D")),[this](){ App.bInspect=!App.bInspect; App.bRebuild=true; },Chip,Snow);
	Button(TEXT("Reset"),1317,32,144,63,XR?L(TEXT("Reset"),TEXT("复位")):L(TEXT("Reset  R"),TEXT("复位  R")),[this](){App.ResetPage();},Chip,Snow);
	if (XR)
		Button(TEXT("NextFinish"),1474,32,193,63,L(TEXT("Next finish"),TEXT("下一种配色")),[this](){SetFinish((State.Current().Finish+1)%6);},Chip,Snow);
	else
		Button(TEXT("Photo"),1474,32,193,63,L(TEXT("Photo   P"),TEXT("保存照片  P")),[this](){RequestPhoto();},Chip,Snow);
	auto* Language=Button(TEXT("Language"),1680,32,182,63,L(TEXT("简体中文"),TEXT("English")),[this](){App.bChinese=!App.bChinese; App.bRebuild=true;},Chip,Snow);
	if (!bChinese && HanFont.IsValid()) Language->SetFont(HanFont.Get());
	Box(58,120,1804,1,Rule,0,Layer);
	Text(65,182,475,49,L(TEXT("VESPER"),TEXT("暮星")),Snow,true,Align::Left,Layer);
	Text(bChinese?197:351,190,522,19,L(TEXT("ARC SERIES   /   09"),TEXT("V E S P E R     /     星轨系列")),Brass,true,Align::Left,Layer);
	Caption=Text(715,180,567,22,TEXT(""),Muted,false,Align::Right,Layer);
	Caption->GetWidget()->SetDisplayName(TEXT("Caption"));
	// Long caption area has no ray target. Orient and pick through the open centre.
	auto* Rim=Box(1330,144,532,833,Plate,22,Layer);
	Border(Rim,Rule,1.6f);
	Layer=Rim->GetWidget();
	Layer->SetDisplayName(TEXT("Parts"));
	for (int32 I=0; I<4; ++I)
	{
		const double X=23.+I*123.;
		SlotTabs[I]=Box(X,22,117,63,Chip,10,Layer);
		SlotTabs[I]->GetWidget()->SetDisplayName(FString(TEXT("Slot."))+Key(I+1).ToString());
		App.Hit(SlotTabs[I],[this,I](){ Select(I+1); },false);
		SlotLabels[I]=Text(X,53,117,22,SlotTitle(I+1),Snow,true,Align::Center,Layer);
		SlotLabels[I]->GetWidget()->SetDisplayName(FString(TEXT("Label."))+Key(I+1).ToString());
	}
	PartName=Text(31,133,358,36,TEXT(""),Snow,true,Align::Left,Layer);
	PartName->GetWidget()->SetDisplayName(TEXT("PartName"));
	Active=Text(352,133,149,17,TEXT(""),Sea,true,Align::Right,Layer);
	Active->GetWidget()->SetDisplayName(TEXT("Active"));
	for (int32 I=0; I<3; ++I)
	{
		const double Y=173.+I*77.;
		auto* Entry=Box(27,Y,478,66,Chip,12,Layer);
		App.Hit(Entry,[this,I](){SetModule(I);},false);
		Options[I]=Entry;
		Options[I]->GetWidget()->SetDisplayName(FString::Printf(TEXT("Options.%d"),I+1));
		Border(Entry,Rule,1.6f);
		OptionNames[I]=Text(97,Y+33,243,24,TEXT(""),Snow,true,Align::Left,Layer);
		OptionNames[I]->GetWidget()->SetDisplayName(FString::Printf(TEXT("OptionNames.%d"),I+1));
		OptionStates[I]=Text(335,Y+33,147,18,TEXT(""),Muted,true,Align::Right,Layer);
		OptionStates[I]->GetWidget()->SetDisplayName(FString::Printf(TEXT("OptionStates.%d"),I+1));
	}
	Box(28,419,476,1,Rule,0,Layer);
	Text(30,455,310,21,L(TEXT("Design ratings"),TEXT("外观评分")),Muted,true,Align::Left,Layer);
	PartInfo=Text(240,455,261,17,TEXT(""),Brass,true,Align::Right,Layer);
	PartInfo->GetWidget()->SetDisplayName(TEXT("PartInfo"));
	const TCHAR* Labels[]={L(TEXT("Glow"),TEXT("辉光")),L(TEXT("Flow"),TEXT("流线")),L(TEXT("Detail"),TEXT("细节"))};
	for (int32 I=0; I<3; ++I)
	{
		const double Y=503.+I*41.;
		Text(30,Y,111,20,Labels[I],Snow,false,Align::Left,Layer);
		Box(136,Y-4,239,8,Rule,4,Layer);
		Bars[I]=Box(136,Y-4,165,8,I==0?Sea:I==1?GalleryInk::Sky:Brass,4,Layer)->GetWidget();
		Bars[I]->SetDisplayName(FString::Printf(TEXT("Bars.%d"),I+1));
		Dots[I]=Box(145,Y-8,3,16,Snow,1,Layer)->GetWidget();
		Dots[I]->SetDisplayName(FString::Printf(TEXT("Dots.%d"),I+1));
		Readings[I]=Text(377,Y,124,19,TEXT(""),Snow,true,Align::Right,Layer);
		Readings[I]->GetWidget()->SetDisplayName(FString::Printf(TEXT("Readings.%d"),I+1));
	}
	Box(28,621,476,1,Rule,0,Layer);
	Text(30,658,204,21,L(TEXT("Finish"),TEXT("外观配色")),Muted,true,Align::Left,Layer);
	Hue=Text(232,658,269,21,TEXT(""),Snow,true,Align::Right,Layer);
	Hue->GetWidget()->SetDisplayName(TEXT("Hue"));
	for(int32 I=0; I<6; ++I)
	{
		const double X=59.+I*82.5;
		auto* Color=Dot(X,726,29,Tint(I),Layer);
		Color->GetWidget()->SetDisplayName(FString(TEXT("Finish."))+ToneNames[I][0]);
		Ramp(Color,GalleryInk::Mix(Tint(I),Snow,.29),GalleryInk::Mix(Tint(I),Ink,.29),134);
		App.Hit(Color,[this,I](){ SetFinish(I); },false);
		Palette[I]=Ring(X,726,34,3,Rule,Layer);
	}
	Name=Text(27,790,478,18,TEXT(""),Muted,true,Align::Center,Layer);
	Name->GetWidget()->SetDisplayName(TEXT("Name"));
	Layer=Controls;
	Box(59,851,1246,1,Rule,0,Layer);
	Turn=Button(TEXT("AutoOrbit"),60,879,189,73,TEXT(""),[this](){State.bTurn=!State.bTurn; bRepaint=true;},Chip,Snow);
	Explode=Button(TEXT("Explode"),261,879,175,73,TEXT(""),[this](){ToggleExploded();},Chip,Brass);
	Button(TEXT("ZoomOut"),449,879,75,73,TEXT("-"),[this](){State.TargetZoom-=.135;},Chip,Snow,28);
	ZoomLabel=Text(528,915,102,22,TEXT(""),Snow,true,Align::Center,Layer);
	ZoomLabel->GetWidget()->SetDisplayName(TEXT("ZoomLabel"));
	Button(TEXT("ZoomIn"),634,879,75,73,TEXT("+"),[this](){State.TargetZoom+=.135;},Chip,Snow,27);
	Save=Button(TEXT("Pin"),755,879,244,73,L(TEXT("Pin loadout"),TEXT("保存对比方案")),[this](){Pin();},Chip,Snow);
	Compare=Button(TEXT("Compare"),1012,879,290,73,TEXT(""),[this](){ToggleCompare();},Sea,Ink);
	Box(59,994,1804,1,Rule,0,Layer);
	if (XR)
	{
		Text(60,1033,900,20,L(TEXT("Aim and squeeze to equip   /   Hold a label for choices"),TEXT("瞄准零件按扳机选中   /   按住标签快速换装")),Muted,false,Align::Left,Layer);
		Text(989,1033,868,20,L(TEXT("Stick   Rotate      A   Explode      B   Recenter"),TEXT("右摇杆   旋转      A   拆展      B   居中")),Muted,false,Align::Right,Layer);
	}
	else if (App.bInspect)
	{
		App.InfoLeft=Text(62,1034,836,21,TEXT(""),Snow,false,Align::Left,Layer);
		App.InfoRight=Text(937,1034,915,21,TEXT(""),Sea,true,Align::Right,Layer);
	}
	else
	{
		Text(60,1033,900,20,L(TEXT("Select a part   /   Drag to orbit   /   Scroll to zoom"),TEXT("点选部件    /    拖动旋转    /    滚轮缩放")),Muted,false,Align::Left,Layer);
		Text(989,1033,868,20,L(TEXT("E   Explode      T   Labels      H   Hide UI      G   Gallery"),TEXT("E  拆展     T  标注     H  净屏     G  展厅")),Muted,false,Align::Right,Layer);
	}
	// All variants have their own outline. Toggle the four small sets without
	// rebuilding the tree while dragging or when opening the profiler.
	for (int32 J=0; J<4; ++J)
	{
		const int32 Before=State.Slot;
		State.Slot=J+1;
		for(int32 I=0; I<3; ++I)
		{
			auto* Graphic=Node(37,178+77.*I,57,57,Rim->GetWidget());
			Icons[J][I]=Graphic;
			Graphic->SetDisplayName(FString::Printf(TEXT("Icon.%s.%d"),*Key(J+1).ToString(),I+1));
			Icon(28.,28.,I,1.,Sea,Graphic);
		}
		State.Slot=Before;
	}
	// A blank corner remains available to restore a keyboard-less preview.
	auto* ReturnZone=Box(0,0,283,160,FColor::Transparent);
	App.Hit(ReturnZone,[this](){SetPhotoMode(false);},false);
	ReturnTap=ReturnZone->GetWidget();
	ReturnTap->SetShown(false);
}

void FGalleryWorkshop::UpdateInterface()
{
	using namespace WorkshopArt;
	Write(ZoomLabel,FString::Printf(TEXT("%d%%"),FMath::RoundToInt(State.Zoom*100.)));
	Write(Caption,State.Clock<Until ? Message : State.bPreview ? L(TEXT("Pinned configuration"),TEXT("正在查看保存的方案")) :
		!State.bNames ? L(TEXT("Tap a part to select it"),TEXT("点击模型部件切换选中项")) :
		State.bExploded ? L(TEXT("Tap a label to select a part"),TEXT("点击标签切换部件")) :
		L(TEXT("Hold a label for quick swaps"),TEXT("长按标签快速换装")));
	if (!bRepaint) return;
	bRepaint=false;
	const auto& Kit=State.Current();
	if (XR) Write(LabelSwitch,State.bNames?L(TEXT("Hide labels"),TEXT("隐藏标注")):L(TEXT("Show labels"),TEXT("显示标注")));
	else Write(LabelSwitch,State.bNames?L(TEXT("Hide labels  T"),TEXT("隐藏标注  T")):L(TEXT("Show labels  T"),TEXT("显示标注  T")));
	Write(Turn,State.bTurn?L(TEXT("Pause spin"),TEXT("暂停旋转")):L(TEXT("Auto spin"),TEXT("自动旋转")));
	Write(Explode,State.bExploded?L(TEXT("Assemble"),TEXT("重新组合")):XR?L(TEXT("Explode  A"),TEXT("拆展  A")):L(TEXT("Explode   E"),TEXT("拆展   E")));
	Write(Compare,State.bPreview?L(TEXT("Back to current"),TEXT("返回当前方案")):
		XR?(State.bSaved?L(TEXT("View pinned"),TEXT("查看对比方案")):L(TEXT("Compare"),TEXT("对比方案"))):
		State.bSaved?L(TEXT("View pinned  B"),TEXT("查看对比方案  B")):L(TEXT("Compare   B"),TEXT("对比方案  B")));
	Write(Save,State.bPreview?L(TEXT("Apply pinned"),TEXT("采用此方案")):
		State.bSaved?L(TEXT("Update pin"),TEXT("更新对比方案")):L(TEXT("Pin loadout"),TEXT("保存对比方案")));
	Write(PartName,PartTitle(State.Slot,Kit.Modules[State.Slot]));
	Write(Active,State.bPreview?L(TEXT("PINNED"),TEXT("对比方案")):L(TEXT("EQUIPPED"),TEXT("当前装备")));
	Write(PartInfo,State.bSaved?L(TEXT("vs. pinned"),TEXT("与保存方案对比")):L(TEXT("STYLE   /   100"),TEXT("评分   /   100")));
	for (int32 I=0; I<4; ++I)
	{
		const bool bActive=I+1==State.Slot;
		SlotTabs[I]->SetBodyColor(bActive?Sea:Chip);
		SlotLabels[I]->SetColor(bActive?Ink:Snow);
		for(int32 J=0; J<3; ++J) Icons[I][J]->SetShown(bActive);
	}
	for (int32 I=0; I<3; ++I)
	{
		const bool bOn=I==Kit.Modules[State.Slot];
		Options[I]->SetBodyColor(bOn?FColor(21,62,69):Chip);
		Options[I]->SetBorderColor(bOn?Sea:Rule);
		Write(OptionNames[I],PartTitle(State.Slot,I));
		Write(OptionStates[I],bOn ? L(TEXT("Fitted"),TEXT("已装备")): L(TEXT("Choose  >"),TEXT("换装  >")));
		OptionStates[I]->SetColor(bOn?Sea:Muted);
		const int32 Level=Rating(Kit,I);
		const int32 Old=Rating(State.Saved,I);
		Bars[I]->SetSizeDelta({2.39*Level,8.});
		Place(Bars[I],136,499.+41.*I);
		Dots[I]->SetShown(State.bSaved);
		Move(Dots[I],136.+2.39*Old,503.+41.*I);
		Write(Readings[I],State.bSaved?FString::Printf(TEXT("%d   %+d"),Level,Level-Old):FString::FromInt(Level));
	}
	for (int32 I=0; I<6; ++I) Palette[I]->SetBorderColor(Kit.Finish==I?Sea:Rule);
	Write(Hue,ToneNames[Kit.Finish][bChinese?1:0]);
	Write(Name,FString::Printf(TEXT("VSP  /  %d %d %d %d   /   %02d"),Kit.Modules[1]+1,Kit.Modules[2]+1,Kit.Modules[3]+1,Kit.Modules[4]+1,Kit.Finish+1));
}
