#include "GalleryShowcase.h"

FColor FGalleryShowcase::Accent(EGalleryPage Destination)
{
	using namespace GalleryInk;
	switch (Destination)
	{
	case EGalleryPage::Flight: return Peach;
	case EGalleryPage::Motion: return Iris;
	case EGalleryPage::Signals: return Sky;
	case EGalleryPage::Type: return Sand;
	case EGalleryPage::Cargo: return Pink;
	case EGalleryPage::Harbor: return Sand;
	case EGalleryPage::Studio: return Peach;
	case EGalleryPage::Workshop: return Mint;
	default: return Mint;
	}
}

FString FGalleryShowcase::Title(EGalleryPage Destination) const
{
	switch (Destination)
	{
	case EGalleryPage::Buttons: return L(TEXT("10,000 Buttons"), TEXT("万按钮矩阵"));
	case EGalleryPage::Flight: return L(TEXT("Flight deck"), TEXT("飞行控制台"));
	case EGalleryPage::Motion: return L(TEXT("Motion lab"), TEXT("动画曲线"));
	case EGalleryPage::Signals: return L(TEXT("Signal atlas"), TEXT("世界信标"));
	case EGalleryPage::Type: return L(TEXT("Type studio"), TEXT("海报排版"));
	case EGalleryPage::Cargo: return L(TEXT("Cargo bay"), TEXT("拖放背包"));
	case EGalleryPage::Harbor: return L(TEXT("Beacon Bay"), TEXT("灯塔海湾"));
	case EGalleryPage::Studio: return L(TEXT("Auto studio"), TEXT("跑车定制展厅"));
	case EGalleryPage::Workshop: return L(TEXT("Weapon workshop"),TEXT("武器改装工坊"));
	default: return L(TEXT("Interactive exhibits"), TEXT("交互展厅"));
	}
}

FString FGalleryShowcase::Subtitle(EGalleryPage Destination) const
{
	switch (Destination)
	{
	case EGalleryPage::Buttons: return L(TEXT("Compare three render paths under load"), TEXT("切换三种渲染路径，实测万按钮性能"));
	case EGalleryPage::Flight: return L(TEXT("Tune the engines and fire the booster"), TEXT("拖动滑杆，换装飞船，点火加速"));
	case EGalleryPage::Motion: return L(TEXT("Shape an easing curve and scrub time"), TEXT("对比缓动曲线，拖动时间轴回放"));
	case EGalleryPage::Signals: return L(TEXT("Pick a beacon on a moving world panel"), TEXT("在倾斜的世界面板上点亮信标"));
	case EGalleryPage::Type: return L(TEXT("Typeset a poster with live text"), TEXT("输入标题，调整字号、字重与配色"));
	case EGalleryPage::Cargo: return L(TEXT("Drag, swap and equip a loadout"), TEXT("拖放物品、交换位置、搭配装备"));
	case EGalleryPage::Harbor: return L(TEXT("Orbit the island and control its world-space markers"), TEXT("环绕海岛，在三维场景中操作世界空间标签"));
	case EGalleryPage::Studio: return L(TEXT("Choose paint, rims and finish in 3D"), TEXT("换车漆、调质感，绕车看细节"));
	case EGalleryPage::Workshop: return L(TEXT("Style a stellar relic and compare outfits"),TEXT("选择晶核、替换外观并对比方案"));
	default: return L(TEXT("Explore the building blocks of DreamGUI."), TEXT("挑一个场景，直接动手试试。"));
	}
}
