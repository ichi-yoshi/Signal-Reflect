#pragma once
#include "DxLib.h"


#define PT_EFFECT 0
#define PT_EFFECT_REFLECT 10
#define PT_EFFECT_MOVE 100
#define PT_ENEMY2_ATTACK_BULLET_EFFECT 250
#define PT_ENEMY2_STAN_EFFECT 300
#define PT_ENEMY2_ATTACK_CHARGE_EFFECT 400
#define PT_ENEMY_BREAK_EFFECT 500
#define PT_ENEMY_ATTACK_EFFECT 600
#define PT_EFFECT_CHARGE   900
#define PT_GLASS_BREAK 1000
#define PT_ENEMY2_CHARGE_EFFECT 1500
#define PT_EFFECT_ALLNUM 1700 // エフェクトの全パターン枚数

class effect
{
public:
		effect();
		virtual ~effect();
		void Input();// 入力
		void Process();	// 処理
		void Draw(const DxLib::MATRIX& mView);
		void DrawForegroundEffects(const DxLib::MATRIX& mView);	// 前景エフェクト描画
		int  AddEffect(int type,int _x, int _y);

		void DeleteEffect(int index);
		void UpdateEffectPosition(int index, int x, int y);			// エフェクトの位置を更新
		void EffectChangeMotion(int index, int motion);				// エフェクトのモーションを変更
		void CheckEffectMotion();									// エフェクトのモーションチェック

		static const int MAX_EFFECT = 7000;

#define EFFECT_TYPE_NONE 0 // エフェクト無し
#define EFFECT_TYPE_POINT_1 11
#define EFFECT_TYPE_POINT_2 12
#define EFFECT_TYPE_POINT_3 13
#define EFFECT_TYPE_POINT_4 14
#define EFFECT_TYPE_POINT_5 15
#define EFFECT_TYPE_POINT_6 16
#define EFFECT_TYPE_POINT_7 17
#define EFFECT_TYPE_POINT_8 18
#define EFFECT_TYPE_POINT_9 19 
#define EFFECT_TYPE_POINT_10 20
#define EFFECT_TYPE_POINT_11 21

		struct EffectData
		{
			int type;					// エフェクトのタイプ
			int x, y;					// 位置座標
			int w, h;					// サイズ
			int imageHandle;			// 画像ハンドル
			int frame;					// フレームカウンタ
			int maxFrame;				// 最大フレーム数
			bool active;				// 有効フラグ
			int animcnt;				// アニメーションカウンタ。0～
			int motId;					// モーションID。 MOTION_xxxx_xxxxx
			int motcnt;					// モーションカウンタ。0～
			bool autoEnd;				// モーション終了時に自動削除するフラグ
			int startTime;				// エフェクト開始時刻（ゲーム時間）
		};
		EffectData effectInfo[MAX_EFFECT];

protected:
	// エフェクトの画像ハンドル
	int _cgEffect[PT_EFFECT_ALLNUM]; 

	// エフェクトタイプ毎の描画位置調整を取得
	void GetDrawOffset(int type, int& offsetX, int& offsetY, int frameCount);
};

