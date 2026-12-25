#pragma once

#include "CoreMinimal.h"

namespace GalleryLayout
{
	inline constexpr int32 Columns = 125;
	inline constexpr int32 Rows = 80;
	inline constexpr int32 Count = Rows * Columns;
	static_assert(Count == 10000);

	// The spatial viewer publishes two rows at a time. Only the current band needs
	// to re-batch as more rows arrive. The three timed desktop layouts are unchanged.
	inline constexpr int32 SpatialRowsPerTick = 2;
	inline constexpr int32 SpatialBandRows = 8;
	inline constexpr int32 SpatialBandCount = Rows / SpatialBandRows;
	static_assert(Rows % SpatialBandRows == 0 && SpatialBandRows % SpatialRowsPerTick == 0);

	inline constexpr double Pitch = 11.2;
	inline constexpr double Left = 42.0;
	inline constexpr double Top = 116.0;
	inline constexpr double Width = Pitch * Columns;
	inline constexpr double Height = Pitch * Rows;
	inline constexpr double DesignW = 1920.0;
	inline constexpr double DesignH = 1080.0;

	inline FVector2D Centre()
	{
		return FVector2D(Left + Width * .5 - DesignW * .5, DesignH * .5 - Top - Height * .5);
	}

	inline FVector2D At(int32 Index)
	{
		return FVector2D((Index % Columns - (Columns - 1) * .5) * Pitch,
			((Rows - 1) * .5 - Index / Columns) * Pitch);
	}

	inline double Fit(FIntPoint Size)
	{
		return FMath::Min(Size.X / DesignW, Size.Y / DesignH);
	}

	inline FVector Pixel(int32 Index, FIntPoint Size)
	{
		const FVector2D XY = (At(Index) + Centre()) * Fit(Size);
		return FVector(Size.X * .5 + XY.X, Size.Y * .5 - XY.Y, 0);
	}
}
