#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GalleryTypes.h"
#include "GalleryButtonWall.generated.h"

class UDreamWidget;
struct FGallerySession;

UCLASS()
class DREAMGUI_GALLERY_API AGalleryGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGalleryGameMode();
};

/** Map 01. The authored actor owns the runtime button trees and their measurement session. */
UCLASS()
class DREAMGUI_GALLERY_API AGalleryButtonWall : public AActor
{
	GENERATED_BODY()

public:
	AGalleryButtonWall();

	/** Interactive entry point. Automated runs and the headset own their own startup. */
	UPROPERTY(EditAnywhere, Category = "Gallery")
	EGalleryPage InitialExhibit = EGalleryPage::Home;

	/** Navigate on the next tick so input dispatch can finish on the old tree. */
	UFUNCTION(BlueprintCallable, Category = "Gallery")
	void ShowExhibit(EGalleryPage Destination);

	UFUNCTION(BlueprintPure, Category = "Gallery")
	EGalleryPage GetCurrentExhibit() const;

	UPROPERTY(EditAnywhere, Category = "Gallery")
	EGallerySpace StartSpace = EGallerySpace::Screen;

	UPROPERTY(EditAnywhere, Category = "Gallery")
	EGalleryMotion StartMotion = EGalleryMotion::Wave;

	UPROPERTY(EditAnywhere, Category = "Gallery", meta = (ClampMin = "10", ClampMax = "6000"))
	int32 SampleFrames = 180;

	UPROPERTY(EditAnywhere, Category = "Gallery", meta = (ClampMin = "5", ClampMax = "1200"))
	int32 WarmupFrames = 45;

	/** Batch writes to DreamGUI's existing world-owned rectangle texture across this gallery's canvas update. */
	UPROPERTY(EditAnywhere, Category = "Gallery")
	bool bBatchRectWrites = true;

	/** Display a perspective tilt in the interactive viewer. Automated measurements are front-on. */
	UPROPERTY(EditAnywhere, Category = "Gallery")
	bool bTiltWorld = false;

	UFUNCTION(BlueprintCallable, Category = "Gallery")
	void SelectSpace(EGallerySpace NewSpace);

	UFUNCTION(BlueprintCallable, Category = "Gallery")
	void SelectMotion(EGalleryMotion NewMotion);

	UFUNCTION(BlueprintCallable, Category = "Gallery")
	void ToggleComparison();

	UFUNCTION(BlueprintPure, Category = "Gallery")
	int32 GetButtonCount() const;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	friend struct FGallerySession;
	friend struct FGalleryShowcase;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UDreamWidget>> CanvasRoots;

	UPROPERTY(Transient)
	TObjectPtr<UDreamWidget> Overlay;

	TSharedPtr<FGallerySession> Session;
};
