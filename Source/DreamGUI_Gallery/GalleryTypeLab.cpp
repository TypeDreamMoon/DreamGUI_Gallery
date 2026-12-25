#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Core/DreamUIFontData_FreeTypeRender.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#include "Controls/DreamSlider.h"
#include "Controls/DreamTextInput.h"
#include "Controls/DreamToggle.h"

void FGalleryShowcase::TypeLab()
{
	using namespace GalleryInk;
	const FColor Pages[] = { FColor(255, 226, 154), FColor(151, 226, 199), FColor(190, 183, 250) };
	const FColor Solids[] = { FColor(33, 29, 56), FColor(12, 53, 52), FColor(43, 32, 92) };
	const FColor Accents[] = { FColor(245, 93, 52), FColor(28, 128, 96), FColor(100, 63, 203) };
	const FColor PageInk = Solids[Print.Palette], Sheet = Pages[Print.Palette], Spot = Accents[Print.Palette];
	auto* Poster = Box(72, 216, 1196, 744, Sheet, 0)->GetWidget();
	Text(54, 57, 640, 22, TEXT("DG    /    PRINT SERIES      05"), PageInk, true, HAlign::Left, Poster);
	Text(720, 57, 419, 22, TEXT("S   T   U   D   Y        0   3"), PageInk, true, HAlign::Right, Poster);
	Box(54, 88, 1088, 2, PageInk, 0, Poster);

	// A print made entirely of text, lines and gradients. Its registration marks
	// are also the bounds of the editable type area.
	auto* Headline = Text(55, 229, 1086, 177, Print.Headline, PageInk, false, HAlign::Center, Poster);
	Headline->SetBestFit(true);
	Headline->SetBestFitMinSize(34);
	Headline->SetAutoWrapText(false);
	Headline->SetParagraphHorizontalAlignment(Print.Align == 0 ? HAlign::Left : Print.Align == 1 ? HAlign::Center : HAlign::Right);
	Box(54, 357, 1088, 2, PageInk, 0, Poster);
	for (int32 I = 0; I < 33; ++I)
	{
		const double T = I / 32.;
		const double X = 70 + T * 689.;
		const double H = 70 + 181 * FMath::Pow(FMath::Sin(T * 3.14159), 1.45);
		Box(X, 525 - H*.5, 10 + 5*T, H, Mix(PageInk, Spot, T), 6, Poster)->GetWidget()->SetRenderTransformAngle(float(-28 + 66*T));
	}
	Dot(966, 526, 139, Spot, Poster);
	for (int32 I = 0; I < 10; ++I)
	{
		const double Offset = (I-4.5)*24.;
		const double H = FMath::Sqrt(139. * 139. - Offset*Offset);
		Box(966+Offset, 526-H, 2.5, H*2., Sheet, 0, Poster);
	}
	Line(792, 649, 1138, 402, 10, PageInk, Poster);
	Dot(1087, 438, 22, PageInk, Poster);
	Dot(1087, 438, 9, Sheet, Poster);
	Text(55, 695, 670, 21, L(TEXT("LETTERING     /     LIVE COMPOSITION"), TEXT("字形实验    /    实时排版")), PageInk, true, HAlign::Left, Poster);
	for (int32 I = 0; I < 28; ++I)
		Box(944 + I*7, 678, I%3 == 0 ? 5 : 2, 28, PageInk, 0, Poster);

	Box(1296, 216, 552, 744, Surface, 26);
	Text(1340, 274, 400, 30, L(TEXT("Headline"), TEXT("海报标题")), Paper, true);
	auto* Limit = Text(1660, 274, 144, 22, TEXT(""), Muted, false, HAlign::Right);
	TextField(1340, 320, 464);
	Text(1340, 447, 320, 23, L(TEXT("Type size"), TEXT("字号")), Muted);
	auto* PointSize = Text(1570, 447, 234, 23, TEXT(""), Sand, true, HAlign::Right);
	Slider(0, 1332, 469, 481, 44.f, 201.f, Print.Size, Sand);
	Text(1340, 575, 350, 24, L(TEXT("Bold"), TEXT("粗体")), Paper, true);
	Toggle(1754, 544, Print.bBold, Sand);
	const TCHAR* Position[] = { L(TEXT("Left"), TEXT("左对齐")), L(TEXT("Centre"), TEXT("居中")), L(TEXT("Right"), TEXT("右对齐")) };
	for (int32 I = 0; I < 3; ++I)
	{
		Choice(1340 + I*159, 638, 146, 60, Position[I], Print.Align == I, [this, I]() { Print.Align = I; bRebuild = true; });
		auto* Pick = Box(1340 + I*159, 748, 146, 61, Pages[I], 12);
		if (Print.Palette == I) Border(Pick, Paper, 4);
		Dot(1413 + I*159, 778, 16, Accents[I]);
		Hit(Pick, [this, I]() { Print.Palette = I; bRebuild = true; });
	}
	Button(1340, 848, 218, 64, L(TEXT("New title"), TEXT("换个标题")), [this]()
	{
		if (!Field) return;
		const FString NextText = Print.Headline == TEXT("ORBIT") ? TEXT("ECLIPSE") :
			Print.Headline == TEXT("ECLIPSE") ? TEXT("星际漫游") : TEXT("ORBIT");
		Field->SetText(NextText);
	}, Chip, Paper, 22);
	auto* Export = Button(1571, 848, 233, 64, L(TEXT("Export PNG"), TEXT("导出 PNG")), [this]()
	{
		if (PrintWait < 0 && !FScreenshotRequest::IsScreenshotRequested())
		{
			PrintWait = 0;
			bPrintSaved = false;
			PrintFile.Reset();
		}
	}, Sand, Black, 22);
	auto* Status = Text(1322, 937, 500, 17, TEXT(""), Muted, false, HAlign::Center);
	const TWeakObjectPtr<UDreamUIFontData_BaseObject> Regular = LoadObject<UDreamUIFontData_BaseObject>(nullptr, TEXT("/DreamGUI/DefaultFont_DistanceField.DefaultFont_DistanceField"));
	Animate.Add([this, Headline, Limit, PointSize, Regular, Status, Export](double)
	{
		if (!Field || !Switch || !Faders[0]) return;
		Print.Headline = Field->GetText();
		Print.Size = Faders[0]->GetValue();
		Print.bBold = Switch->GetIsOn();
		const bool bNeedsHan = !Print.Headline.IsEmpty() && !FCString::IsPureAnsi(*Print.Headline);
		if (bNeedsHan && HanFont.IsValid()) Headline->SetFont(HanFont.Get());
		else if (Print.bBold && StrongFont.IsValid()) Headline->SetFont(StrongFont.Get());
		else if (Regular.IsValid()) Headline->SetFont(Regular.Get());
		Headline->SetFontStyle(Print.bBold && bNeedsHan ? EDreamUITextFontStyle::Bold : EDreamUITextFontStyle::None);
		Headline->SetFontSize(Print.Size);
		Write(Headline, Print.Headline);
		Write(Limit, FString::Printf(TEXT("%d / 18"), Print.Headline.Len()));
		Write(PointSize, FString::Printf(TEXT("%.0f px"), Print.Size));
		UpdatePrint(Headline, Status, Export);
	});
}

void FGalleryShowcase::UpdatePrint(UDreamText* Headline, UDreamText* Status, UDreamText* Export)
{
	// Request just the printed area of the game render target. This does not
	// capture Slate or the desktop and does not take ownership of a global delegate.
	if (PrintWait >= 0 && PrintFile.IsEmpty())
	{
		Write(Export, L(TEXT("Preparing ..."), TEXT("准备中 ...")));
		auto* Font = Cast<UDreamUIFontData_FreeTypeRender>(Headline->GetFont());
		if (Font && Font->GetPendingAsyncGlyphCount() > 0)
		{
			PrintWait = 0;
			return;
		}
		if (++PrintWait < 4 || FScreenshotRequest::IsScreenshotRequested()) return;
		auto* Client = S.Owner.GetWorld()->GetGameViewport();
		auto* Viewport = Client ? Client->Viewport : nullptr;
		const bool bSDR = Viewport && !Viewport->GetSceneHDREnabled();
		const FIntPoint Pixels = Viewport ? Viewport->GetRenderTargetTextureSizeXY() : FIntPoint::ZeroValue;
		const double K = GalleryLayout::Fit(Pixels);
		auto Point = [Pixels, K](double X, double Y)
		{
			return FIntPoint(FMath::RoundToInt(Pixels.X*.5 + K*(X-960.)), FMath::RoundToInt(Pixels.Y*.5 + K*(Y-540.)));
		};
		const FIntRect Crop(Point(72, 216), Point(1268, 960));
		const FString Folder = bTest ? Shots : FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("GalleryPrints"));
		if (bSDR && !Crop.IsEmpty() && FIntRect(0, 0, Pixels.X, Pixels.Y).Contains(Crop)
			&& IFileManager::Get().MakeDirectory(*Folder, true))
		{
			const FString Leaf = bTest ? TEXT("05-Poster.png") :
				FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT("-") + FGuid::NewGuid().ToString().Left(8) + TEXT(".png");
			PrintFile = Folder / Leaf;
			FScreenshotRequest::RequestScreenshot(PrintFile, false, false, false, Crop, true);
			UE_LOG(LogTemp, Display, TEXT("EXHIBIT PRINT requested %dx%d"), Crop.Width(), Crop.Height());
			return;
		}
		PrintWait = -1;
		PrintMessageUntil = Age + 3.;
	}
	else if (PrintWait >= 0 && !FScreenshotRequest::IsScreenshotRequested())
	{
		bPrintSaved = IFileManager::Get().FileSize(*PrintFile) > 0;
		PrintWait = -1;
		PrintMessageUntil = Age + 3.;
		UE_LOG(LogTemp, Display, TEXT("EXHIBIT PRINT saved=%d"), int32(bPrintSaved));
	}
	if (PrintWait < 0)
	{
		Write(Export, L(TEXT("Export PNG"), TEXT("导出 PNG")));
		Write(Status, Age < PrintMessageUntil ? bPrintSaved ?
			L(TEXT("Saved to GalleryPrints"), TEXT("导出成功，见 GalleryPrints 目录")) :
			L(TEXT("Export failed. Use an SDR viewport."), TEXT("导出失败，请使用 SDR 视口")) :
			TEXT("Saved / GalleryPrints"));
	}
}
