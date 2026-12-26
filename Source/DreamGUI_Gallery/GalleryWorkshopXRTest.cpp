#include "GalleryWorkshopXR.h"
#include "GalleryWorkshop.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Core/Components/DreamCanvas.h"
#include "Core/DreamUIProfiler.h"
#include "Core/DreamUIFontData_FreeTypeRender.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "DreamXRPointerComponent.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "HAL/FileManager.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// A desktop rendering test using two independently tracked pose components.
// Only the poses and trigger states are supplied. The normal world raycasters
// dispatch widget events, and unclaimed releases use the mesh picker.
void FGalleryWorkshopXR::Preview()
{
	auto& S=Bench.App.S;
	if (S.bRequestExit || S.Step==EGalleryStep::Failed) return;
	auto Check=[&](bool bValid,const TCHAR* Reason)
	{
		if (!bValid && !S.bRequestExit) S.Failure(FString::Printf(TEXT("Workshop XR step %d: %s"),Ticks,Reason));
	};
	if (!Mount.IsValid() || !Hands[0].Override.IsValid() || !Hands[1].Override.IsValid() ||
		!Hands[0].Ray.IsValid() || !Hands[1].Ray.IsValid())
	{
		Check(false,TEXT("both hands and the world panel must exist"));
		return;
	}
	if (Ticks==0)
	{
		Shots=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("WorkshopXR")/FGuid::NewGuid().ToString());
		Check(IFileManager::Get().MakeDirectory(*Shots,true),TEXT("unable to create preview directory"));
	}
	auto Shot=[&](const TCHAR* Name)
	{
		if (!S.bRequestExit) FScreenshotRequest::RequestScreenshot(Shots/Name,false,false);
	};
	auto Target=[&](double X,double Y) {return Mount->GetComponentTransform().TransformPosition(FVector(0.,X-960.,540.-Y));};
	auto Press=[&](int32 At,int32 Index,FVector Aim)
	{
		if (Ticks<At || Ticks>At+11 || S.bRequestExit) return;
		const auto Start=Bench.Eye+FVector(18.,Index?12.:-12.,-12.);
		auto& Hand=Hands[Index];
		Hand.Override->SetWorldLocationAndRotation(Start,(Aim-Start).Rotation());
		if (Ticks==At+5 || Ticks==At+8) Check(Submit(Index,Ticks==At+5),TEXT("XR trigger edge refused"));
		if (Ticks==At+11) Hand.Override->SetWorldRotation(FVector::UpVector.Rotation());
	};
	auto& Kit=Bench.State;
#if WITH_EDITOR
	if (Ticks==36) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
	// This test can advance hundreds of frames per second. Let pending font
	// work finish before reading the framebuffer on a cold start.
	if (Ticks%24==12)
	{
		TArray<UDreamWidget*> Widgets;
		UDreamWidget::CollectChildrenWidgets(Bench.Root,Widgets,true);
		Bench.Collect(Widgets);
		TSet<UDreamUIFontData_FreeTypeRender*> Fonts;
		for (auto* W : Widgets)
			if (auto* Text=Cast<UDreamText>(W->GetVisual()))
				if (auto* Font=Cast<UDreamUIFontData_FreeTypeRender>(Text->GetFont())) Fonts.Add(Font);
		for (auto* Font : Fonts) if (Font->GetPendingAsyncGlyphCount()) Font->WaitForAsyncGlyphs();
	}
	if (Ticks==60)
	{
		Check(Console.IsValid() && Console->GetRootCanvas() && Console->GetRootCanvas()->GetActualRenderMode()==EDreamRenderMode::WorldSpace_DreamUI,TEXT("console is not world space"));
		Check(Hands[0].Ray->GetXRPointerID()!=Hands[1].Ray->GetXRPointerID(),TEXT("hands share a pointer"));
		Check(Bench.ShownLabels==4,TEXT("missing spatial controls"));
		const FVector Pin=Bench.Save->GetWidget()->GetWorldLocation();
		UE_LOG(LogTemp,Display,TEXT("WORKSHOP XR center=%s scale=%s pin=%s expected=%s active=%d"),
			*Console->GetWorldLocation().ToString(),*Console->GetWorldScale().ToString(),*Pin.ToString(),
			*Target(877.,915.5).ToString(),int32(Bench.Save->GetWidget()->GetWidgetActiveInHierarchy()));
		Check(Pin.Equals(Target(877.,915.5),1.),TEXT("world console differs from its mount"));
	}
	if (Ticks==77) Shot(TEXT("Workbench.png"));
	Press(84,0,Target(878.,915.));
	if (Ticks==102) Check(Kit.bSaved,TEXT("left hand could not pin a design"));
	if (Ticks>=108 && Ticks<=119)
	{
		auto* W=Bench.Action(GalleryRelic::Emitter);
		if (!W) {Check(false,TEXT("wing label missing")); return;}
		Press(108,1,W->GetWorldLocation());
	}
	if (Ticks==126) Check(Kit.Slot==GalleryRelic::Emitter,TEXT("right hand could not select a spatial zone"));
	Press(132,1,Target(1521.,501.));
	Press(151,0,Target(1555.,871.));
	if (Ticks==173) Check(Kit.Working.Modules[2]==2 && Kit.Working.Finish==2 && Kit.Saved.Finish==0,TEXT("independent controller edits"));
	Press(180,0,Target(342.,914.));
	if (Ticks==244)
	{
		Check(Kit.bExploded && Kit.Spread>.99 && Bench.ShownLabels==4,TEXT("stable exploded layout"));
		Shot(TEXT("Exploded.png"));
	}
	Press(248,0,Target(342.,914.));
	if (Ticks>=319 && Ticks<=330) Press(319,1,Bench.PartPoint(GalleryRelic::Grip));
	if (Ticks==343)
	{
		Check(Bench.LastHit==4 && Kit.Slot==4,TEXT("controller ray failed to pick the grip"));
		Shot(TEXT("Picked.png"));
	}
	Press(350,1,Target(1180.,915.));
	if (Ticks==371) Check(Kit.bPreview && Kit.Current()==Kit.Saved,TEXT("world comparison control"));
	Press(377,0,Target(1152.,915.));
	Press(398,0,Target(1010.,62.));
	if (Ticks==441)
	{
		Check(!Kit.bPreview && Bench.bOwnProfiler && FDreamUIProfiler::IsRecording() && !FDreamUIProfiler::GetHistory().IsEmpty(),TEXT("world recorder control"));
		Shot(TEXT("Recording.png"));
	}
	Press(449,1,Target(1010.,62.));
	if (Ticks==474) Check(!FDreamUIProfiler::GetWorld(),TEXT("recorder not released"));
	// Independent releases on the same tick must both reach the control tree.
	Press(478,0,Target(1534.,197.));
	Press(478,1,Target(1636.,871.));
	if (Ticks==484) Shot(TEXT("Hands.png"));
	if (Ticks==504)
	{
		Check(Kit.Slot==GalleryRelic::Emitter && Kit.Working.Finish==3,TEXT("simultaneous button releases"));
		if (S.bRequestExit) return;
		UE_LOG(LogTemp,Display,TEXT("WORKSHOP XR PASS hands=2 labels=4 mesh=1 simultaneous=1 dir=%s"),*Shots);
		S.bRequestExit=true;
		S.ExitCountdown=5;
	}
}
