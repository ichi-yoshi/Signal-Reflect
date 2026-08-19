#pragma once  

#define PT_ENEMY 0
#define PT_ENEMY_WALK 30
#define PT_ENEMY_BREAK 60
#define PT_ENEMY_ATTACK 90
#define PT_ENEMY_ALLNUM 200 // 敵の全パターン枚数

#include "DxLib.h"
#include "character.h" 
#include "mymath.h"
#include "MapData.h"

class Enemy 
{
public:
	Enemy();
	virtual ~Enemy();
	void	Input();// 入力  
	void	Process();	// 処理  
	void	Draw(const DxLib::MATRIX& mView); // DxLib::MATRIX型で宣言
	int _cgEnemy[PT_ENEMY_ALLNUM]; // 敵の画像ハンドル
	

	int	AddEnemy(int type, int x, int y, int arrow);
	void EnemyMove(int type, int i);
	void EnemyStand();
	void DeleteEnemy(int index);
	void EnemyChangeMotion(int index, int motion);				// 敵のモーションを変更
	void CheckEnemyMotion();									// 敵のモーションチェック
	void CheckBulletEnemyHit();

	// 敵の構造体  
	struct Enemys
	{
		int x, y;			// 位置座標  
		int id;				// 敵のID
		int w, h;			// サイズ   
		int hx, hy, hw, hh; // 当たり判定(配置座標からの差分)
		bool isActive;		// 有効フラグ  
		int hp;				// 体力  
		int speed;			// 移動速度  
		int imageHandle;	// 画像ハンドル  
		int type;			// 敵のタイプ
		int arrow;			// 向き。左 = -1, 右 = 1
		int gravity;		// 重力による加速値
		int stand;			// 床フラグ。着地していたら1
		int useGravity;		// 重力処理をするなら1, 落ちないなら0
		int animcnt;		// アニメーションカウンタ。0～
		int motId;			// モーションID。 MOTION_xxxx_xxxxx
		int motcnt;			// モーションカウンタ。0～
		bool isdie;         // 死亡フラグ
		bool isFading;      // 透明化中フラグ
		int fadeTimer;      // 透明化タイマー（フレーム数）
		int fadeMaxTime;    // 透明化にかかる最大時間（フレーム数）
		bool playerFound;	// プレイヤー発見フラグ
		int attackTimer;    // 攻撃タイマー（フレーム数）
	};

	// 敵の最大数  
	static const int MAX_ENEMY = 1000;	// 修正: staticを追加  
	#define ENEMY_TYPE_NONE			 0	// キャラ無し（use=0的に使用）
	#define CHARA_TYPE_ENEMY_POINT_0 10 // アイテム：光0  
	#define CHARA_TYPE_ENEMY_POINT_1 11 // アイテム：光1  
	#define CHARA_TYPE_ENEMY_POINT_2 12 // アイテム：光2  
	#define CHARA_TYPE_ENEMY_POINT_3 13 // アイテム：光3 

	// 敵の配列  
	Enemys enemies[MAX_ENEMY];

	// 敵の数を返す
	int GetEnemyCount() const;

	// 指定インデックスの当たり判定矩形を返す
	MYRECT GetEnemyRect(int index) const;


protected:
	int VigilanceFlame;

	int _cgVigilance[2];
};
