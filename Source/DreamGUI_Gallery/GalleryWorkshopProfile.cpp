#include "GalleryWorkshop.h"
#include "GalleryShowcase.h"
#include "GallerySession.h"

#include "Core/DreamUIProfiler.h"

const TCHAR* FGalleryWorkshop::ProfileTitle() const
{
	return XR?L(TEXT("Profiler"),TEXT("性能采集")):L(TEXT("Profiler    F"),TEXT("性能采集   F"));
}

void FGalleryWorkshop::CreateProfilePanel()
{
	using namespace GalleryInk;
	auto* Plate=Box(66,657,548,167,FColor(7,19,33,246),16,Controls);
	Monitor=Plate->GetWidget();
	Monitor->SetDisplayName(TEXT("Recorder"));
	Border(Plate,Edge,1.6f);
	Text(21,32,248,19,TEXT("DREAMGUI   /   CPU"),Mint,true,HAlign::Left,Monitor);
	auto* Control=Box(284,13,117,43,Chip,10,Monitor);
	Control->GetWidget()->SetDisplayName(TEXT("PauseRecording"));
	App.Hit(Control,[this]()
	{
		if (!bOwnProfiler || FDreamUIProfiler::GetSessionId()!=ProfileSession) return;
		if (FDreamUIProfiler::IsRecording()) FDreamUIProfiler::Pause();
		else FDreamUIProfiler::Resume();
		StatWait=0.;
	});
	Pause=Text(284,34,117,18,TEXT(""),Paper,true,HAlign::Center,Monitor);
	Pause->GetWidget()->SetDisplayName(TEXT("PauseRecording.Caption"));
	auto* Export=Box(411,13,116,43,Chip,10,Monitor);
	Export->GetWidget()->SetDisplayName(TEXT("ExportFrames"));
	App.Hit(Export,[this]() { ExportProfile(); });
	ExportButton=Text(411,34,116,18,L(TEXT("Export"),TEXT("导出")),Paper,true,HAlign::Center,Monitor);
	ExportButton->GetWidget()->SetDisplayName(TEXT("ExportFrames.Caption"));
	for (int32 I=0; I<32; ++I)
	{
		StatGraph[I]=Box(22+I*15.85,110,12,2,FColor(101,208,201),2,Monitor)->GetWidget();
		StatGraph[I]->SetDisplayName(FString::Printf(TEXT("History.%02d"),I+1));
	}
	ProfileLabel=Text(22,139,505,18,TEXT(""),Muted,false,HAlign::Left,Monitor);
	ProfileLabel->GetWidget()->SetDisplayName(TEXT("RecorderStats"));
	Monitor->SetShown(false);
	Write(ProfileButton,ProfileTitle());
}

void FGalleryWorkshop::ToggleProfile()
{
	if (bOwnProfiler) { CloseProfile(); return; }
	if (FDreamUIProfiler::GetWorld())
	{
		Notify(L(TEXT("A profiler session is already active"),TEXT("已有其他采集会话，请先停止")));
		return;
	}
	if (!FDreamUIProfiler::Start(App.S.Owner.GetWorld(),90,0.))
	{
		Notify(L(TEXT("Capture needs a Development build"),TEXT("请在开发版本中录制")));
		return;
	}
	bOwnProfiler=true;
	ProfileSession=FDreamUIProfiler::GetSessionId();
	ShowProfile();
}

void FGalleryWorkshop::ShowProfile()
{
	if (FDreamUIProfiler::GetSessionId()!=ProfileSession || FDreamUIProfiler::GetWorld()!=App.S.Owner.GetWorld())
	{
		CloseProfile();
		return;
	}
	Monitor->SetShown(true);
	StatWait=0.;
	Write(ProfileButton,L(TEXT("End capture"),TEXT("结束采集")));
}

void FGalleryWorkshop::CloseProfile()
{
	if (bOwnProfiler && FDreamUIProfiler::GetSessionId()==ProfileSession &&
		FDreamUIProfiler::GetWorld()==App.S.Owner.GetWorld()) FDreamUIProfiler::Stop();
	bOwnProfiler=false;
	if (IsValid(Monitor)) Monitor->SetShown(false);
	if (IsValid(ProfileButton)) Write(ProfileButton,ProfileTitle());
}

void FGalleryWorkshop::ExportProfile()
{
	if (!bOwnProfiler || FDreamUIProfiler::GetSessionId()!=ProfileSession) return;
	if (!FDreamUIProfiler::ExportJson(HistoryPath))
	{
		Notify(L(TEXT("No frames ready to export"),TEXT("尚无可导出的帧")));
		return;
	}
	Notify(L(TEXT("Saved to DreamGUI/Profiler"),TEXT("已导出到 DreamGUI/Profiler")));
	UE_LOG(LogTemp,Display,TEXT("WORKSHOP EXPORT frames=%d file=%s"), FDreamUIProfiler::GetHistory().Num(),*HistoryPath);
}

void FGalleryWorkshop::UpdateProfile(double Delta)
{
	if (!bOwnProfiler || (StatWait-=Delta)>0.) return;
	StatWait=.10;
	if (FDreamUIProfiler::GetSessionId()!=ProfileSession || FDreamUIProfiler::GetWorld()!=App.S.Owner.GetWorld())
	{
		CloseProfile();
		return;
	}
	Write(Pause,FDreamUIProfiler::IsRecording()?L(TEXT("Pause"),TEXT("暂停")):L(TEXT("Resume"),TEXT("继续")));
	const auto& History=FDreamUIProfiler::GetHistory();
	if (History.IsEmpty()) { Write(ProfileLabel,L(TEXT("Capturing..."),TEXT("正在采样"))); return; }
	double Peak=.25;
	for (int32 I=FMath::Max(0,History.Num()-32); I<History.Num(); ++I)
		Peak=FMath::Max(Peak,History[I]->TickMs);
	for (int32 I=0; I<32; ++I)
	{
		const int32 At=History.Num()-32+I;
		const double Ms=History.IsValidIndex(At)?History[At]->TickMs:0.;
		const double H=FMath::Max(2.,48.*Ms/Peak);
		auto* Bar=StatGraph[I];
		Bar->SetSizeDelta({12.,H});
		Place(Bar,22+I*15.85,113.-H);
		Bar->GetVisual()->SetColor(Ms>2.?GalleryInk::Peach:GalleryInk::Mint);
	}
	const auto& Sample=*History.Last();
	Write(ProfileLabel,FString::Printf(TEXT("%.3f ms    /    %d %s    /    %d %s"),Sample.TickMs,Sample.Canvases.Num(),
		L(TEXT("canvases"),TEXT("画布")),Sample.Batches.Num(),L(TEXT("batches"),TEXT("批次"))));
}
