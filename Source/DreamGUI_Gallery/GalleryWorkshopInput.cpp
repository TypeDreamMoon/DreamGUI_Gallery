#include "GalleryWorkshop.h"
#include "GalleryWorkshopXR.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Event/DreamPointerEventData.h"
#include "Event/DreamUIInputUser.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FGalleryWorkshop::Select(int32 Slot)
{
	if (Slot<=GalleryRelic::Frame || Slot>=GalleryRelic::PartCount) return;
	State.Slot=Slot;
	bRepaint=true;
	Mesh[Slot].Shine=.88;
}

void FGalleryWorkshop::SetModule(int32 Choice)
{
	if (Choice<0 || Choice>2 || State.Slot<=0 || State.Slot>=GalleryRelic::PartCount) return;
	State.bPreview=false;
	State.Working.Modules[State.Slot]=Choice;
	Select(State.Slot);
	Notify(FString::Printf(TEXT("%s    /    %s"),SlotTitle(State.Slot),PartTitle(State.Slot,Choice)));
}

void FGalleryWorkshop::SetFinish(int32 Style)
{
	if (Style<0 || Style>=6) return;
	State.bPreview=false;
	State.Working.Finish=Style;
	bRepaint=true;
}

void FGalleryWorkshop::Pin()
{
	if (State.bPreview)
	{
		State.Working=State.Saved;
		ToggleCompare();
		Notify(L(TEXT("Pinned configuration applied"),TEXT("已采用保存的方案")));
		return;
	}
	State.Saved=State.Working;
	State.bSaved=true;
	Notify(L(TEXT("Configuration pinned for comparison"),TEXT("已保存本次运行的对比方案")));
	bRepaint=true;
}

void FGalleryWorkshop::ToggleCompare()
{
	if (!State.bSaved) { Pin(); return; }
	State.bPreview=!State.bPreview;
	Until=0.;
	bRepaint=true;
}

void FGalleryWorkshop::Notify(FString Text)
{
	Message=MoveTemp(Text);
	Until=State.Clock+1.65;
}

void FGalleryWorkshop::ToggleExploded()
{
	State.bExploded=!State.bExploded;
	if (Zones.IsValid()) Zones->DismissContext();
	bRepaint=true;
}

void FGalleryWorkshop::SetPhotoMode(bool bClean)
{
	if (SaveStep>=0) return;
	if (Zones.IsValid()) Zones->DismissContext();
	State.bPhoto=bClean;
	Controls->SetShown(!bClean);
	ReturnTap->SetShown(bClean);
	if (bClean)
	{
		State.bTurn=false;
		for (auto& Section : Mesh) Section.Shine=0.;
	}
	bRepaint=true;
}

void FGalleryWorkshop::RequestPhoto()
{
	if (SaveStep>=0 || FScreenshotRequest::IsScreenshotRequested()) return;
	auto* Window=App.S.Owner.GetWorld()->GetGameViewport();
	const FString Target=App.bWorkshopTest?App.Shots:FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("GalleryPhotos"));
	if (!Window || !Window->Viewport || Window->Viewport->GetSceneHDREnabled() ||
		!IFileManager::Get().MakeDirectory(*Target,true))
	{
		Notify(L(TEXT("Photo requires a writable SDR viewport"),TEXT("保存照片需要 SDR 视口和写入权限")));
		return;
	}
	const FString NamePart=App.bWorkshopTest?TEXT("Photo.png"):
		TEXT("Vesper-")+FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+FGuid::NewGuid().ToString().Left(8)+TEXT(".png");
	Photo=Target/NamePart;
	WasClean=State.bPhoto;
	WasTurning=State.bTurn;
	SetPhotoMode(true);
	SaveStep=0;
	bPhotoDone=false;
}

void FGalleryWorkshop::UpdatePhoto()
{
	if (SaveStep<0 || FScreenshotRequest::IsScreenshotRequested()) return;
	if (SaveStep<6)
	{
		if (++SaveStep==6) FScreenshotRequest::RequestScreenshot(Photo,false,false);
		return;
	}
	bPhotoDone=IFileManager::Get().FileSize(*Photo)>0;
	SaveStep=-1;
	SetPhotoMode(WasClean);
	State.bTurn=WasTurning;
	Notify(bPhotoDone?L(TEXT("Saved to GalleryPhotos"),TEXT("照片已存入 GalleryPhotos")):L(TEXT("Save failed"),TEXT("保存失败")));
	UE_LOG(LogTemp,Display,TEXT("WORKSHOP PHOTO saved=%d"),int32(bPhotoDone));
}

void FGalleryWorkshop::HandleInput()
{
	auto& World=App.S;
	if (!World.Player.IsValid() || !World.Input.IsValid()) return;
	auto Down=[&](const FKey& Key){return World.Player->WasInputKeyJustPressed(Key);};
	if (Down(EKeys::H)) SetPhotoMode(!State.bPhoto);
	if (Down(EKeys::P)) { RequestPhoto(); return; }
	if (Down(EKeys::SpaceBar)) {State.bTurn=!State.bTurn; bRepaint=true;}
	if (Down(EKeys::E)) ToggleExploded();
	if (Down(EKeys::T)) {State.bNames=!State.bNames; bRepaint=true;}
	if (Down(EKeys::B)) ToggleCompare();
	if (Down(EKeys::F)) ToggleProfile();
	if (Down(EKeys::MouseScrollUp) || Down(EKeys::Add)) State.TargetZoom+=.11;
	if (Down(EKeys::MouseScrollDown) || Down(EKeys::Subtract)) State.TargetZoom-=.11;
	if (Down(EKeys::Left) || Down(EKeys::Gamepad_DPad_Left)) Select((State.Slot+2)%4+1);
	if (Down(EKeys::Right) || Down(EKeys::Gamepad_DPad_Right)) Select(State.Slot%4+1);
	if (Down(EKeys::Up) || Down(EKeys::Gamepad_DPad_Up)) SetModule((State.Current().Modules[State.Slot]+2)%3);
	if (Down(EKeys::Down) || Down(EKeys::Gamepad_DPad_Down)) SetModule((State.Current().Modules[State.Slot]+1)%3);
	if (Down(EKeys::One)) SetModule(0);
	if (Down(EKeys::Two)) SetModule(1);
	if (Down(EKeys::Three)) SetModule(2);

	// UI buttons and menu presses belong to DreamGUI. Only orbit when the
	// initial press did not hit a control and left the tap tolerance.
	auto IsOverScene=[&](FVector PixelPosition)
	{
		if (State.bPhoto) return true;
		const double K=FMath::Max(.001,GalleryLayout::Fit(World.Viewport));
		const double X=960.+(PixelPosition.X-World.Viewport.X*.5)/K;
		const double Y=540.+(PixelPosition.Y-World.Viewport.Y*.5)/K;
		return Y>126. && Y<851. && X<1328. &&
			(!bOwnProfiler || X<66. || X>614. || Y<657. || Y>824.);
	};
	const auto* Held=Drag==INDEX_NONE?nullptr:World.Input->FindPointerEventData(Drag);
	if (Drag!=INDEX_NONE && (!Held || !Held->bNowIsTriggerPressed))
	{
		const auto* Up=Finger.Get();
		if (!bDragged && Up && (!Held || Held==Up) && Up->ReleaseTime>=Up->PressTime &&
			!Up->bNowIsTriggerPressed && !Up->bIsDragging && !Up->PressWidget && IsOverScene(Up->PointerPosition) &&
			(App.PointerPosition(Up)-StartPoint).SizeSquared()<81. && !State.bPhoto)
		{
			LastHit=Pick(Up->PointerPosition);
			if (LastHit==GalleryRelic::Frame) SetFinish((State.Current().Finish+1)%6);
			else if (LastHit>0) Select(LastHit);
			if (Zones.IsValid()) Zones->DismissContext();
		}
		Finger.Reset();
		Drag=INDEX_NONE;
	}
	Hover=INDEX_NONE;
	for (const auto& Pair : World.Input->GetPointerEventDataMap())
	{
		auto* P=Pair.Value.Get();
		if (!P || P->PressWidget || (Drag!=INDEX_NONE && Pair.Key!=Drag)) continue;
		if (!P->bNowIsTriggerPressed)
		{
			if (!P->EnterWidget && Hover==INDEX_NONE && !State.bPhoto && IsOverScene(P->PointerPosition)) Hover=Pick(P->PointerPosition);
			continue;
		}
		const auto Now=App.PointerPosition(P);
		if (Drag==INDEX_NONE)
		{
			if (!IsOverScene(P->PressPointerPosition)) continue;
			Drag=Pair.Key;
			Finger=P;
			LastPoint=StartPoint=Now;
			bDragged=false;
		}
		if (!bDragged && (Now-StartPoint).SizeSquared()<81.) break;
		if (!bDragged && Zones.IsValid()) Zones->DismissContext();
		bDragged=true;
		const auto Travel=Now-LastPoint;
		State.Angle-=Travel.X*.225;
		State.Tilt+=Travel.Y*.17;
		State.bTurn=false;
		bRepaint=true;
		LastPoint=Now;
		break;
	}
}

void FGalleryWorkshop::Update(double Delta)
{
	if (!Rig.IsValid()) return;
	if (XR) XR->Update(Delta);
	else if (SaveStep<0) HandleInput();
	UpdateGeometry(Delta);
	UpdateCallouts(Delta);
	UpdateInterface();
	UpdateProfile(Delta);
	UpdatePhoto();
}
