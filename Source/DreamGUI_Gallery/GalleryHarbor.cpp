#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Core/Components/DreamCanvas.h"
#include "DreamUIBPLibrary.h"
#include "Event/DreamPointerEventData.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"

void FGalleryShowcase::HarborInput(double Delta)
{
	if (!Harbor || !S.Player.IsValid() || !S.Input.IsValid()) return;
	auto Down=[&](const FKey& K) { return S.Player->WasInputKeyJustPressed(K); };
	auto Hold=[&](const FKey& K) { return S.Player->IsInputKeyDown(K) ? 1. : 0.; };
	if (Down(EKeys::N)) Bay.bNight=!Bay.bNight;
	if (Down(EKeys::SpaceBar)) Bay.bOrbit=!Bay.bOrbit;
	if (Down(EKeys::One)) Bay.bLamp=!Bay.bLamp;
	if (Down(EKeys::Two)) Bay.bWind=!Bay.bWind;
	if (Down(EKeys::Three)) Bay.bSailing=!Bay.bSailing;
	if (Down(EKeys::MouseScrollUp) || Down(EKeys::Add)) Bay.TargetRange-=120.;
	if (Down(EKeys::MouseScrollDown) || Down(EKeys::Subtract)) Bay.TargetRange+=120.;
	const double Yaw=Hold(EKeys::Right)-Hold(EKeys::Left)+S.Player->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
	const double Tilt=Hold(EKeys::Up)-Hold(EKeys::Down)+S.Player->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	if (FMath::Abs(Yaw)+FMath::Abs(Tilt)>.12)
	{
		Bay.bOrbit=false;
		Bay.Bearing+=Yaw*Delta*55.;
		Bay.Elevation+=Tilt*Delta*33.;
	}

	// An empty patch of water is our drag surface. A full-screen hit target
	// would intercept rays intended for the 3D labels. Capture just one pointer.
	auto& Id=Harbor->Drag;
	const auto* Held=Id==INDEX_NONE ? nullptr : S.Input->FindPointerEventData(Id);
	if (!Held || !Held->bNowIsTriggerPressed) Id=INDEX_NONE;
	for (const auto& Pair : S.Input->GetPointerEventDataMap())
	{
		const auto* E=Pair.Value.Get();
		if (!E || !E->bNowIsTriggerPressed || E->PressWidget || (Id!=INDEX_NONE && Pair.Key!=Id)) continue;
		const FVector2D P=PointerPosition(E);
		if (Id==INDEX_NONE)
		{
			Id=Pair.Key;
			Harbor->Previous=P;
		}
		const FVector2D Diff=P-Harbor->Previous;
		Harbor->Previous=P;
		if (Diff.SizeSquared()>.01)
		{
			Bay.bOrbit=false;
			Bay.Bearing+=Diff.X*.169;
			Bay.Elevation+=Diff.Y*.096;
		}
		break;
	}
}

void FGalleryShowcase::HarborBay()
{
	using namespace GalleryInk;
	Harbor=MakeShared<FGalleryHarborScene>(S,Bay);
	if (!Harbor->Build())
	{
		Harbor->Release();
		Harbor.Reset();
		S.Failure(TEXT("Beacon Bay could not load the scene or its materials"));
		return;
	}
	const FColor Panel(12,25,43,224), Glass(13,28,45,202);
	auto Photo=[this]() { Bay.bPhoto=!Bay.bPhoto; bRebuild=true; };
	Animate.Add([this](double Delta) { HarborInput(Delta); Harbor->Step(Delta); });
	if (Bay.bPhoto)
	{
		// In photo mode the simulation and camera stay live. A tap on a small
		// invisible corner restores controls on a device without a keyboard.
		Hit(Box(0,0,260,151,FColor::Transparent),Photo,false);
		return;
	}

	auto* Back=Box(55,43,401,77,Panel,23);
	Hit(Back,[this]() { Go(EGalleryPage::Home); });
	Line(99,69,86,82,4,Mint);
	Line(86,82,99,95,4,Mint);
	Text(119,82,102,23,L(TEXT("Gallery"),TEXT("展厅")),Mint,true);
	Box(218,62,1.5,39,Alpha(Paper,75));
	Text(240,82,60,22,TEXT("07"),Sand,true);
	Text(284,82,164,28,Title(Page),Paper,true);
	auto* Mode=Button(1216,43,169,71,TEXT(""),[this]() { Bay.bNight=!Bay.bNight; },Panel,Sand);
	Button(1397,43,147,71,L(TEXT("Photo   H"),TEXT("净屏   H")),Photo,Panel);
	Button(1556,43,129,71,L(TEXT("Reset"),TEXT("复位")),[this]() { ResetPage(); },Panel);
	auto* Language=Button(1697,43,168,71,L(TEXT("简体中文"),TEXT("English")),[this]()
	{
		bChinese=!bChinese;
		bRebuild=true;
	},Panel);
	if (!bChinese && HanFont.IsValid()) Language->SetFont(HanFont.Get());

	const double BarY=bInspect ? 886. : 961.;
	auto* Orbit=Button(55,BarY,220,73,TEXT(""),[this]() { Bay.bOrbit=!Bay.bOrbit; },Panel,Mint);
	Box(286,BarY,240,73,Glass,14);
	Button(286,BarY,66,73,TEXT("-"),[this]() { Bay.TargetRange+=173.; },Panel,Paper,32);
	Button(460,BarY,66,73,TEXT("+"),[this]() { Bay.TargetRange-=173.; },Panel,Paper,32);
	auto* Distance=Text(351,BarY+36,110,22,TEXT(""),Paper,true,HAlign::Center);
	Box(600,BarY+7,720,60,Glass,20);
	Text(610,BarY+37,700,21,L(TEXT("Drag to orbit    /    Scroll to zoom    /    Click a marker"),
		TEXT("拖动环视      /      滚轮缩放      /      点选场景里的标签")),Paper,true,HAlign::Center);
	Button(1626,BarY,239,73,bInspect?L(TEXT("Close inspector"),TEXT("关闭检查器")):L(TEXT("Inspect   D"),TEXT("查看组件   D")),
		[this]() { bInspect=!bInspect; bRebuild=true; },Panel,bInspect?Mint:Paper);
	if (bInspect)
	{
		Box(52,982,1816,78,Panel,15);
		Footer();
	}
	Animate.Add([this, Mode, Orbit, Distance](double)
	{
		Write(Mode,Bay.bNight ? L(TEXT("Daylight"),TEXT("切至白天")):L(TEXT("Nightfall"),TEXT("切至夜晚")));
		Write(Orbit,Bay.bOrbit ? L(TEXT("Stop orbit"),TEXT("停止环绕")):L(TEXT("Auto orbit"),TEXT("自动环绕")));
		Write(Distance,FString::Printf(TEXT("%d%%"),FMath::RoundToInt(166000./Bay.Range)));
	});

	struct FTag { const TCHAR* Title; const TCHAR* On; const TCHAR* Off; FColor Theme; };
	const FTag Labels[] = {
		{L(TEXT("Light"),TEXT("灯塔")),L(TEXT("Turn off"),TEXT("关灯")),L(TEXT("Turn on"),TEXT("开灯")),Sand},
		{L(TEXT("Mill"),TEXT("风车")),L(TEXT("Stop"),TEXT("暂停")),L(TEXT("Start"),TEXT("启动")),Mint},
		{L(TEXT("Sailboat"),TEXT("帆船")),L(TEXT("Anchor"),TEXT("停船")),L(TEXT("Sail"),TEXT("启航")),Peach}
	};
	TFunction<void()> Actions[] = {
		[this]() { Bay.bLamp=!Bay.bLamp; },
		[this]() { Bay.bWind=!Bay.bWind; },
		[this]() { Bay.bSailing=!Bay.bSailing; }
	};
	for (int32 I=0; I<3; ++I)
	{
		const auto Tag=Labels[I];
		auto& Mark=Harbor->Pins[I];
		auto* Base=UDreamUIBPLibrary::ConstructWidget(S.Owner.GetWorld(),FString::Printf(TEXT("HarborPin%d"),I),nullptr);
		if (!Base) { S.Failure(TEXT("Missing harbor marker")); return; }
		Mark.Root.Reset(Base);
		Base->SetSizeDelta({668,164});
		auto* Canvas=Base->AddComponent<UDreamCanvas>();
		Canvas->SetRenderMode(EDreamRenderMode::WorldSpace_DreamUI);
		Canvas->SetBlendDepth(0.f);
		if (!UDreamUIBPLibrary::AttachWidgetToSceneComponent(Base,Mark.Anchor.Get()))
		{
			S.Failure(TEXT("Could not anchor harbor marker"));
			return;
		}
		// ConstructWidget already registered the world root. Register only the new subtree.
		auto* Content=Node(0,0,668,164,Base);
		const int32 Sign=I==0 ? -1 : 1;
		auto* Plate=Box(334+Sign*208-108,48,216,68,Panel,20,Content);
		Mark.Button=Plate->GetWidget();
		Border(Plate,Alpha(Tag.Theme,205),1.6f);
		Hit(Plate,Actions[I]);
		auto* PinDot=Dot(334,82,14,Panel,Content);
		Border(PinDot,Paper,2.5);
		auto* Head=Dot(334,82,6,Tag.Theme,Content);
		Hit(Dot(334,82,36,FColor::Transparent,Content),Actions[I],false);
		Line(334+Sign*14,82,334+Sign*100,82,2.6f,Paper,Content);
		auto* Pulse=Ring(334,82,21,2,Tag.Theme,Content)->GetWidget();
		Text(12,34,94,23,Tag.Title,Paper,true,HAlign::Center,Mark.Button);
		Box(109,18,1.25,32,Alpha(Paper,77),0,Mark.Button);
		auto* Command=Text(114,34,97,21,TEXT(""),Tag.Theme,true,HAlign::Center,Mark.Button);
		RegisterDreamWidgetHierarchy(Content);
		Animate.Add([this,I,Tag,Sign,Head,Pulse,Command](double)
		{
			auto& Pin=Harbor->Pins[I];
			const FVector Spot=Harbor->Target(I);
			FVector2D Pixel;
			double Unit=0.;
			const bool bDraw=Harbor->ViewPoint(Spot,Pixel,Unit) && Pixel.Y>=154. && Pixel.Y<=(bInspect?836.:911.)
				&& Pixel.X>=27. && Pixel.X<=1893. && Pixel.X+Sign*320.>=12. && Pixel.X+Sign*320.<=1908.
				&& !Harbor->Occluded(I,Spot);
			Pin.bVisible=bDraw;
			Pin.Root->SetVisibility(bDraw?EDreamWidgetVisibility::Visible:EDreamWidgetVisibility::Hidden);
			if (!bDraw) return;
			// Advance along the camera ray far enough to clear the housing. This keeps
			// the pin centred on the same 3D part even at an oblique viewing angle.
			const double Near=1.-FMath::Min(.34,92./(Unit*Harbor->Focal));
			Pin.Anchor->SetWorldTransform(FTransform(Harbor->View,Harbor->Eye+(Spot-Harbor->Eye)*Near,FVector(Unit*Near)));
			const bool bOn=I==0 ? Bay.bLamp : I==1 ? Bay.bWind : Bay.bSailing;
			Write(Command,bOn?Tag.On:Tag.Off);
			Head->SetBodyColor(bOn?Tag.Theme:Muted);
			Scale(Pulse,1.+.157*FMath::Sin(Bay.Time*3.+I));
		});
	}
}
