#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/DreamUIFontData_FreeTypeRender.h"
#include "Core/DreamUIProfiler.h"
#include "Core/Components/DreamCanvas.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Event/DreamUIInputUser.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogWorkshopTour,Log,All);

void FGalleryShowcase::WorkshopTestTick()
{
	if (S.bRequestExit || S.Step==EGalleryStep::Failed || FScreenshotRequest::IsScreenshotRequested()) return;
	if (!S.Input.IsValid() || !S.Player.IsValid()) { S.Failure(TEXT("Workshop input unavailable")); return; }
	if (bWorkshopMovie && Frame==642)
	{
		if (ReelFrames<600)
		{
			FScreenshotRequest::RequestScreenshot(Shots/FString::Printf(TEXT("Workshop-%04d.png"),ReelFrames++),false,false);
			return;
		}
		if (!Workshop || !Loadout.bPhoto || FDreamUIProfiler::GetWorld() || !BeforeReel.bSaved)
		{
			S.Failure(TEXT("Workshop reel did not finish its orbit"));
			return;
		}
		Workshop->SetPhotoMode(false);
		Loadout=BeforeReel;
		Workshop->bRepaint=true;
		UE_LOG(LogWorkshopTour,Display,TEXT("WORKSHOP REEL frames=%d rate=30"),ReelFrames);
	}
	const int32 At=Frame++;
	if (At==0)
	{
		Shots=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("WorkshopTour")/
			(FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+FGuid::NewGuid().ToString().Left(8)));
		if (!IFileManager::Get().MakeDirectory(*Shots,true)) { S.Failure(TEXT("Workshop capture directory unavailable")); return; }
		UE_LOG(LogWorkshopTour,Display,TEXT("WORKSHOP TOUR BEGIN size=%dx%d lang=%s dir=%s"),
			S.Viewport.X,S.Viewport.Y,bChinese?TEXT("zh"):TEXT("en"),*Shots);
	}
	auto Check=[&](bool bOK,const TCHAR* Message)
	{
		++Assertions;
		if (!bOK && !S.bRequestExit) S.Failure(FString::Printf(TEXT("Workshop step %d: %s"),At,Message));
	};
	auto Pixel=[&](double X,double Y)
	{
		const double Scale=GalleryLayout::Fit(S.Viewport);
		return FVector(S.Viewport.X*.5+(X-960.)*Scale,S.Viewport.Y*.5+(Y-540.)*Scale,0.);
	};
	constexpr int32 Id=7367;
	auto TapPixel=[&](int32 N,FVector Cursor,EDreamUIMouseButtonType Button=EDreamUIMouseButtonType::Left,bool bTouch=false)
	{
		const int32 Pointer=bTouch?7368:Id;
		if (At==N) S.Input->MovePointer(Pointer,Cursor);
		if (At==N+1 || At==N+2) S.Input->QueuePointerButton(Pointer,Cursor,At==N+1,Button,bTouch);
		if (At==N+4)
		{
			if (bTouch) S.Input->RetirePointer(Pointer);
			else S.Input->MovePointer(Pointer,FVector(-200.,-200.,0.));
		}
	};
	auto Tap=[&](int32 N,double X,double Y) { if (At>=N && At<=N+4) TapPixel(N,Pixel(X,Y)); };
	auto ClickWidget=[&](int32 N,UDreamWidget* W,bool bMenu=false)
	{
		if (At<N || At>N+4) return;
		FVector2D Coord;
		if (!IsValid(W) || !W->GetRootCanvas() || W->GetRootCanvas()->GetActualRenderMode()!=EDreamRenderMode::WorldSpace_DreamUI ||
			!S.Player->ProjectWorldLocationToScreen(W->GetWorldLocation(),Coord,false))
		{
			Check(false,TEXT("missing projected world label"));
			return;
		}
		TapPixel(N,FVector(Coord,0.),bMenu?EDreamUIMouseButtonType::Right:EDreamUIMouseButtonType::Left);
	};
	auto Shot=[&](int32 N,const TCHAR* Name)
	{
		if (At==N && !S.bRequestExit) FScreenshotRequest::RequestScreenshot(Shots/Name,false,false);
	};
	if (Root && (At%24==12 || At==43 || At==84))
	{
		TArray<UDreamWidget*> Items;
		UDreamWidget::CollectChildrenWidgets(Root,Items,true);
		if (Workshop) Workshop->Collect(Items);
		TSet<UDreamUIFontData_FreeTypeRender*> Fonts;
		for (auto* Item : Items)
			if (auto* T=Cast<UDreamText>(Item->GetVisual()))
				if (auto* Font=Cast<UDreamUIFontData_FreeTypeRender>(T->GetFont())) Fonts.Add(Font);
		for (auto* Font : Fonts) if (Font->GetPendingAsyncGlyphCount()) Font->WaitForAsyncGlyphs();
	}
#if WITH_EDITOR
	if (At==77) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	Shot(52,TEXT("Home.png"));
	Tap(57,951.,196.);
	if (At==78)
	{
		Check(Page==EGalleryPage::Workshop && Workshop && Workshop->ChangedMeshes==5,TEXT("five separate sections"));
		Check(!S.bFieldBuilt && S.Tiles.IsEmpty(),TEXT("isolated from benchmark"));
	}
	if (At>=80 && At<=786 && (!Workshop || !Workshop->Zones.IsValid()))
	{
		Check(false,TEXT("workshop unavailable"));
		return;
	}
	if (At==100)
	{
		Check(Workshop->ShownLabels==4,TEXT("four spatial labels"));
		for (int32 I=1; I<=4; ++I)
		{
			auto* W=Workshop->Action(GalleryRelic::EPart(I));
			Check(W && W->GetRootCanvas() && W->GetRootCanvas()->GetActualRenderMode()==EDreamRenderMode::WorldSpace_DreamUI,TEXT("world canvas"));
		}
	}
	Shot(111,TEXT("Workbench.png"));
	Tap(114,873,916);
	if (At==123) Check(Loadout.bSaved && Loadout.Saved==Loadout.Working,TEXT("pin an immutable design"));
	Tap(131,1565,426);
	if (At==146) Check(Loadout.Working.Modules[1]==1 && Workshop->ChangedMeshes==6,TEXT("swap just the crystal"));
	Tap(154,1555,871);
	if (At==168) Check(Loadout.Working.Finish==2 && Loadout.Saved.Finish==0,TEXT("independent finish"));
	if (Workshop)
	{
		ClickWidget(178,Workshop->Action(GalleryRelic::Emitter));
		if (At==191) Check(Loadout.Slot==GalleryRelic::Emitter,TEXT("tap the spatial wing label"));
	}
	Tap(196,1521,501);
	if (At==215) Check(Loadout.Working.Modules[2]==2,TEXT("change wing shape"));
	Shot(222,TEXT("Restyled.png"));
	Tap(227,1162,915);
	if (At==243) Check(Loadout.bPreview && Loadout.Current().Finish==0 && Loadout.Working.Finish==2,TEXT("compare pinned loadout"));
	Shot(262,TEXT("Pinned.png"));
	Tap(266,1160,916);
	if (At==278) Check(!Loadout.bPreview && Loadout.Current().Modules[2]==2,TEXT("restore comparison"));
	Tap(285,342,914);
	if (At==342) Check(Loadout.bExploded && Loadout.Spread>.99 && Workshop->ShownLabels==4,TEXT("separate with four stable labels"));
	Shot(353,TEXT("Exploded.png"));
	if (Workshop)
	{
		ClickWidget(361,Workshop->Action(GalleryRelic::Fin),true);
		if (At==378) Check(IsValid(Workshop->Zones->GetContextWidget()),TEXT("world context menu"));
		Shot(391,TEXT("Context.png"));
		if (At>=396 && At<=398)
		{
			auto* Menu=Workshop->Zones->GetContextWidget();
			if (Menu && Menu->GetChildrenCount()>=3) ClickWidget(396,Menu->GetChildren()[2]);
			else Check(false,TEXT("context row"));
		}
		if (At==400) S.Input->MovePointer(Id,FVector(-200.,-200.,0.));
		if (At==411) Check(Loadout.Slot==3 && Loadout.Working.Modules[3]==2 && !Workshop->Zones->GetContextWidget(),TEXT("select a contextual action"));
	}
	Tap(423,357,914);
	if (At==474) Check(Loadout.Spread<.01,TEXT("assembly closes"));
	if (At>=482 && At<=486 && Workshop)
	{
		FVector2D Spot;
		Check(Workshop->ToDesign(Workshop->PartPoint(GalleryRelic::Grip),Spot),TEXT("project grip"));
		TapPixel(482,Pixel(Spot.X,Spot.Y),EDreamUIMouseButtonType::Left,true);
	}
	if (At==495) Check(Workshop->LastHit==4 && Loadout.Slot==4,TEXT("surface pick with touch"));
	Tap(499,1531,425);
	Tap(510,1012,65);
	if (At==523) Check(Workshop->bOwnProfiler && FDreamUIProfiler::IsRecording() && !FDreamUIProfiler::GetHistory().IsEmpty(),TEXT("real profile samples"));
	if (At==527) S.Input->MovePointer(Id,Pixel(541,512));
	if (At==528) S.Input->QueuePointerButton(Id,Pixel(541,512),true,EDreamUIMouseButtonType::Left,false);
	if (At>=529 && At<=549) S.Input->MovePointer(Id,Pixel(541.+(At-528)*6.,512.+(At-528)*1.1));
	if (At==550) S.Input->QueuePointerButton(Id,Pixel(667,535),false,EDreamUIMouseButtonType::Left,false);
	if (At==560) Check(Loadout.Angle<-31. && Loadout.Slot==4 && Loadout.Working.Modules[4]==1,TEXT("drag rotates without selecting"));
	Tap(565,413,691);
	if (At==575) Check(FDreamUIProfiler::IsPaused(),TEXT("pause profiler"));
	Shot(587,TEXT("Profile.png"));
	Tap(591,540,689);
	if (At==604) Check(!Workshop->HistoryPath.IsEmpty() && IFileManager::Get().FileSize(*Workshop->HistoryPath)>1000,TEXT("export profile"));
	Tap(609,1011,61);
	if (At==621) Check(!FDreamUIProfiler::GetWorld(),TEXT("stop local session"));
	Tap(625,1573,60);
	if (At==641) Check(Workshop->bPhotoDone && !Loadout.bPhoto,TEXT("photo with UI restored"));
	Tap(646,812,62);
	if (At==652) Check(!Loadout.bNames && Workshop->ShownLabels==0,TEXT("touch hides world labels"));
	Tap(655,814,62);
	if (At==664) Check(Loadout.bNames && Workshop->ShownLabels==4,TEXT("restore labels without losing selection"));
	if (At>=668 && At<=672) ClickWidget(668,Workshop->Action(GalleryRelic::Emitter),true);
	if (At==681)
	{
		auto* Menu=Workshop->Zones->GetContextWidget();
		FVector2D Screen;
		Check(Menu && Workshop->ToDesign(Menu->GetWorldLocation(),Screen) && Screen.X+110.<1330.,
			TEXT("wing actions clear the right panel"));
		Workshop->Zones->DismissContext();
	}
	Tap(685,1014,62);
	Tap(694,414,691);
	if (At==701)
	{
		WorkshopTestSession=Workshop->ProfileSession;
		Check(WorkshopTestSession && Workshop->bOwnProfiler && FDreamUIProfiler::IsPaused(),TEXT("second recording paused"));
	}
	Tap(704,1766,61);
	if (At==714)
		Check(Workshop->bOwnProfiler && Workshop->ProfileSession==WorkshopTestSession &&
			FDreamUIProfiler::IsPaused() && !FDreamUIProfiler::GetHistory().IsEmpty(),TEXT("language switch preserves capture"));
	Tap(716,1775,59);
	Tap(726,1022,61);
	if (At==736)
	{
		Check(!FDreamUIProfiler::GetWorld(),TEXT("stop after remount"));
		BeforeReel=Loadout;
		S.Input->MovePointer(Id,Pixel(1341,592));
	}
	if (At==737) S.Input->QueuePointerButton(Id,Pixel(1341,592),true,EDreamUIMouseButtonType::Left,false);
	if (At>=738 && At<=744) S.Input->MovePointer(Id,Pixel(1339.-(At-737)*31.,592.));
	if (At==745) S.Input->QueuePointerButton(Id,Pixel(1122,592),false,EDreamUIMouseButtonType::Left,false);
	if (At==751) Check(FMath::IsNearlyEqual(BeforeReel.Angle,Loadout.Angle),TEXT("panel drag stays out of orbit"));
	Tap(754,612,60);
	if (At==763) Check(Loadout.bPhoto && !Workshop->ShownLabels,TEXT("touch enters clean view"));
	Tap(766,134,67);
	if (At==774) Check(!Loadout.bPhoto && Workshop->ShownLabels==4,TEXT("tap top left to leave clean view"));
	Tap(788,149,62);
	if (At==802)
	{
		Check(Page==EGalleryPage::Home && !Workshop && !SceneSmoothing && S.Camera->GetActorLocation().IsNearlyZero(),TEXT("restore user camera and release hosts"));
		S.Owner.ShowExhibit(EGalleryPage::Workshop);
	}
	if (At==818) Check(Workshop && Loadout.Working.Modules[4]==1 && Loadout.bSaved && !FDreamUIProfiler::GetWorld(),TEXT("state retained across navigation"));
	Tap(822,1160,916);
	Tap(831,873,916);
	if (At==843) Check(!Loadout.bPreview && Loadout.Working==Loadout.Saved,TEXT("adopt the pinned design"));
	Tap(848,1531,425);
	if (At==859) Check(!(Loadout.Working==Loadout.Saved),TEXT("new change leaves the pin intact"));
	Tap(862,1374,65);
	if (At==874) Check(Workshop && Loadout.Working==FGalleryKit{} && Loadout.bSaved,TEXT("reset the working copy"));
	Tap(878,133,60);
	if (At==899)
	{
		Check(!Workshop && Page==EGalleryPage::Home && !FDreamUIProfiler::IsRecording(),TEXT("clean shutdown"));
		if (S.bRequestExit) return;
		S.Input->RetirePointer(Id);
		UE_LOG(LogWorkshopTour,Display,TEXT("WORKSHOP TOUR PASS assertions=%d dir=%s"),Assertions,*Shots);
		S.bRequestExit=true;
		S.ExitCountdown=5;
	}
}

// Drive the same selectors, materials, callouts and recorder as the interactive
// exhibit. One update per captured frame keeps the clip independent of disk speed.
void FGalleryShowcase::WorkshopReel()
{
	if (!Workshop || !Workshop->Zones.IsValid()) { S.Failure(TEXT("Workshop reel lost scene")); return; }
	const int32 N=ReelFrames;
	auto Ease=[N](double Begin,double Span) {return FMath::SmoothStep(0.,1.,(N-Begin)/Span);};
	auto& Bench=*Workshop;
	if (N==0)
	{
		BeforeReel=Loadout;
		Loadout=FGalleryWorkshopState();
		Bench.bRepaint=true;
		Bench.Until=0.;
	}
	if (N==28) Bench.Pin();
	if (N==54) Bench.SetModule(1);
	if (N==84) Bench.SetFinish(2);
	if (N==105) Bench.Select(GalleryRelic::Emitter);
	if (N==121) Bench.SetModule(2);
	if (N==157) Bench.ToggleExploded();
	if (N==186)
	{
		Bench.Select(GalleryRelic::Fin);
		Bench.Zones->ShowZoneContext(Bench.Key(GalleryRelic::Fin));
	}
	if (N==224)
	{
		Bench.Zones->DismissContext();
		Bench.SetModule(2);
	}
	if (N==251) { Bench.Select(GalleryRelic::Grip); Bench.SetModule(1); }
	if (N==282) Bench.ToggleCompare();
	if (N==318) Bench.ToggleCompare();
	if (N==340) Bench.ToggleExploded();
	if (N==347) Bench.ToggleProfile();
	if (N==378) Bench.SetFinish(4);
	if (N==412)
	{
		Bench.CloseProfile();
		Bench.SetPhotoMode(true);
	}
	if (N==479) Bench.SetFinish(3);
	if (N==524) Bench.SetFinish(5);
	if (N==562) Bench.SetFinish(0);
	Loadout.Angle=-28.+39.*Ease(0.,134.)-32.*Ease(136.,99.)+30.*Ease(237.,95.)
		-36.*Ease(331.,79.)+376.*Ease(412.,177.);
	Loadout.Tilt=8.+6.*FMath::Sin(N*.024)+9.*Ease(415.,98.)-14.*Ease(513.,71.);
	Loadout.TargetZoom=1.+.048*Ease(26.,74.)-.11*Ease(124.,54.)+.057*Ease(344.,44.)
		-.118*Ease(361.,50.)+.165*Ease(450.,64.)-.128*Ease(517.,72.);
}
