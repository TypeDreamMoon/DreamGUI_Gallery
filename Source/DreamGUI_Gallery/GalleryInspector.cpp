#include "GalleryShowcase.h"
#include "GalleryInspection.h"
#include "GallerySession.h"

#include "Controls/DreamSlider.h"
#include "Controls/DreamTextInput.h"
#include "Controls/DreamToggle.h"
#include "Core/Components/DreamCanvas.h"
#include "Event/DreamPointerEventData.h"
#include "Event/DreamUIInputUser.h"
#include "Interaction/UIEventTrigger.h"

void FGalleryShowcase::BeginInspection()
{
	TArray<UDreamWidget*> Widgets;
	UDreamWidget::CollectChildrenWidgets(Root, Widgets, true);
	if (WorldDisplay.IsValid())
	{
		TArray<UDreamWidget*> WorldNodes;
		UDreamWidget::CollectChildrenWidgets(WorldDisplay.Get(), WorldNodes, true);
		Widgets.Append(WorldNodes);
	}
	if (Harbor) Harbor->Collect(Widgets);
	if (Studio) Studio->Collect(Widgets);
	if (Inspection) Inspection->Collect(Widgets);
	if (Workshop) Workshop->Collect(Widgets);
	InspectedNodes = Widgets.Num();
	InspectStart = FPlatformTime::Seconds();
	InspectFrames = 0;
	InspectStats = DreamUIRenderStats::TakeSnapshot(false);
	LastTarget.Reset();
	UpdateInspection(true);
}

void FGalleryShowcase::UpdateInspection(bool bFirst)
{
	if (!bInspect || !InfoLeft || !InfoRight || !S.Input.IsValid()) return;
	const double Now = FPlatformTime::Seconds();
	++InspectFrames;
	if (bFirst || Now - InspectStart >= .25 || (bTest && InspectFrames == 32))
	{
		using namespace DreamUIRenderStats;
		const auto Current = TakeSnapshot(false);
		const int32 Slot = int32(ECounter::BatchesRecorded);
		const double Draws = double(Current.Counters[Slot] - InspectStats.Counters[Slot]) / InspectFrames;
		const double Ms = (Now - InspectStart)*1000. / InspectFrames;
		if (bFirst)
			Write(InfoLeft, bChinese ? FString::Printf(TEXT("%d 个节点    /    正在采样"), InspectedNodes) :
				FString::Printf(TEXT("%d nodes    /    Sampling"), InspectedNodes));
		else
			Write(InfoLeft, bChinese ?
				FString::Printf(TEXT("%d 个节点       UI 批次  %.1f       帧间隔  %.2f ms"), InspectedNodes, Draws, Ms) :
				FString::Printf(TEXT("%d nodes       UI batches  %.1f       Frame  %.2f ms"), InspectedNodes, Draws, Ms));
		InspectStart = Now;
		InspectFrames = 0;
		InspectStats = Current;
	}
	UDreamWidget* Target = nullptr;
	for (const auto& Pair : S.Input->GetPointerEventDataMap())
	{
		const UDreamPointerEventData* Pointer = Pair.Value.Get();
		if (!Pointer || !IsValid(Pointer->EnterWidget.Get())) continue;
		Target = Pointer->EnterWidget.Get();
		if (Pointer->bIsDragging || Pair.Key == 7367) break;
	}
	if (Target == LastTarget.Get() && !bFirst && !LastTarget.IsStale()) return;
	LastTarget = Target;
	if (!Target)
	{
		Write(InfoRight, L(TEXT("Point to a control to inspect its type and dimensions."), TEXT("指向控件，查看它的类型和尺寸。")));
		return;
	}
	const UDreamWidget* Component = Target;
	// A slider hit is often its handle. Prefer the public control to its private part.
	for (const UDreamWidget* It = Target; It; It = It->GetParent())
		if (It->IsA<UDreamUserWidget>()) { Component = It; break; }
	FString Kind = Component->GetClass()->GetName();
	if (Component == Target && Target->GetComponent<UUIEventTrigger>()) Kind = TEXT("UIEventTrigger");
	else if (Component == Target && !Target->IsA<UDreamUserWidget>() && Target->GetVisual()) Kind = Target->GetVisual()->GetClass()->GetName();
	const bool bWorld = Component->GetRootCanvas() && Component->GetRootCanvas()->GetActualRenderMode() == EDreamRenderMode::WorldSpace_DreamUI;
	Write(InfoRight, FString::Printf(TEXT("%s    /    %s    /    %.0f x %.0f"),
		bWorld ? TEXT("WORLD") : TEXT("SCREEN"), *Kind, Component->GetWidth(), Component->GetHeight()));
}
