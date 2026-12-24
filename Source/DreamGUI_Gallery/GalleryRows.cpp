#include "GallerySession.h"

#include "Core/DreamUIManager.h"
#include "Core/DreamUIDataAsTexture.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "UObject/UObjectHash.h"

void FGallerySession::SetupRowBatching()
{
	UDreamUIManagerWorldSubsystem* UI = UDreamUIManagerWorldSubsystem::GetInstance(Owner.GetWorld());
	if (!UI) return;
	Manager = UI;
	// The row store belongs to this world. Match its public texture once, after the first
	// RectBlock has registered. Do not create a replacement or touch any asset's own rows.
	UTexture* Texture = UI->GetBuiltInRectBlockRowsTexture();
	if (!Texture) return;
	ForEachObjectWithOuter(UI, [this, Texture](UObject* Object)
	{
		UDreamUIDataAsTexture* Store = Cast<UDreamUIDataAsTexture>(Object);
		if (Store && Store->GetDataTexture() == Texture) RowsBuffer = Store;
	}, EGetObjectsFlags::None);
	if (!RowsBuffer.IsValid()) return;
	BatchBegin = UI->GetOnBeforeRootCanvasesUpdate().AddSP(AsShared(), &FGallerySession::BeginRows);
	BatchEnd = FWorldDelegates::OnWorldPostActorTick.AddSP(AsShared(), &FGallerySession::EndRows);
}

void FGallerySession::BeginRows()
{
	// The opt-in experiment is confined to this gallery world. Never end a batch
	// a different owner opened (including future versions of the plugin).
	if (!bBatchRows || bOpenedBatch || !RowsBuffer.IsValid() || RowsBuffer->GetIsBatchUpdateMode()) return;
	RowsBuffer->PrepareForBatchUpdate();
	bOpenedBatch = true;
}

void FGallerySession::EndRows(UWorld* World, ELevelTick TickType, float DeltaSeconds)
{
	if (!bOpenedBatch || World != Owner.GetWorld()) return;
	bOpenedBatch = false;
	if (RowsBuffer.IsValid() && RowsBuffer->GetIsBatchUpdateMode())
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(Gallery_FlushRectRows);
		RowsBuffer->Flush();
		++FlushCount;
	}
}

void FGallerySession::StopRowBatching()
{
	if (Manager.IsValid()) Manager->GetOnBeforeRootCanvasesUpdate().Remove(BatchBegin);
	FWorldDelegates::OnWorldPostActorTick.Remove(BatchEnd);
	EndRows(Owner.GetWorld(), LEVELTICK_All, 0);
}
