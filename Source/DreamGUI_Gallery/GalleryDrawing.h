#pragma once

#include "CoreMinimal.h"
#include "Core/Components/DreamRectBlock.h"
#include "Core/Components/DreamText.h"
#include "Core/Components/DreamWidget.h"
#include "Core/DreamUIFontData_BaseObject.h"
#include "Core/DreamUserWidget.h"
#include "GalleryLayout.h"

class UDreamSlider;
class UDreamToggle;
class UDreamTextInput;
class UUIEventTrigger;

namespace GalleryInk
{
	inline const FColor Paper(241, 245, 254);
	inline const FColor Muted(157, 177, 205);
	inline const FColor Dim(111, 133, 167);
	inline const FColor Night(9, 14, 24);
	inline const FColor Surface(17, 26, 42);
	inline const FColor Well(12, 20, 34);
	inline const FColor Edge(42, 57, 79);
	inline const FColor Chip(35, 50, 72);
	inline const FColor Mint(109, 241, 199);
	inline const FColor Sky(86, 190, 255);
	inline const FColor Iris(184, 154, 255);
	inline const FColor Peach(255, 154, 104);
	inline const FColor Sand(255, 221, 133);
	inline const FColor Pink(255, 129, 175);
	inline const FColor Black(10, 18, 28);
	using HAlign = EDreamUITextParagraphHorizontalAlign;
	FColor Mix(FColor A, FColor B, double T);
	FColor Alpha(FColor A, uint8 Opacity);
}

// Design coordinates are local to each parent. Register a completed subtree once,
// then attach the native controls (their constructor registers its own hierarchy).
struct FGalleryDrawing
{
	UDreamWidget* Root = nullptr;
	TWeakObjectPtr<UDreamUIFontData_BaseObject> StrongFont;
	TWeakObjectPtr<UDreamUIFontData_BaseObject> HanFont;
	bool bChinese = false;

	const TCHAR* L(const TCHAR* English, const TCHAR* Chinese) const { return bChinese ? Chinese : English; }
	UDreamWidget* Node(double X, double Y, double W, double H, UDreamWidget* Parent = nullptr);
	UDreamRectBlock* Box(double X, double Y, double W, double H, FColor Fill, float Radius = 0, UDreamWidget* Parent = nullptr);
	UDreamRectBlock* Dot(double X, double Y, double Radius, FColor Color, UDreamWidget* Parent = nullptr);
	UDreamRectBlock* Ring(double X, double Y, double Radius, float Stroke, FColor Color, UDreamWidget* Parent = nullptr);
	UDreamRectBlock* Line(double X, double Y, double X2, double Y2, float Width, FColor Color, UDreamWidget* Parent = nullptr);
	UDreamText* Text(double X, double Y, double Width, float Size, const FString& Caption, FColor Color,
		bool bStrong = false, GalleryInk::HAlign Align = GalleryInk::HAlign::Left, UDreamWidget* Parent = nullptr);
	static void Place(UDreamWidget* Widget, double X, double Y);
	static void Move(UDreamWidget* Widget, double X, double Y);
	static void Border(UDreamRectBlock* Face, FColor Color, float Width = 1);
	static void Ramp(UDreamRectBlock* Face, FColor A, FColor B, float Angle = 140.f);
	static void Write(UDreamText* Label, const FString& Caption);
	static void Scale(UDreamWidget* Widget, double K);
	void Star(double X, double Y, double R, FColor Color, UDreamWidget* Parent = nullptr);
	void Stars(UDreamWidget* Parent, int32 Count, int32 Seed);
	void Mark(double X, double Y);
};
