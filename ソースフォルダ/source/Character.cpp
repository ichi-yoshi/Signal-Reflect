#include "Character.h"
#include "DxLib.h"
#include "framedata.h"
#include "motiondata.h"



CHARACTER::CHARACTER()
{
	type = CHARA_TYPE_NONE; // キャラタイプ。 CHARA_TYPE_xxxx  
	x = y = 0;				// 配置座標  
	hx = hy = hw = hh = 0;	// 地形/キャラ用当たり判定(配置座標からの差分)  
	hp = maxhp = 0;			// 体力/最大体力  
	arrow = 1;				// 向き。左 = -1, 右 = 1  
	motId = MOTION_R_STAND; // モーションID。 MOTION_xxxx_xxxxx  
	motcnt = 0;				// モーションカウンタ。0～  
	animcnt = 0;			// アニメーションカウンタ。0～  
	useGravity = 1;			// 重力処理をするなら1, 落ちないなら0  
	gravity = 0;			// 重力による加速値  
	stand = 0;				// 床フラグ。着地していたら1  
	respawn = 0;			// リスポーンフラグ。リスポーンするなら1  
	respawn_x = 0;
	respawn_y = 0;			// リスポーン座標  
	controlmode = 0;
	Downpoint = 0;			// 死亡判定ポイント
	standTimer = 0;
}

CHARACTER::~CHARACTER() 
{
	// 特に何もしない
}

void CHARACTER::Init()
{

}

void CHARACTER::Process()
{
	// 特に何もしない
}

void CHARACTER::Draw()
{
	// 特に何もしない
}