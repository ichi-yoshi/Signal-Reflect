#pragma once	// .hの先頭に記述。#includeでこのファイルを何度読み込みしても、1度しか読み込まない
#include "SceneBase.h"
#include "framedata.h"
#include "motiondata.h"
#include "MapData.h"
#include "Camera.h"
#include "TiledMap.h"
#include "TiledJson.h"
#include "items.h"
#include <vector>
#include <cmath> // atan2, cos, sin用
#include <list>  // 弾の管理にリストを使うと削除が容易
#include <algorithm> // std::min, std::max用
#include "Character.h"
#include "player.h"
#include "Enemy.h"
#include "Enemy2.h"
#include "effect.h"
#include "gimmick.h"
#include "VigilanceCamera.h"
#include "music.h"
#include "GameRecorder.h"
#include "WarpManager.h"
#include "Stick.h"
#include "core.h"
#include "Reflect.h"
#include "ControlUI.h"


// アニメーションパターン用定義
// 配列の番号は間を空けて余裕を持って設定しています
// プレイヤー
#define	PT_PLAYER_STAND		0		//  0～ 30枚
#define	PT_PLAYER_RUN		40		//  40～ 80枚
#define	PT_PLAYER_CHARGE	90		//  30～ 7枚
#define	PT_PLAYER_DOWN	    120		//  40～ 1枚
#define	PT_PLAYER_JUMP_DOWN	150		//  60～ 2枚
#define	_PT_CHARA_ALLNUM_	1200		// 全パターン枚数
// ※キャラクタ関連の画像はすべて _cgChara[] に読み込むようにするので、このIDを重複しないように設定すること

class SceneGameMain : public SceneBase 
{
public:
	SceneGameMain(int x, int y, int respawnflag,int stageNo);// コンストラクタ
	virtual ~SceneGameMain();	// デストラクタ

	void	Input() override;	// 入力
	void	Process() override;	// 計算
	void	Draw() override;	// 描画

	void	ProcessCharacter();	// 計算：キャラクタ処理
	
	MYRECT	GetHitRectFromChara(int charaIndex);												//	 キャラの地形/キャラ当たり判定を取り出す
	MYRECT	GetHitRectFromFrame(int frameId, int hitrectIndex, int cx, int cy, int mirror_lr);	//	 フレームIDと、hitrectIndexから、左右反転に応じた当たり判定RECTを得る

	void CharaChangeMotion(int charaIndex, int motion);	//	 キャラのモーションを変更
	int	 SearchFrame(int frameId);						//	 フレームIDから、フレームデータのインデックスを検索

	int	 AddChara(int type, int x, int y, int arrow);	//	 キャラを追加する。typeはCHARA_TYPE_xxxx、arrowは-1:左, 1:右
	void DeleteChara(int charaIndex);					//	 キャラを削除する

	int	 CheckCharaMove(int charaIndex, int mx, int my);	// キャラが移動可能か、当たり判定
	void CheckCharaStand();									// キャラの着地判定
	void CheckCharaRespawn();								// キャラのリスポーン判定
	void CheckCharaMotion();								// キャラのモーション更新
	
	void CheckCharaItemHit(int stageNo);					// キャラと敵、アイテムの当たり判定
	void CheckCharaEnemyHit();								// キャラと敵の当たり判定
	
	void Gameeover();		// ゲームオーバー処理
	void Gameeclear();		// ゲームクリア処理

	CHARACTER Chara[CHARA_MAX];

	bool _isPause;			//ゲームオーバーフラグ
	int	 _Pausecnt;			//ゲームオーバーカウント

	bool _needStageLoad;	// ステージロードが必要かどうか
	int  _StageNo;			// ステージ番号
	
	bool _playerKill;
	bool _playerkill;
	bool _bosskill;
	bool INSTANT_DEATH;
	
	MapData* _mapData;
	Music* _music;
	Camera	_cam;
	items _items;	
	Enemy _enemy;	
	Enemy2 _enemy2;
	effect _effect;
	gimmick _gimmick;
	VigilanceCamera _vigilanceCamera;
	GameRecorder _recorder;
	WarpManager _warpManager;
	Stick _stick;
	core _core;
	Reflect _reflect;
	ControlUI _controlUI;
	
	// 画面揺れ用
	int _shakeFrame;
	float _shakePower;
	float _shakeOffsetX;
	float _shakeOffsetY;

	int _lastStickModeX;
	int _lastStickModeY;

	Reflect::LineInfo& GetLineInfo() { return _reflect.GetLineInfo(); }
	Reflect::StickInfo& GetStickInfo() { return _reflect.GetStickInfo(); }
	const Reflect::LineInfo& GetLineInfo() const { return _reflect.GetLineInfo(); }
	const Reflect::StickInfo& GetStickInfo() const { return _reflect.GetStickInfo(); }

	protected:
		// ステージ遷移用 円形クローズ開始フラグ
		bool _stageCircleStarted;   

		// デバッグ用
		// コリジョン表示の有無
		int	_debugViewCollision;		

		// ゲーム進行の停止をするなら1
		int	_gamePause;

		// ゲーム進行ステップ
		int  _gameovercount;			

		// 1ゲーム中の経過フレーム
		int _frameCount; 

		// 死亡回数加算済みフラグ
		bool _deathCounted; 

		// 死亡時の円形クローズ開始フラグ
		bool _deathCircleStarted;

		//デバック用
		int stage_NO;

		// ゲームクリア処理ステップ
		int _clearstep;				
		int _clearstepcnt;	

		// ゲームクリアフラグ
		int _gameclear_flag;			

		// ステージチェンジのフレーム数
		int _stageChangeFrame;	

		// リスポーン地点
		int _respawn_x;					// リスポーン座標X
		int _respawn_y;					// リスポーン座標Y
		int _respawn_flag;				// リスポーンフラグ

		// 背景画像
		int	_cgBg;						
		int _cgBg2;	
		int _cgBg3;

		// キャラ画像
		int	_cgChara[_PT_CHARA_ALLNUM_];	
};

