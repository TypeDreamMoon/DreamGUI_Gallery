#include "GallerySession.h"

#include "Core/DreamUIManager.h"
#include "Engine/World.h"

void FGallerySession::SetupRowBatching()
{
	if (auto* UI = UDreamUIManagerWorldSubsystem::GetInstance(Owner.GetWorld()))
	{
		Manager = UI;
		PreviousBatchOverride = UI->GetRectRowBatchingOverride();
		UI->SetRectRowBatchingOverride(bBatchRows);
	}
}

void FGallerySession::StopRowBatching()
{
	if (Manager.IsValid()) Manager->SetRectRowBatchingOverride(PreviousBatchOverride);
	Manager.Reset();
}
