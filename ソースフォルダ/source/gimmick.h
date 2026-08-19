#pragma once
#include "DxLib.h"
#include "mymath.h"

#define PT_GIMMICK1 10
#define PT_GIMMICK2 20
#define PT_GIMMICK_ALLNUM 100 // エフェクトの全パターン枚数

class gimmick
{
public:
	gimmick();
	virtual ~gimmick();
	void	Input();// 入力
	void	Process();	// 処理
	void	Draw(const DxLib::MATRIX& mView);

	int  AddGimmick(int type, int _x, int _y, int arrow);	// arrowは-1:左, 1:右
	int _cgGimmick[PT_GIMMICK_ALLNUM];						// エフェクトの画像ハンドル

	void DeleteGimmick(int index);		// ギミック削除
	void ClearAllGimmicks();			// すべてのギミックを無効化（ステージ更新時の初期化）

	void GimmickChangeMotion(int index, int motion);		// エフェクトのモーションを変更
	void CheckGimmickMotion();								// エフェクトのモーションチェック
	MYRECT GetGimmickRect(int index)  const;				// 指定インデックスの当たり判定矩形を返す

	void CheckBulletGimmickHit();											// 弾とギミックの当たり判定
	void ProcessReflection(int gimmickIndex, VECTOR bulletPos);				// ギミックでの反射処理
	void ProcessEnemyBulletReflection(int gimmickIndex, int bulletIndex, VECTOR bulletPos);	// 敵の弾の反射処理
	VECTOR CalculateReflectionNormal(int gimmickIndex, VECTOR bulletPos);	// ギミックとの衝突時の法線ベクトルを計算

	// キャラクターとギミックの衝突検出処理
	int CheckCharacterGimmickCollision(int charaIndex, int mx, int my);

	// ギミックの数を返す
	int GetGimmickCount()const;	

	// 直接移動/往復制御 API
	void SetDirectMove(int index, int mx, int my, bool enable = true);
	void SetPingPong(int index, int baseMx, int baseMy, int forwardFrames, int backwardFrames);

	// 着地トリガー移動の設定（GIMMICK_TYPE_POINT_2用）
	void SetTriggerMove(int index, int mx, int my, int maxFrames);

	static const int MAX_GIMMICK = 100;

#define GIMMICK_TYPE_NONE	  0		// エフェクト無し
#define GIMMICK_TYPE_POINT_1 11
#define GIMMICK_TYPE_POINT_2 12
#define GIMMICK_TYPE_POINT_3 13
#define GIMMICK_TYPE_POINT_4 14
#define GIMMICK_TYPE_POINT_5 15
#define GIMMICK_TYPE_POINT_6 16

	struct GimmickData
	{
		int type;			// ギミックのタイプ
		int x, y;			// 位置座標
		int w, h;			// サイズ
		int hx, hy, hw, hh; // 当たり判定(配置座標からの差分)
		int imageHandle;	// 画像ハンドル
		bool active;		// 有効フラグ
		int animcnt;		// アニメーションカウンタ。0～
		int motId;			// モーションID。 MOTION_xxxx_xxxxx
		int motcnt;			// モーションカウンタ。0～
		int arrow;			// 向き。左 = -1, 右 = 1
		bool canReflect;	// 反射可能フラグ
		bool isPaused;		// 停止状態フラグ
		int pauseTimer;		// 停止時間カウンタ
		int pauseDuration;	// 停止継続時間（フレーム数）

		// 直接移動
		int  moveMx;         // 直接入力する毎フレームの移動量X
		int  moveMy;         // 直接入力する毎フレームの移動量Y
		bool useDirectMove;  // 直接移動量を使うか
		int  lastMoveX;      // 直近フレームの実移動量X
		int  lastMoveY;      // 直近フレームの実移動量Y

		// 停止なし往復（Ping-Pong）制御
		int  moveBaseMx;         // 基準速度X（1Fあたり）
		int  moveBaseMy;         // 基準速度Y（1Fあたり）
		bool usePingPong;        // 往復制御を使うか
		int  pingForwardFrames;  // 正方向に進むフレーム数
		int  pingBackwardFrames; // 反転方向に戻るフレーム数
		int  pingTimer;          // 現在方向での経過フレーム
		int  pingDir;            // 現在の方向（1:正方向, -1:反転方向）

		//着地トリガー式
		int  trigState;      // 0待機/1前進/2端停止/3戻り
		int  trigMaxFrames;  // 指定フレーム
		int  trigCount;      // 現在カウント
		int  trigMx;         // 1F移動量X
		int  trigMy;         // 1F移動量Y
		int  startX;         // 初期X
		int  startY;         // 初期Y
		bool useTrigger;     // トリガー式を使う
		bool landingRequest; // 今フレーム着地通知

		// 再始動制御
		bool prevOnTop;      // 前フレームでプレイヤーが上にいたか
		bool waitLeave;      // 停止後、一度離脱するまで再始動禁止
	};
	GimmickData gimmickInfo[MAX_GIMMICK];
};


