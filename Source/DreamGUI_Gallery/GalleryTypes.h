#pragma once

#include "CoreMinimal.h"
#include "GalleryTypes.generated.h"

UENUM(BlueprintType)
enum class EGallerySpace : uint8
{
	Screen,
	World,
	Split UMETA(DisplayName = "World / Canvas per button")
};

UENUM(BlueprintType)
enum class EGalleryMotion : uint8
{
	Wave,
	Spin,
	Still,
	Color
};
