#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GallerySpatialBench.generated.h"

class UCameraComponent;
class UDreamSpatialInteractionComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

/** An editable counterpart to exhibit 09. Its zones and mesh belong to the level. */
UCLASS()
class DREAMGUI_GALLERY_API AGallerySpatialBench : public AActor
{
	GENERATED_BODY()

public:
	AGallerySpatialBench();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bench")
	TObjectPtr<UStaticMeshComponent> Relic;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bench")
	TObjectPtr<UDreamSpatialInteractionComponent> Finishes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bench")
	TObjectPtr<UCameraComponent> Camera;

	/** Enable only on the dedicated example map. Other placements leave the player's camera alone. */
	UPROPERTY(EditAnywhere, Category="Bench")
	bool bDemoView = false;

#if WITH_EDITOR
	/** Generate the sample's editable mesh in a fresh package. The setup script saves it. */
	UFUNCTION(BlueprintCallable, Category="Gallery")
	static UStaticMesh* CreateVesperSample();
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void SelectFinish(FName Zone);
	TWeakObjectPtr<UMaterialInstanceDynamic> Paint;
	TWeakObjectPtr<AActor> PriorCamera;
	FName Applied;
	FString CapturePath;
	int32 Step=0;
	bool bConnected=false;
	bool bCheck=false;
	bool bHadCursor=false;
};
