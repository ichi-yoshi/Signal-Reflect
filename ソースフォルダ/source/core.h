#pragma once
#include "DxLib.h"

// 前方宣言
class MapData;
class SceneGameMain;

class core
{
public:
	core();
	~core();

	// フラグ（10進数）: 1=84/85/86/87/101, 2=88/89/90/91/102
	enum { CORE_FLAG_84_87 = 1, CORE_FLAG_88_91 = 2 };

	// セーブ到達で確定化（現在マップを走査してフラグを決定）
	static void CoreCommit(int stage, MapData* map);
	// 確定済みフラグを現在のマップへ適用（該当チップを0へ置換）
	static void CoreApplyCommittedToMap(int stage, MapData* map);

	// ヘルパ
	static int IsCore84to87Chip(int chipNo);
	static int IsCore88to91Chip(int chipNo);
	// 状態保持（関数内staticを参照で返す：グローバルや配列は未使用）
	static int& CoreSavedStageRef();                 // -1: 未保存
	static unsigned char& CoreCommittedFlagsRef();   // 確定フラグ
};

