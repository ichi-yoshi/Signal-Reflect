#pragma once  

#define PT_ENEMY2_WALK 0
#define PT_ENEMY2_ATTACK 30
#define PT_ENEMY2_STUN 60
#define PT_ENEMY2_ATTACK_CHARGE 90
#define PT_ENEMY2_ALLNUM 200 // 敵の全パターン枚数

#include "DxLib.h"
#include "character.h" 
#include "mymath.h"
#include "MapData.h"

class Enemy2 
{
public:
	Enemy2();
	virtual ~Enemy2();
	void	Input();// 入力  
	void	Process();	// 処理  
	void	Draw(const DxLib::MATRIX& mView); // DxLib::MATRIX型で宣言
	int _cgEnemy2[PT_ENEMY2_ALLNUM]; // 敵の画像ハンドル


	int	AddEnemy2(int type, int x, int y, int arrow);			// 敵を追加する関数（タイプ、X座標、Y座標、向き）
	void Enemy2Move(int type, int i);							// 敵の移動処理
	void Enemy2Stand();											// 重力処理
	void DeleteEnemy2(int index);								// 敵を削除する
	void Enemy2ChangeMotion(int index, int motion);				// 敵のモーションを変更
	void CheckEnemy2Motion();									// 敵のモーションチェック
	void CheckBulletEnemy2Hit();								// プレイヤーの弾が敵に当たったかチェック
	void CheckEnemy2BulletHit();								// 敵の弾がプレイヤーに当たったかチェック
	void FireReflectBullet(int enemyIndex, int targetX, int targetY, float degree);	// 敵が反射弾を撃つ
	void UpdateReflectBullets();								// 反射弾の更新

	// 敵の構造体  
	struct Enemys2
	{
		int x, y;					// 位置座標  
		int id;						// 敵のID
		int w, h;					// サイズ   
		int hx, hy, hw, hh;			// 当たり判定(配置座標からの差分)
		bool isActive;				// 有効フラグ  
		int hp;						// 体力  
		int speed;					// 移動速度  
		int imageHandle;			// 画像ハンドル  
		int type;					// 敵のタイプ
		int arrow;					// 向き。左 = -1, 右 = 1
		int gravity;				// 重力による加速値
		int stand;					// 床フラグ。着地していたら1
		int useGravity;				// 重力処理をするなら1, 落ちないなら0
		int animcnt;				// アニメーションカウンタ。0～
		int motId;					// モーションID。 MOTION_xxxx_xxxxx
		int motcnt;					// モーションカウンタ。0～
		int Fainting;				// 気絶フレーム
		bool FaintingFlag;			// 気絶フラグ
		bool playerFound;			// プレイヤー発見フラグ
	};

	// 敵の最大数  
	static const int MAX_ENEMY2 = 10;		// 敵２の最大数
	#define ENEMY2_TYPE_NONE	 0			// キャラ無し（use=0的に使用）
    #define CHARA_TYPE_ENEMY2_POINT_1 11	//敵２
 
	// 敵の配列  
	Enemys2 enemies2[MAX_ENEMY2];

	// 敵の数を返す
	int GetEnemy2Count() const;

	// 指定インデックスの当たり判定矩形を返す
	MYRECT GetEnemy2Rect(int index) const;

	int bulletCooldown[MAX_ENEMY2]; // クールダウン用

	// 反射弾の構造体
	struct ReflectBullet 
	{
		VECTOR pos;         // 位置
		VECTOR vel;         // 速度
		int reflectCount;   // 反射回数
		bool active;        // アクティブフラグ
		int  hitChipType;   // 当たったチップタイプ
		
	};
	static const int MAX_REFLECT_BULLETS = 32;
	ReflectBullet reflectBullets[MAX_REFLECT_BULLETS];

protected:
	int VigilanceFlame;						// 警戒フレーム
	int chargingTimer[MAX_ENEMY2];			// チャージタイマー
	bool prevInFOV[MAX_ENEMY2];				// プレイヤー発見状態を記録（前フレーム用
	bool isCharging[MAX_ENEMY2];			// チャージング状態フラグ
	int attackTimer[MAX_ENEMY2];			// チャージ終了後攻撃までの遅延タイマー（60フレーム = 1秒）
	bool isAttacking[MAX_ENEMY2];			// 攻撃待機状態フラグ
	int postAttackDelayTimer[MAX_ENEMY2];	// 攻撃後の遅延タイマー
	bool faintingEffect[MAX_ENEMY2];		// 気絶エフェクトフラグ
	int _cgVigilance2[2];					// 警戒度ゲージ用の画像ハンドル

	// 気絶点滅用
	bool faintingBlink[MAX_ENEMY2];						// 気絶点滅フラグ
	int faintingBlinkTimer[MAX_ENEMY2];					// 気絶点滅タイマー
	static const int FAINTING_BLINK_THRESHOLD = 120;	// 気絶終了120フレーム前から点滅開始
	static const int FAINTING_BLINK_CYCLE = 20;			// 点滅周期（フレーム数）
};
