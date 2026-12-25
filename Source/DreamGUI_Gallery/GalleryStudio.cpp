#include "GalleryShowcase.h"
#include "GalleryInspection.h"
#include "GallerySession.h"

#include "Core/Components/DreamCanvas.h"
#include "DreamUIBPLibrary.h"
#include "Event/DreamPointerEventData.h"
#include "Event/DreamUIInputUser.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/UIEventTrigger.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FGalleryShowcase::SaveStudioPhoto()
{
	if (!Studio || Studio->SaveFrame>=0 || Car.bPhoto || FScreenshotRequest::IsScreenshotRequested()) return;
	const auto* Client=S.Owner.GetWorld()->GetGameViewport();
	const auto* Viewport=Client?Client->Viewport:nullptr;
	const FString Folder=(bStudioTest || bLabTest)?Shots:FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("GalleryPhotos"));
	if (!Viewport || Viewport->GetSceneHDREnabled() || !IFileManager::Get().MakeDirectory(*Folder,true))
	{
		Studio->bSaved=false;
		Studio->NoticeUntil=Age+3.;
		return;
	}
	const FString Name=(bStudioTest || bLabTest)?TEXT("Photo.png"):
		TEXT("AuraGT-")+Car.PaintColor().ToHex().Left(6)+TEXT("-")+FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+
		TEXT("-")+FGuid::NewGuid().ToString().Left(8)+TEXT(".png");
	Studio->PhotoFile=Folder/Name;
	Studio->SaveFrame=0;
	Car.bPhoto=true;
	bRebuild=true;
}

void FGalleryShowcase::UpdateStudioPhoto()
{
	if (!Studio || Studio->SaveFrame<0 || FScreenshotRequest::IsScreenshotRequested()) return;
	if (Studio->SaveFrame<4)
	{
		if (++Studio->SaveFrame==4)
			FScreenshotRequest::RequestScreenshot(Studio->PhotoFile,false,false);
		return;
	}
	Studio->bSaved=IFileManager::Get().FileSize(*Studio->PhotoFile)>0;
	Studio->SaveFrame=-1;
	Studio->NoticeUntil=Age+3.;
	Car.bPhoto=false;
	bRebuild=true;
	UE_LOG(LogTemp,Display,TEXT("STUDIO PHOTO saved=%d"),Studio->bSaved);
}


void FGalleryShowcase::StudioInput(double Delta)
{
	if (!Studio || !S.Player.IsValid() || !S.Input.IsValid()) return;
	auto Down=[&](const FKey& K) { return S.Player->WasInputKeyJustPressed(K); };
	auto Hold=[&](const FKey& K) { return S.Player->IsInputKeyDown(K)?1.:0.; };
	const FKey PaintKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
	for (int32 I=0; I<UE_ARRAY_COUNT(PaintKeys); ++I)
		if (Down(PaintKeys[I]))
		{
			if (Inspection && Inspection->bOpen) Inspection->SelectColor(I);
			else if (Car.bLab && !Car.bWave) Car.BeginWave(I,{-152.,0.,65.});
			else if (!Car.bLab) Car.Color=I;
		}
	if (Inspection && Down(EKeys::E)) Inspection->ToggleExplosion();
	if (Car.bLab && Down(EKeys::T)) Car.bGuides=!Car.bGuides;
	if (Down(EKeys::L)) Car.bLights=!Car.bLights;
	if (Down(EKeys::O))
	{
		Car.bExplode=false;
		Car.bDoors=!Car.bDoors;
	}
	if (Down(EKeys::M)) Car.bSatin=!Car.bSatin;
	if (Down(EKeys::SpaceBar)) Car.bSpin=!Car.bSpin;
	if (Down(EKeys::MouseScrollUp) || Down(EKeys::Add)) Car.TargetRange-=65.;
	if (Down(EKeys::MouseScrollDown) || Down(EKeys::Subtract)) Car.TargetRange+=65.;
	const double Spin=Hold(EKeys::Right)-Hold(EKeys::Left)+S.Player->GetInputAnalogKeyState(EKeys::Gamepad_RightX)
		+(S.bLabXR?S.Player->GetInputAnalogKeyState(EKeys::OculusTouch_Right_Thumbstick_X):0.f);
	const double Crane=Hold(EKeys::Up)-Hold(EKeys::Down)+S.Player->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	if (FMath::Abs(Spin)+FMath::Abs(Crane)>.12)
	{
		Car.bSpin=false;
		Car.TargetAngle+=Spin*Delta*73.;
		Car.Elevation+=Crane*Delta*23.;
	}
	auto& Id=Studio->Drag;
	const auto* Held=Id==INDEX_NONE?nullptr:S.Input->FindPointerEventData(Id);
	if (Id!=INDEX_NONE && (!Held || !Held->bNowIsTriggerPressed))
	{
		if (Inspection)
		{
			// A lifted finger is retired by the event queue before the next actor
			// tick. A cancelled pointer has no matching release timestamp.
			const auto* Up=Inspection->Captured.Get();
			const bool bRelease=Up && (!Held || Up==Held) && Up->ReleaseTime>=Up->PressTime && !Up->bNowIsTriggerPressed;
			if (bRelease) Inspection->MovePointer(PointerPosition(Up));
			Inspection->EndPointer(bRelease && !Up->PressWidget && !Up->bIsDragging);
			Inspection->Captured.Reset();
		}
		Id=INDEX_NONE;
	}
	for (const auto& Pair : S.Input->GetPointerEventDataMap())
	{
		const auto* P=Pair.Value.Get();
		if (!P || !P->bNowIsTriggerPressed || P->PressWidget || (Id!=INDEX_NONE && Pair.Key!=Id)) continue;
		if (Inspection && (Pair.Key==2000 || Pair.Key==2001)) continue;
		const FVector2D Now=PointerPosition(P);
		if (Id==INDEX_NONE)
		{
			Id=Pair.Key;
			Studio->Last=Now;
			if (Inspection)
			{
				Inspection->Captured=Pair.Value.Get();
				Inspection->BeginPointer(Now);
			}
		}
		if (Inspection)
		{
			Inspection->MovePointer(Now);
			if (!Inspection->bDrag) break;
		}
		const FVector2D Diff=Now-Studio->Last;
		Studio->Last=Now;
		if (Diff.SizeSquared()>.01)
		{
			Car.bSpin=false;
			Car.TargetAngle=Car.Angle-=Diff.X*.265;
			Car.Elevation+=Diff.Y*.075;
		}
		break;
	}
}

void FGalleryShowcase::Showroom()
{
	using namespace GalleryInk;
	using namespace GalleryStudio;
	if (!Studio)
	{
		Studio=MakeShared<FGalleryStudioScene>(S,Car);
		Studio->bTracked=S.bLabXR;
		if (!Studio->Build())
		{
			Studio->Release();
			Studio.Reset();
			S.Failure(TEXT("Showroom materials or camera unavailable"));
			return;
		}
	}
	Animate.Add([this](double Delta)
	{
		if (Studio->SaveFrame<0) StudioInput(Delta);
		Studio->Step(Delta);
		if (Inspection) Inspection->Update(Delta);
		UpdateStudioPhoto();
	});
	if (Car.bLab)
	{
		Inspection=MakeShared<FGalleryInspection>(*this,*Studio);
		if (!Inspection->Build())
		{
			Inspection->Release();
			Inspection.Reset();
			S.Failure(TEXT("Cannot assemble inspection widgets or surface data"));
		}
		return;
	}
	using FPanel=FGalleryStudioScene::FPanel;
	auto Plane=[&](FPanel& Panel, const TCHAR* Name, double W,double H)->UDreamWidget*
	{
		auto* Base=UDreamUIBPLibrary::ConstructWidget(S.Owner.GetWorld(), Name, nullptr);
		if (!Base) return nullptr;
		Panel.Root.Reset(Base);
		Base->SetSizeDelta({W,H});
		auto* Canvas=Base->AddComponent<UDreamCanvas>();
		Canvas->SetRenderMode(EDreamRenderMode::WorldSpace_DreamUI);
		Canvas->SetBlendDepth(0.f);
		if (!UDreamUIBPLibrary::AttachWidgetToSceneComponent(Base,Panel.Mount.Get())) return nullptr;
		return Node(0,0,W,H,Base);
	};
	const auto Center=HAlign::Center;
	const FColor Ice(152,232,255), Fog(168,187,207), Card(10,20,32,245), Tile(36,51,69);
	auto* Logo=Plane(Studio->Wall,TEXT("StudioSign"),890,152);
	if (!Logo) { S.Failure(TEXT("Missing studio sign")); return; }
	Text(0,53,890,91,TEXT("A U R A    G T"),Alpha(Paper,207),true,Center,Logo);
	Text(0,126,890,19,TEXT("E L E C T R I C      /      G R A N   T U R I S M O"),Ice,true,Center,Logo);
	RegisterDreamWidgetHierarchy(Logo);
	auto Photo=[this]() { if (Studio && Studio->SaveFrame<0) { Car.bPhoto=!Car.bPhoto; bRebuild=true; } };
	if (Car.bPhoto)
	{
		Hit(Box(0,0,276,164,FColor::Transparent),Photo,false);
		return;
	}

	// Screen layer: application navigation only. All vehicle choices live in 3D.
	Button(51,43,225,68,L(TEXT("<   Gallery      G"),TEXT("<    返回展厅     G")),[this](){Go(EGalleryPage::Home);},Card,Paper);
	Text(302,77,464,22,L(TEXT("08    /    Design studio"),TEXT("08    /    跑车定制展厅")),Ice,true);
	Button(744,43,220,68,L(TEXT("Interactive lab"),TEXT("交互实验室")),[this]() { Car.SwitchMode(); bRebuild=true; },Card,GalleryInk::Sand,21);
	auto* CameraButton=Button(977,43,222,68,TEXT(""),[this]() { SaveStudioPhoto(); },Card,Ice,22);
	Animate.Add([this,CameraButton](double)
	{
		Write(CameraButton,Age<Studio->NoticeUntil ? (Studio->bSaved?L(TEXT("Photo saved"),TEXT("照片已保存")):
			L(TEXT("Save failed"),TEXT("保存失败"))) : L(TEXT("Save PNG   P"),TEXT("保存照片   P")));
	});
	Button(1212,43,160,68,L(TEXT("Inspect  D"),TEXT("检查器  D")),[this]() { bInspect=!bInspect; bRebuild=true; },Card,bInspect?Ice:Paper);
	Button(1383,43,152,68,L(TEXT("Hide UI  H"),TEXT("净屏  H")),Photo,Card);
	Button(1546,43,139,68,L(TEXT("Reset"),TEXT("复位")),[this]() { ResetPage(); },Card);
	auto* Lang=Button(1696,43,171,68,L(TEXT("简体中文"),TEXT("English")),[this]() { bChinese=!bChinese; bRebuild=true; },Card);
	if (!bChinese && HanFont.IsValid()) Lang->SetFont(HanFont.Get());
	if (bInspect)
	{
		Box(52,997,1816,78,Card,12);
		InfoLeft=Text(96,1036,860,21,TEXT(""),Paper);
		InfoRight=Text(953,1036,878,21,TEXT(""),Ice,true,HAlign::Right);
	}
	else Text(1408,965,434,21,L(TEXT("Drag to turn   /   Scroll to zoom"),TEXT("拖动旋转    /    滚轮缩放")),Fog,false,HAlign::Right);

	auto* Plate=Plane(Studio->Paint,TEXT("StudioPaint"),356,644);
	auto* Rail=Plane(Studio->Controls,TEXT("StudioCameras"),1076,84);
	if (!Plate || !Rail) { S.Failure(TEXT("Missing world controls")); return; }
	auto* Shell=Box(0,0,356,644,Card,23,Plate);
	Border(Shell,FColor(86,116,138),1.6f);
	Hit(Shell,{},false);
	Text(27,45,194,29,L(TEXT("Body paint"),TEXT("车身颜色")),Paper,true,HAlign::Left,Plate);
	auto* PaintName=Text(167,46,162,20,TEXT(""),Ice,true,HAlign::Right,Plate);
	for (int32 I=0; I<UE_ARRAY_COUNT(Finishes); ++I)
	{
		const double X=59.+(I%4)*79.,Y=113.+(I/4)*78.;
		auto* Halo=Ring(X,Y,34,3,Paper,Plate);
		auto* Swatch=Dot(X,Y,27.6,Finishes[I].Color,Plate);
		Ramp(Swatch,Mix(Finishes[I].Color,FColor::White,.31),Mix(Finishes[I].Color,Black,.27),131);
		Studio->Swatches[I]=Swatch->GetWidget();
		Hit(Swatch,[this,I](){Car.Color=I;},false);
		Animate.Add([this,I,Halo](double)
		{
			Halo->SetBorderColor(Car.Color==I?GalleryInk::Paper:FColor(45,60,75));
		});
	}
	// The event's press plane is the actual tilted console, not a rectangle
	// guessed from viewport pixels. Drags keep working beyond either end.
	FDreamGradient Spectrum;
	Spectrum.Angle=90.f;
	for (int32 J=0; J<UE_ARRAY_COUNT(HueStops); ++J)
		Spectrum.Stops.Add(FDreamGradientStop(float(J)/(UE_ARRAY_COUNT(HueStops)-1),HueStops[J]));
	auto* Band=Box(28,239,300,16,Paper,8,Plate);
	Band->SetBodyGradient(Spectrum);
	Band->SetEnableBodyGradient(true);
	auto* Knob=Dot(28,247,12,Paper,Plate);
	Border(Knob,Paper,3.f);
	auto* Zone=Box(24,226,308,42,FColor::Transparent,0,Plate);
	auto* ColorInput=Hit(Zone,{},false);
	Studio->HueBar=Zone->GetWidget();
	const TWeakPtr<FGalleryShowcase> Weak=AsShared();
	const uint32 Token=Epoch;
	auto Tint=[Weak,Token](UDreamPointerEventData* Event)
	{
		auto Screen=Weak.Pin();
		if (!Screen || !Screen->Studio || Screen->Epoch!=Token || !Event) return;
		const double Local=Event->GetLocalPointInPlane().Y;
		if (!FMath::IsFinite(Local)) return;
		Screen->Car.Hue=FMath::Clamp(Local/300.+.5,0.,1.);
		Screen->Car.Color=INDEX_NONE;
	};
	ColorInput->GetOnPointerDownEvent().AddLambda(Tint);
	ColorInput->GetOnPointerBeginDragEvent().AddLambda(Tint);
	ColorInput->GetOnPointerDragEvent().AddLambda(Tint);
	ColorInput->GetOnPointerEndDragEvent().AddLambda(Tint);
	Animate.Add([this,Knob](double)
	{
		auto* Handle=Knob->GetWidget();
		Handle->SetShown(Car.Color==INDEX_NONE);
		if (Car.Color!=INDEX_NONE) return;
		Move(Handle,28.+Car.Hue*300.,247.);
		Knob->SetBodyColor(Car.PaintColor());
	});
	Text(27,284,293,21,L(TEXT("Clear coat"),TEXT("漆面质感")),Fog,true,HAlign::Left,Plate);
	auto Segment=[&](UDreamWidget* Parent,double X,double Y,double W,double H,const FString& Label,
		TFunction<void()> Action,TFunction<bool()> Active)
	{
		auto* Face=Box(X,Y,W,H,Tile,12,Parent);
		auto* Legend=Text(X+2,Y+H*.5,W-4,22,Label,Paper,true,Center,Parent);
		Hit(Face,MoveTemp(Action),false);
		Animate.Add([=](double) { const bool bOn=Active(); Face->SetBodyColor(bOn?Ice:Tile); Legend->SetColor(bOn?Night:Paper); });
		return Face->GetWidget();
	};
	Studio->Finish[0]=Segment(Plate,26,309,148,57,L(TEXT("Gloss"),TEXT("亮面")),[this](){Car.bSatin=false;},[this](){return !Car.bSatin;});
	Studio->Finish[1]=Segment(Plate,182,309,148,57,L(TEXT("Satin"),TEXT("哑光")),[this](){Car.bSatin=true;},[this](){return Car.bSatin;});
	Box(25,389,306,1,Tile,0,Plate);
	auto Option=[&](double Y,const TCHAR* Name,TFunction<void()> Action,TFunction<bool()> Active,const TCHAR* Yes,const TCHAR* No)
	{
		Text(28,Y,149,23,Name,Paper,true,HAlign::Left,Plate);
		auto* Pill=Box(189,Y-24,142,48,Tile,24,Plate);
		auto* Label=Text(205,Y,78,19,TEXT(""),Paper,true,Center,Plate);
		auto* Bullet=Dot(305,Y,11,Ice,Plate);
		Animate.Add([=](double)
		{
			const bool bOn=Active();
			Pill->SetBodyColor(bOn?FColor(26,76,90):Tile);
			Bullet->SetBodyColor(bOn?Ice:Fog);
			Write(Label,bOn?Yes:No);
		});
		auto* Target=Box(17,Y-33,322,66,FColor::Transparent,0,Plate);
		Hit(Target,MoveTemp(Action),false);
		return Target->GetWidget();
	};
	Studio->Wheels=Option(437,L(TEXT("Wheels"),TEXT("轮毂")),[this](){Car.bBronze=!Car.bBronze;},[this](){return Car.bBronze;},
		L(TEXT("Bronze"),TEXT("古铜")),L(TEXT("Silver"),TEXT("银色")));
	Studio->Lights=Option(513,L(TEXT("Lights"),TEXT("车灯")),[this](){Car.bLights=!Car.bLights;},[this](){return Car.bLights;},
		L(TEXT("On"),TEXT("开启")),L(TEXT("Off"),TEXT("关闭")));
	Studio->DoorSwitch=Option(589,L(TEXT("Doors"),TEXT("车门")),[this](){Car.bDoors=!Car.bDoors;},[this](){return Car.bDoors;},
		L(TEXT("Open"),TEXT("打开")),L(TEXT("Shut"),TEXT("关闭")));
	Animate.Add([this,PaintName](double)
	{
		if (Car.Color==INDEX_NONE)
		{
			Write(PaintName,TEXT("#")+Car.PaintColor().ToHex().Left(6));
			return;
		}
		const auto& Finish=GalleryStudio::Finishes[Car.Color];
		Write(PaintName,L(Finish.English,Finish.Chinese));
	});
	RegisterDreamWidgetHierarchy(Plate);

	auto* Foot=Box(0,0,1076,84,Card,20,Rail);
	Border(Foot,FColor(72,93,116),1.35f);
	Hit(Foot,{},false);
	Studio->Spin=Segment(Rail,11,11,198,62,L(TEXT("Auto turn"),TEXT("自动旋转")),
		[this](){Car.bSpin=!Car.bSpin;},[this](){return Car.bSpin;});
	const TCHAR* Views[]={L(TEXT("Front"),TEXT("正面")),L(TEXT("Side"),TEXT("侧面")),L(TEXT("Rear"),TEXT("车尾"))};
	for (int32 I=0; I<3; ++I)
	{
		const double Angle=I*90.;
		Studio->Angles[I]=Segment(Rail,221.+I*158.,11,148,62,Views[I],[this,Angle](){Car.Preset(Angle);},
			[this,Angle](){return !Car.bSpin && FMath::Abs(FMath::FindDeltaAngleDegrees(Car.Angle,Angle))<.6;});
	}
	Box(704,18,1.5,48,Tile,0,Rail);
	Segment(Rail,722,11,89,62,TEXT("-"),[this](){Car.TargetRange+=77.;},[](){return false;});
	Segment(Rail,973,11,89,62,TEXT("+"),[this](){Car.TargetRange-=77.;},[](){return false;});
	auto* Zoom=Text(812,42,160,22,TEXT("100%"),Paper,true,Center,Rail);
	Animate.Add([this,Zoom](double) { Write(Zoom,FString::Printf(TEXT("%d%%"),FMath::RoundToInt(88400./Car.Range))); });
	RegisterDreamWidgetHierarchy(Rail);
}
