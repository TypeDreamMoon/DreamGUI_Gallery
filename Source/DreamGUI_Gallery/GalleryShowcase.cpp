#include "GalleryShowcase.h"
#include "GallerySession.h"
#include "GalleryInspection.h"

#include "Controls/DreamTextInput.h"
#include "Engine/Engine.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "Misc/Parse.h"
#include "SceneView.h"
#include "SceneViewExtension.h"

namespace
{
	// The benchmark intentionally runs with AA disabled. Use FXAA only on the
	// model views, leaving the project and the user's console settings intact.
	class FGallerySceneEdges final : public FWorldSceneViewExtension
	{
		TWeakPtr<FGalleryShowcase> Gallery;
	public:
		FGallerySceneEdges(const FAutoRegister& Register, UWorld* World, TWeakPtr<FGalleryShowcase> View)
			: FWorldSceneViewExtension(Register, World), Gallery(View) {}
		virtual void SetupView(FSceneViewFamily& Family, FSceneView& View) override
		{
			const auto Owner=Gallery.Pin();
			if (!Owner || Owner->SceneSmoothing.Get()!=this || View.bIsSceneCapture || View.bIsPlanarReflection) return;
			if (Family.EngineShowFlags.AntiAliasing && Family.EngineShowFlags.PostProcessing &&
				View.AntiAliasingMethod==AAM_None && View.GetFeatureLevel()>=ERHIFeatureLevel::SM5)
				View.AntiAliasingMethod=AAM_FXAA;
		}
	};
}

DEFINE_LOG_CATEGORY_STATIC(LogGalleryExhibits, Log, All);

bool FGalleryShowcase::Start(const TCHAR* Args)
{
	bTest = FParse::Param(Args, TEXT("GalleryExhibitTest")) && !GIsEditor;
	bHarborTest = FParse::Param(Args, TEXT("GalleryHarborTest")) && !GIsEditor && !bTest;
	bStudioTest = FParse::Param(Args,TEXT("GalleryStudioTest")) && !GIsEditor && !bTest && !bHarborTest;
	bLabTest = FParse::Param(Args,TEXT("GalleryLabTest")) && !GIsEditor && !bTest && !bHarborTest && !bStudioTest;
	bLabMovie=bLabTest && FParse::Param(Args,TEXT("GalleryLabMovie"));
	bWorkshopTest = FParse::Param(Args,TEXT("GalleryWorkshopTest")) && !GIsEditor && !bTest && !bHarborTest && !bStudioTest && !bLabTest;
	bWorkshopMovie = bWorkshopTest && FParse::Param(Args,TEXT("GalleryWorkshopMovie"));
	if (IsTour()) S.bExit = true;
	bReel = (bTest && FParse::Param(Args, TEXT("GalleryExhibitMovie"))) || (bStudioTest && FParse::Param(Args, TEXT("GalleryStudioMovie")));
	bChinese = FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("zh");
	FString Language;
	if (FParse::Value(Args, TEXT("GalleryLanguage="), Language))
	{
		if (!Language.Equals(TEXT("en"), ESearchCase::IgnoreCase) && !Language.Equals(TEXT("zh"), ESearchCase::IgnoreCase))
		{
			S.Failure(TEXT("GalleryLanguage must be zh or en"));
			return false;
		}
		bChinese = Language.Equals(TEXT("zh"), ESearchCase::IgnoreCase);
	}
	FString Open;
	const bool bDirect = FParse::Value(Args, TEXT("GalleryExhibit="), Open);
	EGalleryPage Requested = S.Owner.InitialExhibit;
	Car.bLab=!bStudioTest && !Open.Equals(TEXT("showroom"),ESearchCase::IgnoreCase)
		&& !Open.Equals(TEXT("studio"),ESearchCase::IgnoreCase);
	if (Car.bLab) Car.Color=1;
	if (bDirect)
	{
		const TCHAR* Names[] = { TEXT("home"), TEXT("buttons"), TEXT("flight"), TEXT("motion"),
			TEXT("signals"), TEXT("type"), TEXT("cargo"), TEXT("harbor"), TEXT("studio"), TEXT("workshop") };
		if (Open.Equals(TEXT("lab"),ESearchCase::IgnoreCase) || Open.Equals(TEXT("car"),ESearchCase::IgnoreCase) || Open.Equals(TEXT("showroom"),ESearchCase::IgnoreCase)) Open = TEXT("studio");
		int32 Found = INDEX_NONE;
		for (int32 I=0; I<UE_ARRAY_COUNT(Names); ++I)
			if (Open.Equals(Names[I], ESearchCase::IgnoreCase) || Open == FString::FromInt(I)) Found = I;
		if (Found == INDEX_NONE)
		{
			S.Failure(TEXT("GalleryExhibit must be home, buttons, flight, motion, signals, type, cargo, harbor, lab, studio or workshop"));
			return false;
		}
		Requested = EGalleryPage(Found);
	}
	else if (!S.bHudVisible || !S.OnlyMode.IsEmpty() || FParse::Param(Args, TEXT("GalleryTilt"))
		|| FCString::Strifind(Args, TEXT("GalleryMotion=")) || FCString::Strifind(Args, TEXT("GalleryRenderer=")))
	{
		Requested = EGalleryPage::Buttons;
	}
	if (S.bLabXR)
	{
		Car.bLab=true;
		Requested=EGalleryPage::Studio;
	}
	if (S.bWorkshopXR) Requested=EGalleryPage::Workshop;
	Mount(IsTour() ? EGalleryPage::Home : Requested);
	return S.Error.IsEmpty();
}

void FGalleryShowcase::Release(bool bKeepStudio)
{
	++Epoch;
	if (Workshop) {Workshop->Release(); Workshop.Reset();}
	if (Inspection) { Inspection->Release(); Inspection.Reset(); }
	if (!bKeepStudio) SceneSmoothing.Reset();
	if (Studio)
	{
		if (bKeepStudio) Studio->ClearUI();
		else { Car.bPhoto=false; Studio->Release(); Studio.Reset(); }
	}
	if (Harbor)
	{
		Harbor->Release();
		Harbor.Reset();
	}
	DeferredActions.Reset();
	Animate.Reset();
	AfterRegister.Reset();
	Cargo.Drag = Cargo.DragPointer = Cargo.Drop = INDEX_NONE;
	HoverCard = KeyCard = -1;
	for (auto& Fader : Faders) Fader = nullptr;
	for (auto& Beacon : Beacons) Beacon = nullptr;
	for (auto& Slot : Slots) Slot = nullptr;
	PrintWait = -1;
	PrintMessageUntil = 0.;
	Ghost = nullptr;
	Batch = nullptr;
	Gauge = nullptr;
	Switch = nullptr;
	Field = nullptr;
	Root = nullptr;
	InfoLeft = InfoRight = nullptr;
	LastTarget.Reset();
	InspectedNodes = 0;
	auto Retire = [](TStrongObjectPtr<UDreamWidget>& Tree)
	{
		if (IsValid(Tree.Get()) && Tree->HasRegistered()) Tree->DestroyWidget();
		Tree.Reset();
	};
	Retire(WorldDisplay);
	Retire(Display);
}

void FGalleryShowcase::Shutdown()
{
	Release();
	if (IsTour() && S.Input.IsValid())
	{
		for (const int32 Id : { 7367, 7368 })
			if (S.Input->FindPointerEventData(Id)) S.Input->RetirePointer(Id);
	}
}

void FGalleryShowcase::Go(EGalleryPage Destination)
{
	if (!S.Running() && !S.bRequestExit) Next = Destination;
}

void FGalleryShowcase::ResetStudio()
{
	const bool bKeepLab=Car.bLab;
	Car={};
	Car.bLab=bKeepLab;
	if (bKeepLab) Car.Color=1;
}

void FGalleryShowcase::ResetPage()
{
	switch (Page)
	{
	case EGalleryPage::Flight: Flight = {}; break;
	case EGalleryPage::Motion: Motion = {}; break;
	case EGalleryPage::Signals: Signals = {}; break;
	case EGalleryPage::Type: Print = {}; break;
	case EGalleryPage::Cargo: Cargo = {}; break;
	case EGalleryPage::Harbor: Bay = {}; break;
	case EGalleryPage::Studio: ResetStudio(); break;
	case EGalleryPage::Workshop:
	{
		const auto Pinned=Loadout.Saved;
		const bool bSaved=Loadout.bSaved;
		Loadout={};
		Loadout.Saved=Pinned;
		Loadout.bSaved=bSaved;
		break;
	}
	default: return;
	}
	bRebuild = true;
}

void FGalleryShowcase::Mount(EGalleryPage Destination)
{
	const bool bChange = Page != Destination;
	if (S.bFieldBuilt && Destination != EGalleryPage::Buttons)
	{
		S.ClearScores();
		S.DropField();
		if (S.Space == EGallerySpace::Split && GEngine && !GIsEditor) GEngine->ForceGarbageCollection(true);
	}
	// An inspector or language switch replaces UI objects. Hand the recording
	// to the new view only if the workshop still owns that exact session.
	const uint64 ContinueSession=!bChange && Workshop && Workshop->bOwnProfiler?Workshop->ProfileSession:0;
	if (ContinueSession) Workshop->bOwnProfiler=false;
	Release(!bChange && Page == EGalleryPage::Studio);
	if (bChange) { Age = 0.; Bay.bPhoto = false; }
	Next.Reset();
	bRebuild = false;
	Page = Destination;
	if (Page != EGalleryPage::Buttons) S.bAction = false;
	S.HoverControl = -1;
	S.PreviousTick = S.NextHud = 0.;
	S.LiveFrames.Reset();
	S.Plot.Reset();
	if (Page != EGalleryPage::Home) LastVisited = int32(Page);
	S.Owner.Overlay->SetShown(Page == EGalleryPage::Buttons && S.bHudVisible);
	if (Page == EGalleryPage::Buttons)
	{
		if (!S.bFieldBuilt) S.SelectSpace(S.Space);
		S.UpdateOverlay(true);
		return;
	}
	Display.Reset(NewObject<UDreamWidget>(S.Screen, NAME_None, RF_Transient));
	Root = Display.Get();
	Root->SetDisplayName(TEXT("InteractiveGallery"));
	Root->SetParentBeforeRegister(S.Screen);
	Root->SetSizeDelta(FVector2D(GalleryLayout::DesignW, GalleryLayout::DesignH));
	StrongFont = S.Bold;
	HanFont = LoadObject<UDreamUIFontData_BaseObject>(nullptr, TEXT("/DreamGUI/DefaultFont_DistanceField_CJK.DefaultFont_DistanceField_CJK"));
	if (!HanFont.IsValid()) bChinese = false;
	const bool bScene = Page == EGalleryPage::Harbor || Page == EGalleryPage::Studio || Page == EGalleryPage::Workshop;
	if (bScene && !SceneSmoothing) SceneSmoothing = FSceneViewExtensions::NewExtension<FGallerySceneEdges>(S.Owner.GetWorld(), TWeakPtr<FGalleryShowcase>(AsShared()));
	// Screen-space scenery must leave a real opening for the projected world panel.
	if (Page == EGalleryPage::Signals)
	{
		Box(-960, -540, 3840, 749, GalleryInk::Night);
		Box(-960, 978, 3840, 642, GalleryInk::Night);
		Box(1290, 209, 1590, 769, GalleryInk::Night);
		Box(-960, 209, 1012, 769, GalleryInk::Night);
	}
	// Extend the backdrop into the unused area of a 4:3 or ultrawide
	// viewport while preserving the exact 1920x1080 input transform.
	else if (!bScene) Box(-960, -540, 3840, 2160, GalleryInk::Night);
	if (!bScene) Header();
	switch (Page)
	{
	case EGalleryPage::Home: if (bHelp) Help(); else Home(); break;
	case EGalleryPage::Flight: FlightDeck(); break;
	case EGalleryPage::Motion: MotionLab(); break;
	case EGalleryPage::Signals: SignalMap(); break;
	case EGalleryPage::Type: TypeLab(); break;
	case EGalleryPage::Cargo: CargoBay(); break;
	case EGalleryPage::Harbor: HarborBay(); break;
	case EGalleryPage::Studio: Showroom(); break;
	case EGalleryPage::Workshop:
		Workshop=MakeShared<FGalleryWorkshop>(*this,Loadout);
		Workshop->ProfileSession=ContinueSession;
		Workshop->bOwnProfiler=ContinueSession!=0;
		if (!Workshop->Build())
		{
			Workshop->CloseProfile();
			S.Failure(TEXT("Workshop scene or spatial controls unavailable"));
			return;
		}
		if (ContinueSession) Workshop->ShowProfile();
		Animate.Add([this](double Dt){Workshop->Update(Dt);});
		break;
	default: break;
	}
	if (!bScene) Footer();
	RegisterDreamWidgetHierarchy(Root);
	for (auto& Add : AfterRegister) Add();
	AfterRegister.Reset();
	for (auto& Update : Animate) Update(0.);
	if (bInspect) BeginInspection();
	UE_LOG(LogGalleryExhibits, Display, TEXT("EXHIBIT OPEN page=%d lang=%s help=%d widgets=%d"), int32(Page),
		bChinese ? TEXT("zh") : TEXT("en"), int32(bHelp), Root->GetChildrenCount());
}

void FGalleryShowcase::NavKeys()
{
	if (!S.Player.IsValid() || S.Running() || (S.Input.IsValid() && S.Input->GetTextTarget())) return;
	auto KeyDown = [&](const FKey& Button) { return S.Player->WasInputKeyJustPressed(Button); };
	if (Inspection && Inspection->bOpen && (KeyDown(EKeys::Escape) || KeyDown(EKeys::RightMouseButton)))
	{
		Inspection->Dismiss();
		return;
	}
	if (S.bLabXR || S.bWorkshopXR) return;
	if (KeyDown(EKeys::G) || KeyDown(EKeys::Escape) || KeyDown(EKeys::Gamepad_FaceButton_Right))
	{
		if (Page != EGalleryPage::Home || bHelp) { bHelp = false; Go(EGalleryPage::Home); }
		return;
	}
	constexpr int32 Count = int32(EGalleryPage::Workshop);
	if (KeyDown(EKeys::PageUp) || KeyDown(EKeys::Gamepad_LeftShoulder)) { bHelp = false; Go(Page == EGalleryPage::Home ? EGalleryPage::Workshop : EGalleryPage((int32(Page) + Count-2) % Count + 1)); return; }
	if (KeyDown(EKeys::PageDown) || KeyDown(EKeys::Gamepad_RightShoulder)) { bHelp = false; Go(EGalleryPage(int32(Page) % Count + 1)); return; }
	if (Page == EGalleryPage::Buttons) return;
	if (Workshop && Workshop->SaveStep>=0) return;
	if (KeyDown(EKeys::R)) ResetPage();
	if (KeyDown(EKeys::D)) { bInspect = !bInspect; Bay.bPhoto = Car.bPhoto = false; bRebuild = true; }
	if (Page == EGalleryPage::Studio && KeyDown(EKeys::Tab) && Studio && Studio->SaveFrame<0)
	{
		Car.SwitchMode();
		bRebuild=true;
	}
	if (Page == EGalleryPage::Studio && KeyDown(EKeys::P)) SaveStudioPhoto();
	if (Page == EGalleryPage::Studio && KeyDown(EKeys::H) && Studio && Studio->SaveFrame<0) { Car.bPhoto = !Car.bPhoto; bRebuild = true; }
	if (Page == EGalleryPage::Harbor && KeyDown(EKeys::H)) { Bay.bPhoto = !Bay.bPhoto; bRebuild = true; }
	if (Page == EGalleryPage::Motion && KeyDown(EKeys::SpaceBar)) Motion.bPlaying = !Motion.bPlaying;
	if (Page == EGalleryPage::Signals && KeyDown(EKeys::SpaceBar)) Signals.bLive = !Signals.bLive;
	if (Page == EGalleryPage::Home)
	{
		const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		static_assert(UE_ARRAY_COUNT(Keys)==Count);
		for (int32 I=0; I<Count; ++I)
		{
			if (KeyDown(Keys[I])) { bHelp = false; Go(EGalleryPage(I+1)); return; }
		}
		const bool bRight = KeyDown(EKeys::Right) || KeyDown(EKeys::Gamepad_DPad_Right);
		const bool bLeft = KeyDown(EKeys::Left) || KeyDown(EKeys::Gamepad_DPad_Left);
		const bool bUp = KeyDown(EKeys::Up) || KeyDown(EKeys::Gamepad_DPad_Up);
		const bool bDown = KeyDown(EKeys::Down) || KeyDown(EKeys::Gamepad_DPad_Down);
		if (!bHelp && (bLeft || bRight || bUp || bDown))
		{
			if (KeyCard < 0) KeyCard = HoverCard >= 0 ? HoverCard : LastVisited-1;
			// The top row presents the featured 3D scenes in visual order.
			constexpr int32 Order[]={7,8,6,0,1,2,3,4,5};
			int32 Slot=0;
			while (Slot<Count-1 && Order[Slot]!=KeyCard) ++Slot;
			if (bUp || bDown) Slot=(Slot+(bUp?6:3))%Count;
			else Slot=(Slot/3)*3+(Slot%3+(bLeft?2:1))%3;
			KeyCard=Order[Slot];
		}
		if (KeyDown(EKeys::Enter) || KeyDown(EKeys::Gamepad_FaceButton_Bottom))
		{
			bHelp = false;
			const int32 ActiveCard=KeyCard>=0?KeyCard:HoverCard;
			Go(EGalleryPage(ActiveCard < 0 ? LastVisited : ActiveCard + 1));
		}
	}
}

bool FGalleryShowcase::Tick(float Seconds)
{
	if (S.bRequestExit) return true;
	if (!DeferredActions.IsEmpty())
	{
		auto Pending=MoveTemp(DeferredActions);
		const uint32 Origin=Epoch;
		for (auto& Run : Pending)
		{
			// A command can retire the entire tree. Never dispatch later
			// callbacks captured from it after navigation or a rebuild.
			if (Origin!=Epoch || S.bRequestExit || Next.IsSet() || bRebuild) break;
			Run();
		}
	}
	NavKeys();
	const bool bRecordingStudio = bReel && bStudioTest && Frame==1006 && ReelFrames<600;
	if (bRecordingStudio) StudioReel();
	const bool bRecordingWorkshop=bWorkshopMovie && Frame==642 && ReelFrames<600;
	if (bRecordingWorkshop && !FScreenshotRequest::IsScreenshotRequested()) WorkshopReel();
	if ((Next.IsSet() || bRebuild) && (!Workshop || Workshop->SaveStep<0)) Mount(Next.Get(Page));
	const double Delta = (IsTour() || (S.bWorkshopXRPreview && S.bExit)) ? ((bRecordingStudio || bRecordingWorkshop || (bReel && bTest)) ? 1./30. : 1./60.) : FMath::Clamp(double(Seconds), 0., .075);
	Age += Delta;
	for (auto& Update : Animate) Update(Delta);
	if (bInspect && Root) UpdateInspection(false);
	if (bTest) TestTick();
	if (bHarborTest) HarborTestTick();
	if (bStudioTest) StudioTestTick();
	if (bLabTest) LabTestTick();
	if (bWorkshopTest) WorkshopTestTick();
	return Page != EGalleryPage::Buttons;
}

void FGalleryShowcase::Header()
{
	using namespace GalleryInk;
	const bool bMenu = Page == EGalleryPage::Home;
	Mark(77, 61);
	Box(72, 111, 1776, 1, Edge);
	if (bMenu)
	{
		Button(1267, 32, 194, 57, L(TEXT("Surprise me"), TEXT("随机体验")), [this]()
		{
			bHelp = false;
			Go(EGalleryPage((LastVisited + FMath::RandRange(0, int32(EGalleryPage::Workshop)-2)) % int32(EGalleryPage::Workshop) + 1));
		}, Chip, Mint, 21);
		Button(1473, 32, 165, 57, bHelp ? L(TEXT("Back"), TEXT("返回")) : L(TEXT("Guide"), TEXT("操作说明")),
			[this]() { bHelp = !bHelp; bRebuild = true; }, Chip, Paper, 21);
	}
	else
	{
		Button(470, 32, 232, 57, L(TEXT("<    All exhibits    G"), TEXT("<    返回展厅    G")), [this]() { Go(EGalleryPage::Home); }, Chip, Mint, 21);
		Button(1110, 32, 158, 57, L(TEXT("Reset    R"), TEXT("重置    R")), [this]() { ResetPage(); }, Chip, Paper, 21);
		Button(1280, 32, 173, 57, L(TEXT("<    Previous"), TEXT("<    上一个")), [this]() { Go(EGalleryPage((int32(Page)+int32(EGalleryPage::Workshop)-2)%int32(EGalleryPage::Workshop) + 1)); }, Chip, Paper, 21);
		Button(1465, 32, 173, 57, L(TEXT("Next    >"), TEXT("下一个    >")), [this]() { Go(EGalleryPage(int32(Page)%int32(EGalleryPage::Workshop) + 1)); }, Chip, Paper, 21);
	}
	if (!bMenu)
		Button(814, 32, 264, 57, bInspect ? L(TEXT("Inspector on    D"), TEXT("检查器已开启    D")) : L(TEXT("Inspect UI    D"), TEXT("查看组件    D")),
			[this]() { bInspect = !bInspect; bRebuild = true; }, bInspect ? Accent(Page) : Chip, bInspect ? Black : Paper, 21);
	else
		Button(1028, 32, 226, 57, bInspect ? L(TEXT("Inspector on"), TEXT("检查器已开启")) : L(TEXT("Inspect UI"), TEXT("查看组件")),
			[this]() { bInspect = !bInspect; bRebuild = true; }, bInspect ? Mint : Chip, bInspect ? Black : Paper, 21);
	if (HanFont.IsValid())
	{
		auto* Language = Button(1650, 32, 198, 57, L(TEXT("简体中文"), TEXT("English")),
			[this]() { bChinese = !bChinese; bRebuild = true; }, Chip, Paper, 21);
		if (!bChinese) Language->SetFont(HanFont.Get());
	}
	if (bMenu && !bHelp) return;
	const double Left = bMenu ? 72. : 164.;
	if (!bMenu) Text(72, 162, 77, 35, FString::Printf(TEXT("%02d"), int32(Page)), Accent(Page), true);
	Text(Left, 163, 831, 43, bHelp ? L(TEXT("Quick guide"), TEXT("操作说明")) : Title(Page), Paper, true);
	if (bInspect)
	{
		const TCHAR* Classes[] = { TEXT("UDreamWidget   /   UUIEventTrigger"), TEXT("UDreamRectBlock   /   UUIButton"),
			TEXT("UDreamSlider   /   UDreamToggle   /   UDreamProgressBar"), TEXT("UDreamSlider   /   UUIEventTrigger"),
			TEXT("UDreamWorldBatch   /   UDreamCanvas"), TEXT("UDreamTextInput   /   UDreamText"),
			TEXT("UUIEventTrigger   /   UDreamPointerEventData") };
		Text(847, 166, 994, 22, Classes[int32(Page)], Accent(Page), true, HAlign::Right);
		return;
	}
	Text(857, 166, 984, 24, bHelp ? L(TEXT("Select a row to open the exhibit."), TEXT("选择任意一行即可进入。")) :
		Subtitle(Page), Muted, false, HAlign::Right);
}

void FGalleryShowcase::Footer()
{
	using namespace GalleryInk;
	Box(72, 996, 1776, 1, Edge);
	Dot(80, 1037, 6, Mint);
	if (bInspect)
	{
		InfoLeft = Text(102, 1036, 860, 21, TEXT(""), Paper, false);
		InfoRight = Text(963, 1036, 878, 21, TEXT(""), Accent(Page), true, HAlign::Right);
		return;
	}
	Text(102, 1036, 825, 20, Page == EGalleryPage::Home ?
		L(TEXT("9 exhibits     /     Native DreamGUI controls"), TEXT("9 个展项    /    DreamGUI 原生控件")) :
		L(TEXT("Settings are kept until you exit the gallery."), TEXT("离开展项后，本次运行中的设置会保留。")), Muted);
	Text(893, 1036, 947, 20, Page == EGalleryPage::Home ?
		L(TEXT("1 - 9    Open       /       Arrows    Select       /       Enter    Confirm"), TEXT("1 - 9    进入场景       /       方向键    选择       /       Enter    确认")) :
		L(TEXT("PgUp / PgDn    Switch       /       G    Gallery       /       R    Reset"), TEXT("PgUp / PgDn    切换场景       /       G    展厅       /       R    重置")), Muted, false, HAlign::Right);
}

void FGalleryShowcase::Help()
{
	using namespace GalleryInk;
	const TCHAR* Tips[] = {
		L(TEXT("1 / 2 / 3 change layouts. I changes renderer. B runs a comparison."), TEXT("1 / 2 / 3 切换布局，I 切换渲染方式，B 启动对比。")),
		L(TEXT("Drag both controls, change the hull and ignite a short boost."), TEXT("拖动功率和高度，切换涂装，试试限时加速。")),
		L(TEXT("Drag the curve to seek. Space pauses and resumes playback."), TEXT("拖动曲线或时间轴，按空格暂停或继续。")),
		L(TEXT("Click a world marker. Send a pulse to change one bar in the batch."), TEXT("点击世界信标，发送脉冲，观察批量绘制中单条能量的变化。")),
		L(TEXT("Type in the field. Set the size, weight, alignment and colour."), TEXT("直接输入标题，调整字号、字重、对齐与配色。")),
		L(TEXT("Drag to a slot, or tap any two slots. Drop outside to cancel."), TEXT("拖放或依次点按两个格子进行交换，拖出格子即可取消。")),
		L(TEXT("Drag to orbit. Pick the light, mill or boat. N shifts to night."), TEXT("拖动环视，点击灯塔、风车或帆船。按 N 切换昼夜。")),
		L(TEXT("Tap the body for paint. E separates parts. Tab switches studios."), TEXT("点车身唤出色轮，E 拆展，Tab 切换到展台。")),
		L(TEXT("Tap an attachment to restyle it. Pin a design, then press B."), TEXT("点选部件切换造型，保存一套方案，按 B 对比。"))
	};
	for (int32 I=0; I<UE_ARRAY_COUNT(Tips); ++I)
	{
		const double Y = 206 + I*86;
		const auto Kind = EGalleryPage(I+1);
		auto* Row = Box(72, Y, 1776, 78, Surface, 17);
		Hit(Row, [this, Kind]() { bHelp = false; Go(Kind); });
		Text(112, Y+39, 74, 25, FString::Printf(TEXT("%02d"), I+1), Accent(Kind), true);
		Text(214, Y+39, 475, 30, Title(Kind), Paper, true);
		Text(706, Y+39, 999, 24, Tips[I], Muted);
		Text(1745, Y+39, 58, 32, TEXT(">"), Accent(Kind), true, HAlign::Right);
	}
}
