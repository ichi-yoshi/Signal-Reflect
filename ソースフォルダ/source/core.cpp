#include "core.h"
#include "MapData.h"

extern SceneGameMain* gSceneGameMain;
extern MapData* gMapData;

core::core()
{

}

core::~core()
{

}

// コア破壊の永続化（最小実装）
// ・状態は「保存先ステージ番号」と「確定フラグ」の2つのみを保持します
// ・どちらも関数内staticで保持し、グローバル変数や配列は使いません
int& core::CoreSavedStageRef()
{
	static int s = -1; // -1: 未保存
	return s;
}

// 確定フラグ
unsigned char& core::CoreCommittedFlagsRef()
{
	static unsigned char f = 0;
	return f;
}

// コア破壊確定フラグ定義
int core::IsCore84to87Chip(int chipNo)
{
	if (chipNo == 84) return 1;
	if (chipNo == 85) return 1;
	if (chipNo == 86) return 1;
	if (chipNo == 87) return 1;
	if (chipNo == 101) return 1;
	return 0;
}

// コア破壊確定フラグ定義
int core::IsCore88to91Chip(int chipNo)
{
	if (chipNo == 88) return 1;
	if (chipNo == 89) return 1;
	if (chipNo == 90) return 1;
	if (chipNo == 91) return 1;
	if (chipNo == 102) return 1;
	return 0;
}

// セーブ地点に到達した時点で、現在マップを走査して「壊れているグループ」を判定し確定
// 破壊直後の一時フラグは持たず、ここで初めて永続状態（保存先ステージ＋確定フラグ）に反映
// セーブ対象は A群(84/85/86/87/101) と B群(88/89/90/91/102) の2種
void core::CoreCommit(int stage, MapData* map)
{
	if (map == nullptr) return;

	// 現在マップに対象チップが残っているかを走査
	const int tileSize = map->GetTileSize();
	const int w = map->GetWorldSizeW() / tileSize;
	const int h = map->GetWorldSizeH() / tileSize;

	int foundA = 0;
	int foundB = 0;

	// 走査ループ
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const int chip = map->CheckHitMapChip(x, y);
			if (foundA == 0 && IsCore84to87Chip(chip) != 0) foundA = 1;
			if (foundB == 0 && IsCore88to91Chip(chip) != 0) foundB = 1;
			if (foundA != 0 && foundB != 0) break;
		}
		if (foundA != 0 && foundB != 0) break;
	}

	unsigned char flags = 0;
	if (foundA == 0) flags = (unsigned char)(flags | CORE_FLAG_84_87); // A群が見つからない=壊れている
	if (foundB == 0) flags = (unsigned char)(flags | CORE_FLAG_88_91); // B群が見つからない=壊れている

	// 確定フラグを現在ステージにのみ適用
	// 対象のタイルチップは0に置き換え、他ステージへは波及阻止
	CoreSavedStageRef() = stage;	// 保存先ステージを設定
	CoreCommittedFlagsRef() = flags;// 確定フラグを設定
}

// 確定フラグをマップに適用（現在ステージが保存先と一致時のみ）
void core::CoreApplyCommittedToMap(int stage, MapData* map)
{
	if (map == nullptr) return;
	if (CoreSavedStageRef() != stage) return;

	const unsigned char flags = CoreCommittedFlagsRef();
	if (flags == 0) return;

	const int tileSize = map->GetTileSize();
	const int w = map->GetWorldSizeW() / tileSize;
	const int h = map->GetWorldSizeH() / tileSize;

	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			const int chip = map->CheckHitMapChip(x, y);// チップ番号取得
			int erase = 0;// 消去フラグ
			if ((flags & CORE_FLAG_84_87) != 0 && IsCore84to87Chip(chip) != 0) erase = 1;
			if ((flags & CORE_FLAG_88_91) != 0 && IsCore88to91Chip(chip) != 0) erase = 1;
			if (erase != 0) 
			{
				map->SetMapChip(x, y, 0);// チップを0に置き換え
			}
		}
	}
}