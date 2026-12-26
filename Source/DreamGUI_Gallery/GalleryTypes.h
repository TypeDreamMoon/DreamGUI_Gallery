#pragma once

#include "CoreMinimal.h"
#include "GalleryTypes.generated.h"

UENUM(BlueprintType)
enum class EGalleryPage : uint8
{
	Home,
	Buttons UMETA(DisplayName = "01 - 10,000 Buttons"),
	Flight UMETA(DisplayName = "02 - Flight deck"),
	Motion UMETA(DisplayName = "03 - Motion lab"),
	Signals UMETA(DisplayName = "04 - Signal atlas"),
	Type UMETA(DisplayName = "05 - Type studio"),
	Cargo UMETA(DisplayName = "06 - Cargo bay"),
	Harbor UMETA(DisplayName = "07 - Beacon Bay (3D)"),
	Studio UMETA(DisplayName = "08 - Automobile showroom"),
	Workshop UMETA(DisplayName = "09 - Weapon workshop")
};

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
