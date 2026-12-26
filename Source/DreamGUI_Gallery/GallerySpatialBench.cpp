#include "GallerySpatialBench.h"
#include "GalleryWorkshop.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/DreamUserWidget.h"
#include "Engine/World.h"
#include "Event/DreamUIInputSubsystem.h"
#include "Event/DreamUIInputUser.h"
#include "Extensions/DreamSpatialInteractionComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace BenchFinishes
{
	constexpr int32 Count=4;
	const int32 Swatches[Count]={0,2,3,4};
	const TCHAR* const Keys[Count]={TEXT("Moonstone"),TEXT("Verdigris"),TEXT("Solar"),TEXT("Iris")};
}

AGallerySpatialBench::AGallerySpatialBench()
{
	PrimaryActorTick.bCanEverTick=true;
	Relic=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Vesper"));
	SetRootComponent(Relic);
	Relic->SetCastShadow(false);
	Relic->SetCanEverAffectNavigation(false);
	Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("BenchCamera"));
	Camera->SetupAttachment(Relic);
	Camera->SetRelativeLocation(FVector(-460.,0.,0.));
	Camera->SetFieldOfView(55.f);
	Camera->bConstrainAspectRatio=false;
	Finishes=CreateDefaultSubobject<UDreamSpatialInteractionComponent>(TEXT("Finishes"));
	Finishes->SetupAttachment(Relic);
	for (int32 I=0; I<BenchFinishes::Count; ++I)
	{
		auto& Zone=Finishes->Zones.AddDefaulted_GetRef();
		Zone.Id=Zone.Action=FName(BenchFinishes::Keys[I]);
		Zone.Label=FText::FromName(Zone.Id);
		Zone.Size=FVector2D(206.,62.);
		Zone.Anchor.LocalPosition=FVector(-45.,I%2?127.:-127.,I<2?65.:-65.);
		Zone.Anchor.Scale3D=FVector(.31);
		Zone.Color=FLinearColor::FromSRGBColor(FGalleryWorkshop::Tint(BenchFinishes::Swatches[I]));
	}
}

void AGallerySpatialBench::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode()==NM_DedicatedServer) { SetActorTickEnabled(false); return; }
	Paint=Relic->CreateDynamicMaterialInstance(0);
	Finishes->OnZoneActivatedNative.AddUObject(this,&AGallerySpatialBench::SelectFinish);
	bCheck=bDemoView && !GIsEditor && FParse::Param(FCommandLine::Get(),TEXT("GalleryDesignerTest"));
}

void AGallerySpatialBench::SelectFinish(FName Id)
{
	if (!Paint.IsValid()) return;
	const auto* Zone=Finishes->Zones.FindByPredicate([Id](const FDreamSpatialZone& Entry) {return Entry.Id==Id;});
	if (!Zone) return;
	const FName Command=Zone->Action.IsNone()?Id:Zone->Action;
	for (int32 I=0; I<BenchFinishes::Count; ++I)
	{
		if (Command!=FName(BenchFinishes::Keys[I])) continue;
		const int32 Index=BenchFinishes::Swatches[I];
		Paint->SetVectorParameterValue(TEXT("Pigment"),FLinearColor::FromSRGBColor(FGalleryWorkshop::Tint(Index)));
		Paint->SetVectorParameterValue(TEXT("Spark"),FLinearColor::FromSRGBColor(FGalleryWorkshop::Glow(Index)));
		Applied=Command;
		break;
	}
}

void AGallerySpatialBench::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	auto* Player=GetWorld()->GetFirstPlayerController();
	auto* Events=UDreamUIInputSubsystem::Get(GetWorld());
	if (!Player || !Events) return;
	if (!bConnected)
	{
		Events->EnsureInteractionForPlayer(0,EDreamInteractionKind::World);
		bConnected=true;
		if (bDemoView)
		{
			PriorCamera=Player->GetViewTarget();
			bHadCursor=Player->bShowMouseCursor;
			Player->SetViewTarget(this);
			Player->SetShowMouseCursor(!bCheck);
			FInputModeGameAndUI Mode;
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false);
			Player->SetInputMode(Mode);
		}
	}
	if (!bCheck) { SetActorTickEnabled(false); return; }
	// Use the same projected pointer path as a person clicking the placed
	// components. A saved level with missing labels or broken input fails.
	auto Fail=[]()
	{
		UE_LOG(LogTemp,Error,TEXT("DESIGNER BENCH FAIL"));
		FPlatformMisc::RequestExitWithStatus(false,2);
	};
	auto* User=Events->GetOrCreateUser(0);
	if (!User || !Paint.IsValid() || !Relic->GetStaticMesh() || !Finishes->ResolveTarget())
	{
		Fail();
		return;
	}
	constexpr int32 Pointer=7371;
	if (!Step)
	{
		CapturePath=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("DesignerTour")/FGuid::NewGuid().ToString());
		if (!IFileManager::Get().MakeDirectory(*CapturePath,true)) { Fail(); return; }
	}
	++Step;
	if (Step>=90 && Step<210)
	{
		const int32 Index=(Step-90)/30;
		const int32 Phase=(Step-90)%30;
		const FName Id(BenchFinishes::Keys[Index]);
		auto* Label=Finishes->GetZoneWidget(Id);
		FVector2D At;
		if (!Label || !Player->ProjectWorldLocationToScreen(Label->GetWorldLocation(),At,false))
		{
			Fail();
			return;
		}
		if (Phase==0) User->MovePointer(Pointer,FVector(At,0.));
		if (Phase==1 || Phase==2)
			User->QueuePointerButton(Pointer,FVector(At,0.),Phase==1,EDreamUIMouseButtonType::Left,false);
		if (Phase==4) User->MovePointer(Pointer,FVector(-200.,-200.,0.));
		if (Phase==12 && Applied!=Id) { Fail(); return; }
		if (Phase==20)
			FScreenshotRequest::RequestScreenshot(CapturePath/FString::Printf(TEXT("Bench-%s.png"),*Id.ToString()),false,false);
	}
	if (Step==226)
	{
		User->RetirePointer(Pointer);
		SetActorTickEnabled(false);
		UE_LOG(LogTemp,Display,TEXT("DESIGNER BENCH PASS actions=4 dir=%s"),*CapturePath);
		FPlatformMisc::RequestExit(false);
	}
}

void AGallerySpatialBench::EndPlay(const EEndPlayReason::Type Reason)
{
	Finishes->OnZoneActivatedNative.RemoveAll(this);
	if (bDemoView && bConnected)
	{
		auto* Player=GetWorld()->GetFirstPlayerController();
		if (Player && Player->GetViewTarget()==this)
		{
			if (PriorCamera.IsValid()) Player->SetViewTarget(PriorCamera.Get());
			Player->SetShowMouseCursor(bHadCursor);
			if (!bHadCursor) Player->SetInputMode(FInputModeGameOnly());
		}
	}
	Super::EndPlay(Reason);
}
