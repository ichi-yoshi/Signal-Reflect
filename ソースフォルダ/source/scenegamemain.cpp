#define	_CRT_SECURE_NO_WARNINGS		
#include "DxLib.h"
#include "winmain.h"
#include "gamemain.h"
#include "mymath.h"
#include "mydraw.h"
#include "SceneGameMain.h"
#include "gamepad.h"
#include "Character.h"
#include "player.h"
#include "scenegameclear.h"
#include "scenegametitlelogo.h"
 

SceneGameMain* gSceneGameMain;
MapData* gMapData; 
extern Music* gMusic;
GameRecorder gGameRecorder;
Enemy gEnemy;
Enemy2 gEnemy2;

// BGM共有用
static Music* sSharedBGM1to6 = nullptr;
static Music* sSharedBGM7to9 = nullptr;

SceneGameMain::SceneGameMain(int x, int y, int respawnflag,int stageNo)
{
	gSceneGameMain = this;
	
	_respawn_x = x;					// リスポーン座標X
	_respawn_y = y;					// リスポーン座標Y
	_respawn_flag = respawnflag;	// リスポーン地点フラグ
	_gameclear_flag = 0;			// ゲームクリアフラグ
	stage_NO = stageNo;				//デバック用

	_frameCount = 0;
	_deathCounted = false;

	// キャラ画像配列の初期化
	for (int i = 0; i < _PT_CHARA_ALLNUM_; i++) 
	{
		_cgChara[i] = -1;

	}

	// 画像の読み出し
	_cgBg = LoadGraph("res/bg/bg_01.png");
	_cgBg2 = LoadGraph("res/bg/BG _02.png");
	_cgBg3 = LoadGraph("res/bg/BG_03.png");

	// キャラクタ画像の読み込み
	LoadDivGraph("res/motion/player/Player_stay.png", 16, 16, 1, 128, 192, &_cgChara[PT_PLAYER_STAND]);		// プレイヤー待機
	LoadDivGraph("res/motion/player/player_run.png", 41, 41, 1, 128, 192, &_cgChara[PT_PLAYER_RUN]);		// プレイヤー走る
	LoadDivGraph("res/motion/player/player_charge.png", 16, 16, 1, 128, 192, &_cgChara[PT_PLAYER_CHARGE]);	// スティックモードチャージ中
	LoadDivGraph("res/motion/player/Player_down.png", 14, 14, 1, 128, 192, &_cgChara[PT_PLAYER_DOWN]);		// プレイヤー死亡
	LoadDivGraph("res/motion/player/player_fall.png", 7, 7, 1, 224, 288, &_cgChara[PT_PLAYER_JUMP_DOWN]);	// プレイヤージャンプ落下

	// BGMの読み込みと再生
	if (stageNo >= 1 && stageNo <= 6)
	{
		if (!sSharedBGM1to6)
		{
			sSharedBGM1to6 = new Music();
			sSharedBGM1to6->LoadBGM(1);          // 1～6 共通BGM（トラック1を流用）
			sSharedBGM1to6->LoadSE();
			sSharedBGM1to6->PlayBGM();           // 初回のみ実際に再生開始
		}
		_music = sSharedBGM1to6;
	}
	else if (stageNo >= 7 && stageNo <= 9)
	{
		if (!sSharedBGM7to9)
		{
			sSharedBGM7to9 = new Music();
			sSharedBGM7to9->LoadBGM(7);          // 7～9 共通BGM（トラック7を流用想定）
			sSharedBGM7to9->LoadSE();
			sSharedBGM7to9->PlayBGM();
		}
		_music = sSharedBGM7to9;
	}
	else
	{
		_music = new Music();
		_music->LoadBGM(stageNo);                // 個別BGM
		_music->LoadSE();
		_music->PlayBGM();
	}
	gMusic = _music;
	
	_StageNo = stageNo;// ステージ番号をセット

	// マップデータの初期化
	const auto path = _T("res\\mapdata\\");
	char jsonFile[64];
	sprintf(jsonFile, "stage%d.json", stageNo); // stageNoに応じたファイル名
	const auto json = _T(jsonFile);
	tiled::TiledMap* tiledMap = tiled::CreateMapData(path, json);
	_mapData = new MapData();
	_mapData->SetMap(tiledMap);
	gMapData = _mapData;		// グローバル変数にセット
	if (!_mapData->Load(path))
	{
		// ロード失敗
		delete _mapData;
		_mapData = nullptr;
		gMapData = nullptr;
	}
	
	// チップアニメーションの定義
	_mapData->RegisterExternalChipAnimation(
		69,
		"res/gimmick/signalnomal/mapchip_nomal.png", // .pngは自動補完も試行
		59,  // allNum
		59, 1, // xDiv, yDiv
		64, 64, // width, height
		2   // advanceFrames: 3フレームごとに次コマ
	);

	_mapData->RegisterExternalChipAnimation(
		70,
		"res/gimmick/signaldead/mapchip_ref_death.png", // .pngは自動補完も試行
		59,  // allNum
		59, 1, // xDiv, yDiv
		64, 64, // width, height
		2   // advanceFrames: 3フレームごとに次コマ
	);

	_mapData->RegisterExternalChipAnimation(
		15,
		"res/effect/floor/floor_effect.png", // .pngは自動補完も試行
		59,  // allNum
		59, 1, // xDiv, yDiv
		64, 64, // width, height
		2   // advanceFrames: 3フレームごとに次コマ
	);

	// セーブで確定したコア破壊をマップへ反映（同一ステージ時のみ）
	if (_mapData) 
	{
		_core.CoreApplyCommittedToMap(_StageNo, _mapData);
	}

	_needStageLoad = false;		// ステージ切り替え要求フラグ

	_isPause = false;	//ゲームオーバーフラグ
	_gameovercount = 0;	//ゲームオーバーカウント

	// カメラのリミット設定
	_cam._rcLimit.x = 0;
	_cam._rcLimit.y = 0;
	_cam._rcLimit.w = _mapData->GetWorldSizeW();
	
	// マップ高さが17なら高さ制限を1080に
	if (tiledMap && tiledMap->height == 17)
	{
		_cam._rcLimit.h = 1080;
	}
	else 
	{
		_cam._rcLimit.h = _mapData->GetWorldSizeH();
	}

	// キャラデータをtiledMapのobjectから設定
	if(tiledMap && tiledMap->objects.size() > 0)
	{
		for(auto& obj : tiledMap->objects)
		{
			if(obj.className == "player")
			{
				// リスポーンでないときのみ、マップ定義のプレイヤーを生成
				if(respawnflag == 0)
				{
					AddChara(CHARA_TYPE_PLAYER1, obj.x, obj.y, obj.arrow); // プレイヤー
				}
			}
			else if(obj.className == "enemy")
			{
				_enemy.AddEnemy(CHARA_TYPE_ENEMY_POINT_0, obj.x, obj.y, obj.arrow); // 敵1
			}
			else if(obj.className == "enemy2")
			{
				_enemy2.AddEnemy2(CHARA_TYPE_ENEMY2_POINT_1, obj.x, obj.y, obj.arrow); // 敵2
			}
			else if(obj.className == "gimmick1")
			{
				int idx = _gimmick.AddGimmick(GIMMICK_TYPE_POINT_1, obj.x, obj.y, obj.arrow);
				_gimmick.SetPingPong(idx, obj.move_x, obj.move_y, obj.moveframes, obj.moveframes);
			}
			else if(obj.className == "gimmick2")
			{
				int idx = _gimmick.AddGimmick(GIMMICK_TYPE_POINT_2, obj.x, obj.y, obj.arrow);
				//トリガー移動(着地で開始/規定フレームで停止/次回は逆走して初期位置へ)
				_gimmick.SetTriggerMove(idx, obj.move_x, obj.move_y, obj.moveframes);
			}
		}
	}

	// リスポーン時のプレイヤー生成（マップ上のplayerは生成しない）
	if(respawnflag != 0)
	{
		AddChara(CHARA_TYPE_PLAYER1, x, y, 1);
	}

	_reflect.Initialize(this);// 反射線の初期化

	_stageChangeFrame = 0;	// ステージチェンジのフレーム数

	_bosskill = false;		

	_items.PlaceItemsFromMap();	// マップデータからアイテムを配置

	// VigilanceCameraの初期化
	_vigilanceCamera.SetMapData(_mapData);
	_vigilanceCamera.SetSceneGameMain(this);
	_vigilanceCamera.Initialize();
	
	_clearstep = 0;		// ゲームクリア処理ステップ
	_clearstepcnt = 0;	// ゲームクリア処理ステップカウント

	_deathCircleStarted = false; // 死亡円形フェード未開始
	_stageCircleStarted = false; // ステージ遷移円形フェード未開始

	//画面揺れ
	_shakeFrame = 0;
	_shakePower = 0.0f;
	_shakeOffsetX = 0.0f;
	_shakeOffsetY = 0.0f;

	// 死亡時の円形フェードイン開始
	if(GetColorMaskA() != 255) 
	{
		ColorMask(0, 0, 0, 0);

		// プレイヤーの画面上座標を求めて開始
		int sx = SCREEN_W / 2;
		int sy = SCREEN_H / 2;
		for(int i = 0; i < CHARA_MAX; i++) 
		{
			if(Chara[i].type == CHARA_TYPE_PLAYER1) 
			{
				// まだカメラはプレイヤーに追従させていないので _cam._pos は初期値想定
				sx = (int)(Chara[i].x - _cam._pos.x) + SCREEN_W / 2;
				sy = (int)(Chara[i].y - _cam._pos.y) + SCREEN_H / 2;
				break;
			}
		}
		StartCircleReveal(sx, sy, 60, 0.f);
	}

	INSTANT_DEATH = false;
	_playerKill = false;
	_playerkill = false;

	gEnemy = _enemy;
	gEnemy2 = _enemy2;
}

SceneGameMain::~SceneGameMain() 
{
	delete _mapData;

	// 共有BGM（1～6 / 7～9）は delete しない
	if (_music && _music != sSharedBGM1to6 && _music != sSharedBGM7to9)
	{
		delete _music;
	}

	// 画像の削除
	DeleteGraph(_cgBg);

	if (_cgBg2 != -1) 
	{
		DeleteGraph(_cgBg2);
	}

	if (_cgBg3 != -1) 
	{
		DeleteGraph(_cgBg3);
	}

	// キャラ画像の削除
	for (int i = 0; i < _PT_CHARA_ALLNUM_; i++) 
	{
		if (_cgChara[i] != -1) 
		{
			DeleteGraph(_cgChara[i]);
		}
	}
}

void SceneGameMain::Input()
{
	// 何もしない
}

// キャラの追加
int SceneGameMain::AddChara(int type, int x, int y, int arrow) 
{
	// 例: キャラの初期化
	for (int i = 0; i < CHARA_MAX; i++)
	{
		Chara[i] = player();
		Chara[i].x = x;
		Chara[i].y = y;
		Chara[i].arrow = arrow;
		return i;
	}
}

// キャラのモーションを変更
void SceneGameMain::DeleteChara(int charaIndex) 
{
	Chara[charaIndex].type = CHARA_TYPE_NONE;
}

// キャラの地形/キャラ当たり判定を取り出す
MYRECT SceneGameMain::GetHitRectFromChara(int charaIndex) 
{
	MYRECT rc = { 0, 0, 0, 0 };

	if (Chara[charaIndex].type != CHARA_TYPE_NONE)
	{
		rc.w = Chara[charaIndex].hw;
		rc.h = Chara[charaIndex].hh;
		rc.x = Chara[charaIndex].x + Chara[charaIndex].hx;
		rc.y = Chara[charaIndex].y + Chara[charaIndex].hy;
	}
	return rc;
}

// フレームIDと、hitrectIndexから、左右反転に応じた当たり判定RECTを得る
// (cx,cy)は基点座標
MYRECT SceneGameMain::GetHitRectFromFrame(int frameId, int hitrectIndex, int cx, int cy, int mirror_lr)
{
	MYRECT rc = { 0, 0, 0, 0 };

	int type = tblFrame[frameId].hit[hitrectIndex].type;
	if (type != CHARA_HITRECT_TYPE_NONE)
	{
		// 矩形の大きさ
		int x, y, w, h;
		w = tblFrame[frameId].hit[hitrectIndex].hw;
		h = tblFrame[frameId].hit[hitrectIndex].hh;

		// 左右反転するか？
		if (mirror_lr == 0)
		{
			// しない
			// 描画位置は、基点分ずらした場所
			x = cx - tblFrame[frameId].cx;
			y = cy - tblFrame[frameId].cy;
			// (x,y)は描画する左上位置。矩形分ずらす
			x = x + tblFrame[frameId].hit[hitrectIndex].hx;
			y = y + tblFrame[frameId].hit[hitrectIndex].hy;
		}
		else 
		{
			// する
			// 描画位置は、左右反転してから基点分ずらした場所
			x = cx - (tblFrame[frameId].w - tblFrame[frameId].cx);
			y = cy - tblFrame[frameId].cy;
			// (x,y)は描画する左上位置。矩形分ずらす
			x = x + (tblFrame[frameId].w - tblFrame[frameId].hit[hitrectIndex].hx) - w;
			y = y + tblFrame[frameId].hit[hitrectIndex].hy;
		}
		rc.x = x;// 描画位置
		rc.y = y;// 描画位置
		rc.w = w;// 矩形の幅
		rc.h = h;// 矩形の高さ
	}
	return rc;
}


// キャラが移動可能か、当たり判定
// mx, my はキャラの移動方向
// 当たり判定でヒットしたら1を、していなければ0を返す
int SceneGameMain::CheckCharaMove(int charaIndex, int mx, int my)
{
	int hit = 0;
	int i = charaIndex;		// [i] を自キャラとする

	// マップチップとの当たり判定
	MapData::HITSLIDE hitSlide;
	MYRECT rc = GetHitRectFromChara(i);
	hitSlide = _mapData->IsHitBox(rc.x, rc.y, rc.w, rc.h, mx, my);
	if(hitSlide.hit != 0)
	{
		// 当たったので、位置を動かす
		Chara[i].x += hitSlide.slide_x;
		Chara[i].y += hitSlide.slide_y;
		hit = 1;

		// 当たったマップチップの種類を確認
		// キャラクターの中心座標を計算
		int centerX = Chara[i].x;
		int centerY = Chara[i].y;

		// モーションフレームから画像サイズを取得して中心座標を補正
		int frameId = SearchFrame(tblMotion[Chara[i].motId].item[Chara[i].motcnt].frameId);
		int playerW = tblFrame[frameId].w;
		int playerH = tblFrame[frameId].h;
		centerX = centerX - tblFrame[frameId].cx + playerW / 2;
		centerY = centerY - tblFrame[frameId].cy + playerH / 2;
	}

	// ギミックとの当たり判定を行う（新しいメソッドを呼び出し）
	int gimmickHit = _gimmick.CheckCharacterGimmickCollision(charaIndex, mx, my);
	if(gimmickHit != 0)
	{
		hit = 1;
	}
	return hit;
}

// tblFrame[] の配列番号を、frameIdで調べる
int SceneGameMain::SearchFrame(int frameId) 
{
	int n = 0;
	while (tblFrame[n].frameId != -1) 
	{
		if (tblFrame[n].frameId == frameId)
		{
			// 見つかった。[n]が配列番号
			return n;
		}
		n++;
	}
	// 見つからなかった（本来来てはいけない）
	return -1;
}

// キャラのモーション変更指示
void SceneGameMain::CharaChangeMotion(int charaIndex, int motion) 
{
	if (Chara[charaIndex].motId != motion)
	{
		Chara[charaIndex].motId = motion;
		Chara[charaIndex].motcnt = 0;
		Chara[charaIndex].animcnt = 0;
	}
}

// キャラの着地判定
void SceneGameMain::CheckCharaStand()
{
	int i;
	for (i = 0; i < CHARA_MAX; i++)
	{
		if (Chara[i].type == CHARA_TYPE_PLAYER1)
		{
			// 重力処理
			if (Chara[i].useGravity != 0)
			{
				Chara[i].gravity += 1;			// キャラの、重力による加速値を大きくする
				Chara[i].y += Chara[i].gravity;	// 重力による加速値の分だけ移動する
			}
			Chara[i].stand = 0;					// 床に当たってないことを前提に、床フラグリセット

			// 上下の当たり判定
			if (CheckCharaMove(i, 0, Chara[i].gravity) != 0)
			{
				// 当たった。当たったのは床か？（重力値はプラスだったか？）
				if (Chara[i].gravity > 0)
				{
					Chara[i].stand = 1;			// 床に当たったのでフラグセット
				}
				Chara[i].gravity = 0;			// 重力による加速値をリセット
			}
			else
			{
				// マップチップとの当たり判定がなかった場合、ギミックとの当たり判定をチェック
				bool gimmickStand = false;
				int standingGimmickIndex = -1;  // どのギミックに乗っているかを記録
			}
		}
	}
}

// キャラのリスポーン判定
void SceneGameMain::CheckCharaRespawn()
{
	int i;// [i]はキャラのインデックス
	for (i = 0; i < CHARA_MAX; i++)
	{
		if (Chara[i].type != CHARA_TYPE_NONE)
		{
			// マップデータの外に実体が出たか？
			MYRECT rc = GetHitRectFromChara(i);
			if (IsHitBox(
				rc.x, rc.y, rc.w, rc.h,										// キャラの実体RECT
				0, 0, _mapData->GetWorldSizeW(), _mapData->GetWorldSizeH()	// worldのRECT
			) == 0
				)
			{	// 当たらなかった（worldの外に出た）

				switch (Chara[i].type)
				{
				case CHARA_TYPE_PLAYER1:
				{	// プレイヤー
					// 穴に落ちたか？
					if (rc.y + rc.h > _mapData->GetWorldSizeH())
					{
						Chara[i].x = _lastStickModeX;// リスポーン位置に移動
						Chara[i].y = _lastStickModeY;// リスポーン位置に移動
					}
					break;
				}
				}
			}

			// Y座標が0以下になったか？
			if(Chara[i].y <= 0)
			{
				Chara[i].x = _lastStickModeX;// リスポーン位置に移動
				Chara[i].y = _lastStickModeY;// リスポーン位置に移動
			}
		}
	}
}

// キャラとアイテムの当たり判定
void SceneGameMain::CheckCharaItemHit(int stageNo)
{
	//アイテムの数を取得
	int itemCount = _items.GetItemCount();
	for (int i = 0; i < itemCount; ++i)
	{
		MYRECT itemRect = _items.GetItemRect(i);

		// キャラクター全員と判定
		for (int c = 0; c < CHARA_MAX; ++c)
		{
			if (Chara[c].type == CHARA_TYPE_NONE) continue;

			MYRECT charaRect = GetHitRectFromChara(c);

			// 当たり判定
			if (IsHitBox(itemRect.x, itemRect.y, itemRect.w, itemRect.h,
				charaRect.x, charaRect.y, charaRect.w, charaRect.h) == 1)
			{
				switch (_items.item[i].type )
				{
				case CHARA_TYPE_ITEM_POINT_0://リスポーン更新地点
				{
					if(Chara[c].hp > 0)
					{
						// チップ番号50～55を44～49に置き換え（当たったアイテムの周囲のみ）
						int tileSize = _mapData->GetTileSize();
						int centerX = _items.item[i].x / tileSize;
						int centerY = _items.item[i].y / tileSize;
						int radius = 2; //半径2タイル分だけ置き換え

						for(int y = centerY - radius; y <= centerY + radius; ++y)
						{
							for(int x = centerX - radius; x <= centerX + radius; ++x)
							{
								// マップ範囲外はスキップ
								if(x < 0 || y < 0 || x >= _mapData->GetWorldSizeW() / tileSize || y >= _mapData->GetWorldSizeH() / tileSize)
									continue;

								int chipNo = _mapData->CheckHitMapChip(x, y);// チップ番号を取得
								if(chipNo >= 50 && chipNo <= 55)
								{
									_music->PlaySE(SE_RESPWAN);
									int newChipNo = 44 + (chipNo - 50);		 // 44～49に置き換え
									_mapData->SetMapChip(x, y, newChipNo);	 // チップを置き換え
								}
							}
						}
						_respawn_x = Chara[c].x;	// リスポーン座標を更新
						_respawn_y = Chara[c].y;	// リスポーン座標を更新
						_respawn_flag = 1;			// リスポーン座標更新フラグをセット
						_vigilanceCamera._globalVigilance = 0;	// 全体の警戒度をリセット
						_core.CoreCommit(_StageNo, _mapData);	// コア破壊の確定を実行
						break;
					}
				}
				case CHARA_TYPE_ITEM_POINT_1://とげ
				case CHARA_TYPE_ITEM_POINT_12:
				{
					// 即死トゲに当たった
					if (!GetLineInfo()._isActive)
					{
						INSTANT_DEATH = true;		// 即死フラグをセット
						Chara[c].hp = 0;			// 体力を0にする
						_isPause = true;			// ポーズ状態にする
						_Pausecnt = 0;				// ポーズカウントをリセット
					}
					break;
				}
				case CHARA_TYPE_ITEM_POINT_3://扉
				{
					if(Chara[c].hp>0)
					{
						// チップ番号56～67を22～33に置き換え
						int tileSize = _mapData->GetTileSize();
						int mapWidth = _mapData->GetWorldSizeW() / tileSize;
						int mapHeight = _mapData->GetWorldSizeH() / tileSize;

						for(int y = 0; y < mapHeight; ++y)
						{
							for(int x = 0; x < mapWidth; ++x)
							{
								int chipNo = _mapData->CheckHitMapChip(x, y);
								if(chipNo >= 56 && chipNo <= 67)
								{
									_music->PlaySE(SE_DOOR);
									int newChipNo = 22 + (chipNo - 56);		// 22～33に置き換え
									_mapData->SetMapChip(x, y, newChipNo);	// チップを置き換え

									if(stageNo == 11||stageNo==10)
									{
										_bosskill = true; // ボス撃破フラグをセット
									}

									if (Chara[c].arrow < 0)
									{
										Chara[c].motId = MOTION_L_STAND;
									}
									else
									{
										Chara[c].motId = MOTION_R_STAND;
									}

									Chara[c].standTimer = 1000;
									_needStageLoad = true;		// ステージロードが必要フラグをセット
								}
							}
						}
						break;
					}
				}
				}
			}
		}
	}
}

// キャラと敵の当たり判定
void SceneGameMain::CheckCharaEnemyHit()
{
	//敵1の当たり判定 
	int enemyCount = _enemy.GetEnemyCount();
	for(int e = 0; e < enemyCount; ++e)
	{
		MYRECT enemyRect = _enemy.GetEnemyRect(e);

		// キャラクター全員と判定
		for(int c = 0; c < CHARA_MAX; ++c)
		{
			if(Chara[c].type == CHARA_TYPE_NONE) continue;

			MYRECT charaRect = GetHitRectFromChara(c);

			// 当たり判定
			if(IsHitBox(enemyRect.x, enemyRect.y, enemyRect.w, enemyRect.h,
				charaRect.x, charaRect.y, charaRect.w, charaRect.h) == 1)
			{
				switch(_enemy.enemies[e].type )
				{
				case CHARA_TYPE_ENEMY_POINT_0:
				{
					// 例: プレイヤーが敵に当たったらダメージ
					if(Chara[c].type == CHARA_TYPE_PLAYER1)
					{
						_playerkill = true;
						_isPause = true;       // ポーズ状態にする
						_Pausecnt = 0;         // ポーズカウントをリセット
					}
				}
				}
				break;
			}
		}
	}

	//敵2の当たり判定
	int enemy2Count = _enemy2.GetEnemy2Count();	// 敵2の数を取得
	for(int e = 0; e < enemy2Count; ++e)
	{
		MYRECT enemy2Rect = _enemy2.GetEnemy2Rect(e);// 敵2の当たり判定矩形を取得

		for(int c = 0; c < CHARA_MAX; ++c)
		{
			if(Chara[c].type == CHARA_TYPE_NONE) continue;

			MYRECT charaRect = GetHitRectFromChara(c);

			if(IsHitBox(enemy2Rect.x, enemy2Rect.y, enemy2Rect.w, enemy2Rect.h,
				charaRect.x, charaRect.y, charaRect.w, charaRect.h) == 1)
			{
				switch(_enemy2.enemies2[e].type)
				{
				case CHARA_TYPE_ENEMY2_POINT_1:
					if(Chara[c].type == CHARA_TYPE_PLAYER1)
					{
						_playerkill = true;
						_isPause = true; // ポーズ状態にする
						_Pausecnt = 0;	 // ポーズカウントをリセット
					}
					break;
				}
				break;
			}
		}
	}
}

// キャラのモーション計算
void SceneGameMain::CheckCharaMotion()
{
	int i;
	for (i = 0; i < CHARA_MAX; i++) 
	{
		if (Chara[i].type != CHARA_TYPE_NONE)
		{
			int motChg = -1;// モーションを変更する場合、ここに指定する
			// モーションは変更されないか？
			if (motChg == -1 || motChg == Chara[i].motId) 
			{
				// モーション分移動
				// mx,myに移動値を得る
				int mx, my;
				mx = tblMotion[Chara[i].motId].item[Chara[i].motcnt].mx;
				my = tblMotion[Chara[i].motId].item[Chara[i].motcnt].my;

				// 移動してみる
				Chara[i].x += mx;
				Chara[i].y += my;

				// 移動可能か？当たり判定。移動不可なら中で位置調整
				CheckCharaMove(i, mx, my);

				// 今のモーションのままなので、カウンタを進める
				Chara[i].animcnt++;

				// モーションの今のフレームは終了したか？
				if (tblMotion[Chara[i].motId].item[Chara[i].motcnt].frameCnt <= Chara[i].animcnt) 
				{
					// 次のフレームへ
					Chara[i].motcnt++;		// モーションの次のフレームへ進める
					Chara[i].animcnt = 0;	// アニメーションカウンタをリセット

					// 次のフレームはコマンドか？
					// コマンドが複数連続で処理できるように、ループをさせておく
					int loop = 1;			// コマンドがある限りループする
					while (loop == 1) 
					{
						// コマンド分岐
						switch (tblMotion[Chara[i].motId].item[Chara[i].motcnt].frameId) 
						{
						case CHARA_MOTION_CMD_LOOP:
						{	// モーションをループする(frameCntにモーションindex指定)
							int motionIndex = tblMotion[Chara[i].motId].item[Chara[i].motcnt].frameCnt;		// モーションの先頭に戻す
							Chara[i].motcnt = motionIndex;													// モーションの先頭に戻す
							break;
						}
						case CHARA_MOTION_CMD_MOTION:
						{	// 別のモーションへ(frameCntはモーションID)
							int motionId = tblMotion[Chara[i].motId].item[Chara[i].motcnt].frameCnt;		// モーションID
							CharaChangeMotion(i, motionId);													// モーションを変更
							loop = 0;	// ループ終了
							break;
						}
						default:
						{	// コマンドじゃなかったのでループ終了
							loop = 0;
						}
						}
					}
				}
			}
			// モーションは変更されるか？
			if (motChg != -1 && motChg != Chara[i].motId) 
			{
				// 今と別のモーションに変更
				CharaChangeMotion(i, motChg);
			}
		}
	}
}


// キャラの計算処理
void SceneGameMain::ProcessCharacter()
{
	static int prevControlMode = 0;// 前回のコントロールモードを保存する変数
	static int stickModeEffect = -1;
	for(int i = 0; i < CHARA_MAX; i++)
	{
		if(Chara[i].type == CHARA_TYPE_PLAYER1) 
		{
			// 0→1になった瞬間を検出
			if(prevControlMode != 1 && Chara[i].controlmode == 1)
			{
				_lastStickModeX = Chara[i].x;// スティックモード開始時の位置を保存
				_lastStickModeY = Chara[i].y;// スティックモード開始時の位置を保存

				// スティックモード開始時にエフェクト
				if(!GetLineInfo()._isActive)
				{
					stickModeEffect = _effect.AddEffect(EFFECT_TYPE_POINT_8, Chara[i].x, Chara[i].y);
				}
			}
			// スティックモード中はエフェクトの位置をキャラクターに追従させる
			else if(Chara[i].controlmode == 1 && stickModeEffect != -1&&!GetLineInfo()._isActive)
			{
				// エフェクトの位置をキャラクターの現在位置に更新
				_effect.UpdateEffectPosition(stickModeEffect, Chara[i].x, Chara[i].y);
			}
			// スティックモードが終了したらエフェクトを削除
			else if(Chara[i].controlmode == 0 || GetLineInfo()._isActive)
			{
				_effect.DeleteEffect(stickModeEffect);
				stickModeEffect = -1;
			}
			prevControlMode = Chara[i].controlmode;// 前回のコントロールモードを保存
		}
	}

	CheckCharaStand();				// キャラの着地判定
	CheckCharaItemHit(_StageNo);	// キャラとアイテムの当たり判定
	if(!GetLineInfo()._isActive)
	{
		CheckCharaEnemyHit();		// キャラと敵の当たり判定
	}
	_items.CheckItemEnemyHit();		// アイテムと敵の当たり判定
	CheckCharaMotion();				// キャラのモーション計算
	_reflect.Process();				// 反射処理
	CheckCharaRespawn();			// キャラのリスポーン判定
}

// ゲームオーバー処理
void SceneGameMain::Gameeover()
{
	if(_isPause == true)
	{
		for(int i = 0; i < CHARA_MAX; i++)
		{
			if(Chara[i].type == CHARA_TYPE_PLAYER1)
			{
				// ダウンモーションに入っていなければ処理
				if(Chara[i].Downpoint == 0)
				{
					// ダメージ音声再生
					if(_vigilanceCamera._globalVigilance < 100|| _playerkill)
					{
						_music->StopAllVoiceSE();
						_music->PlaySE(SE_DAMAGE_DOWN_VOICE);
					}
					else if(_playerKill)
					{
						_music->PlaySE(SE_ATTACK_MISS);
						_music->StopAllVoiceSE();
						_music->PlaySE(SE_DAMAGE_DOWN_VOICE);
					}
					else if(INSTANT_DEATH) 
					{
						_music->PlaySE(SE_INSTANT_DEATH);
					}
					Chara[i].hp = 0;		// HPを0にする
					Chara[i].Downpoint = 1; // ダウンモーション
				}
			
				// ここで一度だけ加算
				if(!_bosskill && !_deathCounted)
				{
					gGameRecorder.AddDeath();				 // 死亡回数を記録
					gGameRecorder.AddDeathTime(_frameCount); // 死亡時のタイムも記
					_deathCounted = true;					 // 死亡回数加算済みフラグをセット
				}

				// 円形クローズ未開始なら開始
				if(!_deathCircleStarted)
				{
					// プレイヤーの画面座標（カメラ中心スクリーン中央方式）
					int sx = (int)(Chara[i].x - _cam._pos.x) + SCREEN_W / 2;
					int sy = (int)(Chara[i].y - _cam._pos.y) + SCREEN_H / 2;

					// 既に開きフェード中なら一旦終了させて上書き開始（必要なら判定で待機も可）
					StartCircleClose(sx, sy, 60); // 90フレームで閉じる(調整可)
					_deathCircleStarted = true;
				}
				break;
			}
		}

		// 円が閉じ終わったらリスポーン（= 同シーン再生成）
		if(_deathCircleStarted && IsCircleReveal() == 0)
		{
			_music->StopBGM();
			_isPause = false;
			_deathCircleStarted = false;
			_gameovercount = 0;
			SceneBase* scene = new SceneGameMain(_respawn_x, _respawn_y, _respawn_flag, _StageNo);
			ChangeScene(scene);
		}
	}
}

// ゲームクリア処理
void SceneGameMain::Gameeclear()
{
	// ボス撃破していれば処理開始
	if(_bosskill)
	{
		if(_clearstep == 0) 
		{
			// クリアタイムを記録
			gGameRecorder.AddClearTime(_frameCount);

			// クリアタイム記録後、カウントをリセット（次回のため）
			_frameCount = 0;

			// フェードアウト開始や他の既存処理
			ColorFadeOut(0, 0, 0, 10); // 例：フェードアウト
			_clearstep++;
		}

		//フェードアウト処理
		switch(_clearstep)
		{
		case 0:
		{
			//フェードアウト開始
			ColorFadeOut(0, 0, 0, 10);	// 60フレームでフェードアウト
			_clearstep++;				// ステップを進める
		}
		break;
		case 1:
		{
			// フェードアウト完了待ち
			if(IsColorFade() == 0 && _bosskill)
			{
				// BGMを停止
				_music->StopBGM();

				SceneBase* scene = new SceneGameClear(); // 新しいゲームクリアを作成
				ChangeScene(scene);
			}
		}
		break;
		}
	}
}


// ゲームメインの計算処理
void SceneGameMain::Process()
{
	//ボス撃破していなければフレームカウントを進める
	if(!_bosskill)
	{
		_frameCount++;
	}

	_music->PlayBGM();

	//デバッグ用
	if(gPad._trg & PAD_INPUT_5)
	{
		if(stage_NO == 10) // 最終ステージならゲームクリア＆ステージ追加するたびに増やす
		{
			_bosskill = true;
		}
		_needStageLoad = true;
	}

	int i;
	
	// ゲームはPAUSE中ではないか？
	if (_gamePause == 0)
	{
		// プレイヤーキャラのインデックスを探す
		int playerIndex = -1;
		for(int i = 0; i < CHARA_MAX; i++) 
		{
			if(Chara[i].type == CHARA_TYPE_PLAYER1) 
			{
				playerIndex = i;
				break;
			}
		}

		// プレイヤーが存在すればUpdateControlを呼ぶ
		if(playerIndex != -1) 
		{
			// Chara[playerIndex]はplayer型である必要があります
			// もしplayer型でなければ、player型にキャストするか、player型でChara[]を管理してください
			static_cast<player*>(&Chara[playerIndex])->UpdateControl();
		}

		_gimmick.Process();	// ギミックの計算処理
		ProcessCharacter();	// キャラの計算処理
		_warpManager.UpdateWarpLines();// ワープ線を更新
		_enemy.Process();	// 敵の計算処理
		_enemy2.Process();	// 敵2の計算処理
		_effect.Process();	// エフェクトの計算処理
		_items.Process();	// アイテムの計算処理
		_vigilanceCamera.Process();
		_mapData->Process();

		if (_needStageLoad)
		{
			// まだ円形フェード未開始なら開始
			if (!_stageCircleStarted)
			{
				// プレイヤーの画面座標（カメラ中心スクリーン中央方式）
				int sx = SCREEN_W / 2;
				int sy = SCREEN_H / 2;
				for (int i = 0; i < CHARA_MAX; i++)
				{
					if (Chara[i].type == CHARA_TYPE_PLAYER1)
					{
						sx = (int)(Chara[i].x - _cam._pos.x) + SCREEN_W / 2;
						sy = (int)(Chara[i].y - _cam._pos.y) + SCREEN_H / 2;
						break;
					}
				}
				StartCircleClose(sx, sy, 90); // 90フレームで閉じる（調整可）
				_stageCircleStarted = true;
			}

			// 円形フェードが完了したらシーン切り替え
			if (_stageCircleStarted && IsCircleReveal() == 0)
			{
				gGameRecorder.AddClearTime(_frameCount);
				_frameCount = 0;

				// ステージ遷移時 BGM 停止（共有グループ境界で止める）
				if ((_StageNo == 6 && sSharedBGM1to6) || (_StageNo == 9 && sSharedBGM7to9))
				{
					// 次のグループへ移るタイミングでそれまでの共有BGMを停止
					if (_StageNo == 6) sSharedBGM1to6->StopBGM();
					if (_StageNo == 9) sSharedBGM7to9->StopBGM();
				}

				_StageNo++;			// ステージ番号を進める
				int resetX = 0;		// 初期X座標
				int resetY = 0;		// 初期Y座標
				int resetFlag = 0;	// リスポーンフラグを0にリセット

				SceneBase* scene = new SceneGameMain(resetX, resetY, resetFlag, _StageNo);
				ChangeScene(scene);
				_stageChangeFrame = 0;
				_stageCircleStarted = false;
				_needStageLoad = false;
				_music->StopSE(SE_DOOR);
				_music->StopSE(SE_PLAYERMOVE);
				_vigilanceCamera.Reset();
			}
		}
	}

	// デバック用
	if (gPad._trg & PAD_INPUT_3) 
	{	// [a]キーでコリジョン表示切替
		_debugViewCollision = 1 - _debugViewCollision;	// 0と1を入れ替える
	}
	
	// 押しながら上下左右でカメラ位置移動（通常状態のみ・弾が非アクティブ時）
	// カメラ手動移動処理
	if ((gPad._key & PAD_INPUT_6) && !GetLineInfo()._isActive &&_StageNo>=7)
	{
		_cam._CameraMove = true;
		int speed = 18;
		if (gPad._key & PAD_INPUT_LEFT) { _cam._pos.x -= speed; }
		if (gPad._key & PAD_INPUT_RIGHT) { _cam._pos.x += speed; }
		if (gPad._key & PAD_INPUT_UP) { _cam._pos.y -= speed; }
		if (gPad._key & PAD_INPUT_DOWN) { _cam._pos.y += speed; }
	}
	else
	{
		_cam._CameraMove = false;
	}

	//// タイトルへ戻る
	//if (gPad._key & PAD_INPUT_6 && gPad._key & PAD_INPUT_3 && gPad._key & PAD_INPUT_1)
	//{
	//	ChangeScene(new SceneGameTitlelogo(0));
	//}

	// コントロールUI 状態更新
	_controlUI.UpdateControlUI();
	
	// ワープマネージャーのカメラ移動処理を呼ぶ
	_warpManager.WarpCamMove();

	// カメラ処理を呼ぶ
	_cam.Process();

	// 円形リビール進行中はプレイヤー位置へ中心を追従
	if(IsCircleReveal())
	{
		for(int i = 0; i < CHARA_MAX; i++) 
		{
			if(Chara[i].type == CHARA_TYPE_PLAYER1)
			{
				int sx = (int)(Chara[i].x - _cam._pos.x) + SCREEN_W / 2;
				int sy = (int)(Chara[i].y - _cam._pos.y) + SCREEN_H / 2;
				SetCircleRevealCenter(sx, sy);
				break;
			}
		}
	}

	// 黒一面(=255) かつ 未開始 かつ 死亡クローズ演出中でない時のみ再オープン
	if(!_deathCircleStarted && GetColorMaskA() == 255 && IsCircleReveal() == 0) 
	{
		int sx = SCREEN_W / 2;
		int sy = SCREEN_H / 2;
		for(int i = 0; i < CHARA_MAX; i++) 
		{
			if(Chara[i].type == CHARA_TYPE_PLAYER1) 
			{
				sx = (int)(Chara[i].x - _cam._pos.x) + SCREEN_W / 2;
				sy = (int)(Chara[i].y - _cam._pos.y) + SCREEN_H / 2;
				break;
			}
		}
		ColorMask(0, 0, 0, 255);
		StartCircleReveal(sx, sy, 60, 0.f);
	}

	// ゲームクリア処理
	Gameeclear();

	// ゲームオーバー処理
	Gameeover();
}

// ゲームメインの描画処理
void SceneGameMain::Draw()
{
	int i;
	int x;
	int y;

	// ここでcollisionTypeを取得
	int collisionType = _mapData->GetCollisionType(GetLineInfo().hitChipType);

	// 画面振動処理
	if(_shakeFrame > 0)
	{
		_shakeOffsetX = (rand() % 100 / 100.0f - 0.5f) * 2 * _shakePower;
		_shakeOffsetY = (rand() % 100 / 100.0f - 0.5f) * 2 * _shakePower;
		_shakeFrame--;
	}
	else 
	{
		_shakeOffsetX = 0.0f;
		_shakeOffsetY = 0.0f;
	}

	// カメラ座標に加算
	_cam._pos.x += _shakeOffsetX;
	_cam._pos.y += _shakeOffsetY;

	// カメラのView行列で、画面上の座標を計算（View座標）
	MATRIX	mView = _cam.GetViewMatrix();

	// 背景
	{
		// 画像の中心位置が基底位置になるので、(0,0)が画像の左上になるように、ワールド座標を計算
		int bgSize_w = 1920, bgSize_h = 1080;
		// カメラの中心座標に背景の中心を合わせる
		VECTOR world = VGet(_cam._pos.x, _cam._pos.y, 0);

		// ステージ番号は _StageNo を正とする（stage_NO を使わない）
		const int stageForBg = _StageNo;

		// 簡易デバッグ表示（ステージと背景ハンドル）
		DrawFormatString(8, 8, GetColor(255, 255, 0), "Stage=%d bg1=%d bg2=%d", stageForBg, _cgBg, _cgBg2);

		if (stageForBg <= 6)
		{
			MyDrawModiGraph(mView, world, 1.f, 0.f, bgSize_w, bgSize_h, _cgBg);
		}
		else if (stageForBg >= 7 && stageForBg <= 9)
		{
			// 読み込み失敗時は bg1 にフォールバック
			const int handle = (_cgBg2 != -1) ? _cgBg2 : _cgBg;
			MyDrawModiGraph(mView, world, 1.f, 0.f, bgSize_w, bgSize_h, handle);
		}
		else if(stageForBg >= 10 )
		{
			// 読み込み失敗時は bg1 にフォールバック
			const int handle = (_cgBg3 != -1) ? _cgBg3 : _cgBg;
			MyDrawModiGraph(mView, world, 1.f, 0.f, bgSize_w, bgSize_h, handle);
		}
	}

	_mapData->Draw(mView);					// マップ描画
	_items.Draw(mView);						// アイテム描画
	_vigilanceCamera.Draw(mView);

	// キャラ描画
	for (i = 0; i < CHARA_MAX; i++)
	{
		if (Chara[i].type != CHARA_TYPE_NONE)
		{// 線がアクティブなときは透明で描画
			if (GetLineInfo()._isActive|| _warpManager._warpInfo._warpPauseActive)
			{
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, 0); // 透明度0/255
			}
			// キャラのモーションフレームから情報を得る
			int frameId = SearchFrame(tblMotion[Chara[i].motId].item[Chara[i].motcnt].frameId);
			int cgId = tblFrame[frameId].cgId;

			// 左右反転するか？
			if (tblMotion[Chara[i].motId].mirror_lr == 0)
			{
				// しない
				// 描画位置は、基点分ずらした場所
				x = Chara[i].x - tblFrame[frameId].cx;
				y = Chara[i].y - tblFrame[frameId].cy;
				
				// ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

				VECTOR world = VGet(x, y, 0);
				// 画像の中心をworld座標とするので、サイズ/2だけずらす
				world.x += tblFrame[frameId].w / 2;
				world.y += tblFrame[frameId].h / 2;
				MyDrawModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgChara[cgId]);
			}
			else
			{
				// する
				// 描画位置は、左右反転してから基点分ずらした場所
				x = Chara[i].x - (tblFrame[frameId].w - tblFrame[frameId].cx);
				y = Chara[i].y - tblFrame[frameId].cy;
				
				// ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

				VECTOR world = VGet(x, y, 0);
				// 画像の中心をworld座標とするので、サイズ/2だけずらす
				world.x += tblFrame[frameId].w / 2;
				world.y += tblFrame[frameId].h / 2;
				MyDrawTurnModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgChara[cgId]);
			}

			if (GetLineInfo()._isActive)
			{
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); // 元に戻す
			}
		}
	}
	_effect.Draw(mView);					// エフェクト描画
	_enemy.Draw(mView);						// 敵描画
	_effect.DrawForegroundEffects(mView);	// 前景エフェクト描画
	_enemy2.Draw(mView);					// 敵2描画
	
	//デバッグ用
	if (_debugViewCollision != 0)
	{
		// デバック用：当たり判定描画(地形/キャラ側)
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);		// 半透明描画指定
		{
			for (i = 0; i < CHARA_MAX; i++)
			{
				if (Chara[i].type != CHARA_TYPE_NONE)
				{
					// キャラの当たり判定を取り出す
					MYRECT rc = GetHitRectFromChara(i);

					// 矩形描画
					MyDrawBox(mView, rc.x, rc.y, rc.x + rc.w, rc.y + rc.h, GetColor(0, 255, 0), TRUE);
				}
			}
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);		// 不透明描画指定

		// デバック用：当たり判定描画(モーション側)
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);		// 半透明描画指定
		{
			// 当たり判定色テーブル
			int tblColor[] = 
			{
				0,						// CHARA_HITRECT_TYPE_NONE
				GetColor(255,0,0),		// CHARA_HITRECT_TYPE_ATTACK	1
				GetColor(0,0,255),		// CHARA_HITRECT_TYPE_DAMAGE	2
				GetColor(255,0,255),	// CHARA_HITRECT_TYPE_GET		3
			};

			for (i = 0; i < CHARA_MAX; i++) 
			{
				if (Chara[i].type != CHARA_TYPE_NONE)
				{
					// キャラのモーションフレームから情報を得る
					int frameId = SearchFrame(tblMotion[Chara[i].motId].item[Chara[i].motcnt].frameId);
					// 当たり判定の数分ループ
					int ii;
					for (ii = 0; ii < CHARA_HITRECT_NUM; ii++)
					{
						int type = tblFrame[frameId].hit[ii].type;
						if (type != CHARA_HITRECT_TYPE_NONE) 
						{
							// 当たり判定矩形を取り出す
							MYRECT rc = GetHitRectFromFrame(frameId, ii, Chara[i].x, Chara[i].y, tblMotion[Chara[i].motId].mirror_lr);

							// 矩形描画
							MyDrawBox(mView, rc.x, rc.y, rc.x + rc.w, rc.y + rc.h, tblColor[type], TRUE);
						}
					}
				}
			}
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);// 不透明描画指定
	}

	////デバック用
	////スティックの角度表示
	//{
	//	char sz[64];
	//	sprintf(sz, "Stick Angle: %.1f deg", GetStickInfo()stickInfo._angleDeg);
	//	DrawFormatString(8, 200, GetColor(255, 255, 0), sz);
	//}

	////デバック用
	////反射回数の表示
	//{
	//	char sz[64];
	//	sprintf(sz, "Reflect Count: %d", GetlineInfo()lineInfo._refcount);
	//	DrawFormatString(8, 220, GetColor(255, 128, 128), sz);
	//}
	
	_stick.DrawStickLine(mView);	// スティック描画
	_gimmick.Draw(mView);			// ギミック描画
	_warpManager.DrawWarpLines(mView);			// ワープポイント間の点線を描画
	_vigilanceCamera.DrawVigilanceScreenEdge();	// 警戒度に応じた画面縁の点滅描画
	//gGameRecorder.Draw();			// ゲーム記録描画
	_controlUI.DrawControlUI();		// コントロールUI描画
}
