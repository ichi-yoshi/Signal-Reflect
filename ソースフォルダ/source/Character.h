#pragma once

class SceneGameMain; // 前方宣言

class CHARACTER 
{
public:
    
    CHARACTER();
	virtual ~CHARACTER();

	virtual void Init() ; // 初期化
	virtual void Process(); // 入力処理
	virtual void Draw(); 

 
public:
	// キャラ１体分の情報
	
		// キャラ１体分の情報  
		// 配列の番号は0～  
		// キャラタイプによって初期化情報が変わる
		// ここに必要なメンバを追加していく

		int type;							// キャラタイプ。 CHARA_TYPE_xxxx
		int x, y;							// 配置座標
		int hx;								// ヒット矩形Xオフセット
		int hy;								// ヒット矩形Xオフセット
		int hw;								// ヒット矩形幅
		int hh;								// 地形/キャラ用当たり判定(配置座標からの差分)
		int hp;								// 体力/最大体力 
		int maxhp;							// 体力/最大体力
		int arrow;							// 向き。左 = -1, 右 = 1
		int motId;							// モーションID。 MOTION_xxxx_xxxxx
		int motcnt;							// モーションカウンタ。0～
		int animcnt;						// アニメーションカウンタ。0～
		int useGravity;						// 重力処理をするなら1, 落ちないなら0
		int gravity;						// 重力による加速値
		int stand;							// 床フラグ。着地していたら1
		int respawn;						// リスポーンフラグ。リスポーンするなら1
		int respawn_x;						// リスポーン座標
		int respawn_y;						// リスポーン座標
		int controlmode;					// モード切替
		int direction;						// 向き。左 = -1, 右 = 1
		int moveSpeed;						// 移動速度
		int Downpoint;						//死亡判定ポイント
		int standTimer;						// 着地している時間をカウントするタイマー
		
		//friend class SceneGameMain;			// SceneGameMain をフレンドクラスとして宣言

	// キャラタイプ  
	#define CHARA_TYPE_NONE 0		// キャラ無し（use=0的に使用）  
	#define CHARA_TYPE_PLAYER1 1	// プレイヤー1  
	#define CHARA_TYPE_PLAYER2 2	// プレイヤー2  
	#define CHARA_MAX 3				// キャラ数  

		
};





