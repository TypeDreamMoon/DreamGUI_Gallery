#include "GalleryShowcase.h"

#include "Event/DreamPointerEventData.h"
#include "Interaction/UIEventTrigger.h"

namespace GalleryInventory
{
	constexpr int32 Value[] = { 12, 9, 18, 13, 24, 16, 8, 20, 15 };
	const TCHAR* const Titles[] = { TEXT("Quartz"), TEXT("Cell"), TEXT("Orbit"), TEXT("Vial"), TEXT("Nova"),
		TEXT("Circuit"), TEXT("Pulse"), TEXT("Beacon"), TEXT("Key") };
	const TCHAR* const LocalTitles[] = { TEXT("石英"), TEXT("电池"), TEXT("星环"), TEXT("药剂"), TEXT("新星"),
		TEXT("芯片"), TEXT("脉冲"), TEXT("信标"), TEXT("密钥") };
	FColor Colour(int32 Id)
	{
		using namespace GalleryInk;
		const FColor Swatches[] = { Iris, Mint, Sky, Pink, Sand, Peach, Sky, Mint, Iris };
		return Swatches[Id];
	}
}

void FGalleryShowcase::Emblem(double X, double Y, double K, int32 Id, UDreamWidget* Parent)
{
	using namespace GalleryInk;
	auto* Icon = Node(X-60, Y-60, 120, 120, Parent);
	Scale(Icon, K);
	const FColor C = GalleryInventory::Colour(Id), Shade = Mix(C, Black, .4);
	auto Bar = [&](double A, double B, double W, double H, float R, FColor T, float Angle = 0)
	{
		auto* Bx = Box(A-W*.5, B-H*.5, W, H, T, R, Icon);
		if (Angle != 0) Bx->GetWidget()->SetRenderTransformAngle(Angle);
		return Bx;
	};
	switch (Id)
	{
	case 0:
		Ramp(Bar(60, 60, 68, 68, 10, C, 45), Paper, C, 105);
		Bar(60, 60, 45, 45, 6, Shade, 45);
		Bar(60, 60, 27, 27, 3, C, 45);
		Star(82, 28, 14, Paper, Icon);
		break;
	case 1:
		Bar(60, 16, 28, 15, 5, C);
		Bar(60, 64, 61, 84, 13, C);
		Bar(60, 64, 49, 72, 9, Night);
		for (int32 I=0; I<3; ++I) Bar(60, 87-I*22, 38, 15, 4, Mix(C, Paper, I*.24));
		break;
	case 2:
		Ramp(Dot(60, 60, 35, C, Icon), Paper, C);
		Bar(60, 60, 115, 8, 4, Shade, -26);
		Dot(98, 23, 9, C, Icon);
		break;
	case 3:
		Bar(60, 35, 27, 37, 7, C);
		Dot(60, 73, 37, C, Icon);
		Bar(60, 16, 41, 11, 3, Sand);
		Dot(48, 65, 9, Paper, Icon);
		Dot(68, 88, 5, Paper, Icon);
		break;
	case 4:
		for (int32 I=0; I<4; ++I) Bar(60, 60, 16, I%2 ? 83 : 103, 8, C, I*45.f);
		Dot(60, 60, 20, Paper, Icon);
		break;
	case 5:
		for (int32 I=0; I<3; ++I)
		{
			Bar(60, 38+22*I, 98, 8, 3, C);
			Bar(38+22*I, 60, 8, 98, 3, C);
		}
		Bar(60, 60, 76, 76, 11, Shade);
		Bar(60, 60, 48, 48, 9, C);
		Bar(69, 51, 17, 7, 3, Paper);
		break;
	case 6:
		for (int32 I=0; I<5; ++I) Bar(18+I*21, 60, 12, 92-30*FMath::Abs(I-2), 6, Mix(C, Paper, I*.12));
		break;
	case 7:
		Ring(60, 60, 45, 7, C, Icon);
		Ring(60, 60, 29, 5, Shade, Icon);
		Dot(60, 60, 12, C, Icon);
		Bar(85, 35, 58, 6, 3, Paper, -45);
		break;
	case 8:
		Icon->SetRenderTransformAngle(41.f);
		Ring(60, 36, 24, 12, C, Icon);
		Bar(60, 78, 13, 63, 6, C);
		Bar(71, 87, 28, 10, 3, C);
		Bar(73, 103, 32, 10, 3, C);
		break;
	}
}

FVector2D FGalleryShowcase::SlotPosition(int32 Index)
{
	return Index < 9 ? FVector2D(111 + (Index%3)*259, 303 + (Index/3)*207)
		: FVector2D(990, 303 + (Index-9)*207);
}

void FGalleryShowcase::CargoPick(int32 Slot)
{
	if (!Cargo.Items.IsValidIndex(Slot)) return;
	if (Cargo.Selected == INDEX_NONE)
	{
		if (Cargo.Items[Slot] == INDEX_NONE) return;
		Cargo.Selected = Slot;
		Cargo.Last = Cargo.Items[Slot];
	}
	else
	{
		if (Cargo.Selected != Slot)
		{
			Cargo.Items.Swap(Cargo.Selected, Slot);
			++Cargo.Moves;
		}
		Cargo.Selected = INDEX_NONE;
	}
	bRebuild = true;
}

void FGalleryShowcase::CargoDrag(int32 Slot, UDreamPointerEventData* Event, bool bEnd)
{
	if (!Event || !Ghost || Cargo.Items[Slot] < 0 || bRebuild) return;
	if (Cargo.Drag == INDEX_NONE)
	{
		if (bEnd) return;
		Cargo.Drag = Slot;
		Cargo.DragPointer = Event->PointerID;
		Cargo.Last = Cargo.Items[Slot];
		Ghost->SetShown(true);
		const auto& Children = Ghost->GetChildren();
		for (int32 I = 0; I < Children.Num(); ++I) Children[I]->SetShown(I == Cargo.Last);
	}
	if (Cargo.Drag != Slot || Cargo.DragPointer != Event->PointerID) return;
	const FVector2D Position = PointerPosition(Event);
	Move(Ghost, Position.X, Position.Y - 35);
	Cargo.Drop = -1;
	for (int32 I = 0; I < 12; ++I)
	{
		const FVector2D D = Position - SlotPosition(I);
		const bool bOver = D.X >= 0 && D.X < 234 && D.Y >= 0 && D.Y < 183;
		if (bOver) Cargo.Drop = I;
		Slots[I]->SetBorderColor(bOver ? GalleryInk::Pink : GalleryInk::Edge);
	}
	if (!bEnd) return;
	const int32 Target = Cargo.Drop;
	Ghost->SetShown(false);
	Cargo.Drag = Cargo.Drop = Cargo.DragPointer = INDEX_NONE;
	Cargo.Selected = INDEX_NONE;
	if (Target >= 0 && Target != Slot)
	{
		Cargo.Items.Swap(Slot, Target);
		++Cargo.Moves;
	}
	// The captured pointer is still being dispatched. Replace the visual tree next tick.
	bRebuild = true;
}

void FGalleryShowcase::CargoBay()
{
	using namespace GalleryInk;
	using namespace GalleryInventory;
	Box(72, 216, 1196, 744, Surface, 26);
	Text(111, 258, 542, 23, L(TEXT("STORAGE     /     09"), TEXT("物品仓库    /    09")), Muted, true);
	Text(990, 258, 236, 23, L(TEXT("EQUIPPED"), TEXT("已装备")), Pink, true);
	Box(927, 257, 1, 657, Edge);
	int32 Power = 0, Equipped = 0;
	const TWeakPtr<FGalleryShowcase> Weak = AsShared();
	const uint32 Token = Epoch;
	for (int32 I=0; I<12; ++I)
	{
		const int32 Item = Cargo.Items[I];
		const FVector2D P = SlotPosition(I);
		auto* Cell = Box(P.X, P.Y, 234, 183, I<9 ? Well : FColor(48, 34, 57), 17);
		Slots[I] = Cell;
		Border(Cell, I == Cargo.Selected ? Pink : Edge, I == Cargo.Selected ? 4.f : 2.f);
		auto* Events = Hit(Cell, [this, I]() { if (!bRebuild) CargoPick(I); });
		if (Item == INDEX_NONE)
		{
			Star(P.X+117, P.Y+91, 18, I < 9 ? Dim : Pink);
			continue;
		}
		if (I >= 9) { Power += Value[Item]; ++Equipped; }
		const FColor Tint = Colour(Item);
		Emblem(P.X+117, P.Y+72, .93, Item, Root);
		Text(P.X+20, P.Y+151, 137, 22, bChinese ? LocalTitles[Item] : Titles[Item], Paper, true);
		Text(P.X+139, P.Y+151, 74, 21, FString::Printf(TEXT("+%d"), Value[Item]), Tint, true, HAlign::Right);
		auto Drag = [Weak, Token, I](UDreamPointerEventData* E)
		{
			if (auto View = Weak.Pin(); View && Token == View->Epoch) View->CargoDrag(I, E, false);
		};
		Events->GetOnPointerBeginDragEvent().AddLambda(Drag);
		Events->GetOnPointerDragEvent().AddLambda(Drag);
		Events->GetOnPointerEndDragEvent().AddLambda([Weak, Token, I](UDreamPointerEventData* E)
		{
			if (auto View = Weak.Pin(); View && Token == View->Epoch) View->CargoDrag(I, E, true);
		});
	}
	Box(1296, 216, 552, 744, Surface, 26);
	Text(1340, 277, 315, 30, L(TEXT("Loadout"), TEXT("装备组合")), Paper, true);
	Text(1650, 277, 154, 25, FString::Printf(TEXT("%d / 3"), Equipped), Pink, true, HAlign::Right);
	auto* Badge = Box(1340, 327, 464, 213, Well, 20);
	Ramp(Badge, Mix(Night, Colour(Cargo.Last), .19), Well);
	Emblem(1572, 420, 1.20, Cargo.Last, Root);
	Text(1340, 506, 464, 25, bChinese ? LocalTitles[Cargo.Last] : Titles[Cargo.Last], Paper, true, HAlign::Center);
	Text(1340, 600, 343, 23, L(TEXT("Combined power"), TEXT("总能量")), Muted);
	Text(1660, 596, 144, 42, FString::FromInt(Power), Pink, true, HAlign::Right);
	Text(1340, 674, 340, 23, L(TEXT("Moves"), TEXT("移动次数")), Muted);
	Text(1660, 674, 144, 26, FString::FromInt(Cargo.Moves), Paper, true, HAlign::Right);
	Text(1340, 759, 475, 23, Cargo.Selected == INDEX_NONE ?
		L(TEXT("Drag an item or tap to select it."), TEXT("拖动物品，或点按选中。")) :
		L(TEXT("Pick a destination or tap again to cancel."), TEXT("点按目标格交换，再点原格取消。")), Pink);
	Button(1340, 834, 220, 80, L(TEXT("Sort by power"), TEXT("能量排序")), [this]()
	{
		for (int32 I=0; I<9; ++I)
			for (int32 J=I+1; J<9; ++J)
				if (Cargo.Items[J] >= 0 && (Cargo.Items[I] < 0 || Value[Cargo.Items[J]] > Value[Cargo.Items[I]]))
					Cargo.Items.Swap(I, J);
		Cargo.Selected = INDEX_NONE;
		bRebuild = true;
	});
	Button(1578, 834, 226, 80, L(TEXT("Auto equip"), TEXT("一键装备")), [this]()
	{
		for (int32 I=9; I<12; ++I)
		{
			int32 Best = INDEX_NONE;
			for (int32 J=0; J<12; ++J)
			{
				if ((J>=9 && J<I) || Cargo.Items[J] < 0) continue;
				if (Best < 0 || Value[Cargo.Items[J]] > Value[Cargo.Items[Best]]) Best = J;
			}
			if (Best >= 0 && Best != I) { Cargo.Items.Swap(I, Best); ++Cargo.Moves; }
		}
		Cargo.Selected = INDEX_NONE;
		Cargo.Last = Cargo.Items[9];
		bRebuild = true;
	}, Pink, Black);
	Ghost = Box(0, 0, 137, 137, FColor(34, 42, 65, 230), 20)->GetWidget();
	for (int32 I=0; I<9; ++I) Emblem(68, 68, 1., I, Ghost);
	Ghost->SetShown(false);
}
