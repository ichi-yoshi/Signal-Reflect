#include "VigilanceCamera.h"
#include "SceneGameMain.h"
#include "mapdata.h"
#include "gamepad.h"
#include "Character.h"
#include <algorithm>
#include "mydraw.h"
#include "mymath.h"
#include "music.h"
#include "winmain.h"


extern SceneGameMain* gSceneGameMain;
extern MapData* gMapData;
extern Music* gMusic;

VigilanceCamera::VigilanceCamera()   
{
    _globalVigilance = 0;           // グローバル警戒度を0で初期化
    _globalVigilanceMax = 100;      // 最大警戒度を100で初期化
    _VigilanceTimer = 0;            // 警戒度タイマーを0で初期化
    _blinkTimer = 0;                // 点滅タイマーを0で初期化
    _blinkCycle = 90.0f;            // 点滅周期を90フレームで初期化
    _minAlpha = 0.2f;               // 最小透明度を0.2で初期化
    _maxAlpha = 1.0f;               // 最大透明度を1.0で初期化
    _isBlinking = true;             // 点滅フラグをtrueで初期化
    
    // 画像配列の初期化
    for(int i = 0; i < 11; i++)
    {
        _cgVigilanceGauge[i] = -1;
    }
    for(int i = 0; i < 10; i++)
    {
        _cgVigilanceNum[i] = -1;
    }
    for(int i = 0; i < 4; i++)
    {
        _cgVigilancecg[i] = -1;
    }
}

VigilanceCamera::~VigilanceCamera()
{
    // 警戒度ゲージ画像の削除
    for(int i = 0; i < 11; i++)
    {
        if(_cgVigilanceGauge[i] != -1)
        {
            DeleteGraph(_cgVigilanceGauge[i]);
        }
    }

    // 警戒度数字画像の削除
    for(int i = 0; i < 10; i++)
    {
        if(_cgVigilanceNum[i] != -1)
        {
            DeleteGraph(_cgVigilanceNum[i]);
        }
    }

    // 監視カメラ画像の削除
    for(int i = 0; i < 4; i++)
    {
        if(_cgVigilancecg[i] != -1)
        {
            DeleteGraph(_cgVigilancecg[i]);
        }
    }
}

void VigilanceCamera::Initialize()
{
	// 警戒度ゲージと数字画像の読み込み
    LoadDivGraph("res/Game_UI/alert_gauge_UI/alertlevel_UI_01.png", 11, 11, 1, 196, 196, _cgVigilanceGauge);
    LoadDivGraph("res/Game_UI/alert_gauge_UI/alertlevel_Number_01.png", 10, 10, 1, 48, 96, _cgVigilanceNum);
    
    // 監視カメラ画像の読み込み
    _cgVigilancecg[0] = LoadGraph("res/Game_UI/alert_UI/alertsensor_small_left_01.png");   // 左向き監視カメラ
    _cgVigilancecg[1] = LoadGraph("res/Game_UI/alert_UI/alertsensor_small_right_01.png");  // 右向き監視カメラ
    _cgVigilancecg[2] = LoadGraph("res/Game_UI/alert_UI/alertsensor_small_up_01.png");     // 上向き監視カメラ
    _cgVigilancecg[3] = LoadGraph("res/Game_UI/alert_UI/alertsensor_small_down_01.png");   // 下向き監視カメラ

    // 視野の作成（チップ34～37に対して）
    for(int chip = 34; chip <= 37; ++chip)
    {
        float angleRad =0.0f;  // デフォルト:下向き
        float  halfAngleRad = 0.0f;
        switch(chip)
        {
        case 37:
            angleRad = PI / 2.0f;  
            halfAngleRad = PI / 100.0f;  
            break;  // 下向き
        case 36:
            angleRad = PI/2.0f;   
            halfAngleRad =PI/ 40.0f;
            break;  // 右向き
        case 34: 
            angleRad =-PI/2.0f;      
            halfAngleRad = PI /40.0f;
            break;  // 左向き
        case 35:
            angleRad = -PI / 2.0f; 
			halfAngleRad = PI / 12.0f;
            break;  // 上向き
        }
        CreateVisionFieldsFromTiles(chip, angleRad, halfAngleRad, 256.0f);
    }
}

void VigilanceCamera::Reset()
{
    // 全ての状態をリセット
    _globalVigilance = 0;           // グローバル警戒度を0にリセット
    _VigilanceTimer = 0;            // 警戒度タイマーをリセット
    _blinkTimer = 0;                // 点滅タイマーをリセット

    // 視野情報をクリア
    _visions.clear();               // 既存の視野をすべて削除

    // 新しいステージのマップに基づいて視野を再作成
    for (int chip = 34; chip <= 37; ++chip)
    {
        float angleRad = 0.0f;  // デフォルト:下向き
        float halfAngleRad = 0.0f;
        switch (chip)
        {
        case 37:
            angleRad = PI / 2.0f;
            halfAngleRad = PI / 100.0f;
            break;  // 下向き
        case 36:
            angleRad = PI / 2.0f;
            halfAngleRad = PI / 40.0f;
            break;  // 右向き
        case 34:
            angleRad = -PI / 2.0f;
            halfAngleRad = PI / 40.0f;
            break;  // 左向き
        case 35:
            angleRad = -PI / 2.0f;
            halfAngleRad = PI / 12.0f;
            break;  // 上向き
        }
        CreateVisionFieldsFromTiles(chip, angleRad, halfAngleRad, 256.0f);
    }
}

// 指定されたチップ番号に基づいて視野を作成し、_visions配列に追加する
void VigilanceCamera::CreateVisionFieldsFromTiles(int chip_no, float angleRad, float halfAngleRad, float range)
{
    if(!gMapData) return;

    int tileSize = gMapData->GetTileSize();
    int mapWidth = gMapData->GetWorldSizeW() / tileSize;
    int mapHeight = gMapData->GetWorldSizeH() / tileSize;

    for(int y = 0; y < mapHeight; y++)
    {
        for(int x = 0; x < mapWidth; x++)
        {
            if(gMapData->CheckHitMapChip(x, y) == chip_no)
            {
                // 指定されたチップ番号を見つけた - 視野を作成して配列に追加
                VisionInfo newVision;
                newVision.isActive = true;

                // チップ番号ごとにoriginを設定
                float ox = 0.0f;
                float oy = 0.0f;
                switch(chip_no)
                {
                case 37: // 下向き監視カメラ
                    ox = x *tileSize ;
                    oy = y * tileSize + tileSize;
                    break;
                case 35: // 上向き監視カメラ
                    ox = x * tileSize + tileSize / 2.0f;
                    oy = y * tileSize;
                    break;
                case 36: // 右向き監視カメラ
                    ox = x * tileSize + tileSize / 2.0f;
                    oy = y * tileSize ;
                    break;
                case 34: // 左向き監視カメラ
                    ox = x * tileSize -tileSize ;
                    oy = y * tileSize + tileSize / 2.0f;
                    break;
                }

                // 視野パラメータの初期化
				newVision.origin = VGet(ox, oy, 0.0f);  // 視野の始点
				newVision.angleRad = angleRad;          // 視野の中心角度（ラジアン）
				newVision.halfAngleRad = halfAngleRad;  // 視野の半角度（ラジアン）
				newVision.range = range;                // 視野の範囲（距離）
				newVision.detectFrame = 0;              // プレイヤー検知フレーム数
				newVision.playerDetected = false;       // プレイヤー検知フラグ
				newVision.VigilanceFlame = 0;           // 警戒フレーム数
				newVision.Vigilance = 0;                // 警戒度<100

                // スイングパラメータの初期化
				newVision.swingTimer = 0;               // スイングのタイマー
				newVision.swingDirection = 1;           // スイング方向（1 or -1）
				newVision.baseAngleRad = angleRad;      // 基本角度（スイングの中心）
				newVision.swingAmplitude = PI / 6.0f;   // スイングの振幅（±30度）

                // クールタイム関連の初期化
				newVision.cooldownTime = 0;             // クールタイムの残り時間
				newVision.isCooldown = false;           // クールタイム中かどうか
				newVision.cooldownMaxTime = 600;        // クールタイムの最大時間（10秒）

                _visions.push_back(newVision);
            }
        }
    }
}

// 全ての視野に対してプレイヤーの検知判定を行う
void VigilanceCamera::CheckVisionDetection(int chip_no)
{
    // プレイヤーの位置を取得
    VECTOR playerPos = VGet(0, 0, 0);
    int playerIndex = -1;

    for (int i = 0; i < CHARA_MAX; i++)
    {
    	if (gSceneGameMain->Chara[i].type == CHARA_TYPE_PLAYER1)
    	{
    		int frameId = gSceneGameMain->SearchFrame(tblMotion[gSceneGameMain->Chara[i].motId].item[gSceneGameMain->Chara[i].motcnt].frameId);
    		int playerW = tblFrame[frameId].w;
    		int playerH = tblFrame[frameId].h;

    		// プレイヤーの中心座標を計算
    		float px = gSceneGameMain->Chara[i].x - tblFrame[frameId].cx + playerW / 2.0f;
    		float py = gSceneGameMain->Chara[i].y - tblFrame[frameId].cy + playerH / 2.0f;

    		playerPos = VGet(px, py, 0.0f);
    		playerIndex = i;
    		break;
    	}
    }

    if (playerIndex == -1) return;	// プレイヤーが見つからない

    bool anyDetection = false;		// いずれかの視野で検知されたか

    // 全ての視野に対して検知判定を行う
    for (size_t visionIdx = 0; visionIdx < _visions.size(); visionIdx++)
    {
    	VisionInfo& vision = _visions[visionIdx];// 参照で取得
    	if (!vision.isActive) continue;			// 非アクティブな視野はスキップ

    	//// 視野の傾きを更新
    	//vision.swingTimer++;
    	//if (vision.swingTimer >= 300) 
    	//{
    	//	vision.swingTimer = 0;
    	//	vision.swingDirection *= -1;  // スイング方向を反転
    	//}

    	// クールタイム中の処理
    	if (vision.isCooldown)
    	{
    		vision.cooldownTime--;// クールタイムを減少
    		if (vision.cooldownTime <= 0)
    		{
    			vision.isCooldown = false;
    		}
    		continue;  // クールタイム中は検知処理をスキップ
    	}

    	// 現在のスイング角度を計算（sin関数で滑らかに変化）
    	float swingProgress = (float)vision.swingTimer / 180.0f;  // 0.0～1.0の進行度
    	float swingOffset = vision.swingAmplitude * sinf(swingProgress * PI) * vision.swingDirection;// スイングのオフセット角度

    	// 基本角度からのオフセットを適用
    	vision.angleRad = vision.baseAngleRad + swingOffset;// 現在の視野の角度を更新

    	// プレイヤーと視野の始点の距離を計算
    	VECTOR toPlayer = VSub(playerPos, vision.origin);
    	float distance = VSize(toPlayer);

    	// 視野の範囲内にいるか
    	if (distance <= vision.range)
    	{
    		// プレイヤーへの方向ベクトルを正規化
    		VECTOR dirToPlayer = VNorm(toPlayer);

    		//視野の中心方向ベクトル（現在の視野の角度に基づく）
    		//VECTOR centerDir = VGet(sinf(vision.angleRad), cosf(vision.angleRad), 0);	//傾き用
    		//チップ番号ごとにcenterDirを設定
    		//VECTOR centerDir;// 視野の中心方向ベクトル
            VECTOR centerDir = VGet(sinf(vision.angleRad), cosf(vision.angleRad), 0);
    		switch(chip_no) 
            {
    		case 37: // 下向き
    			centerDir = VGet(0, 1, 0);
    			break;
    		case 36: // 右向き
    			centerDir = VGet(1, 0, 0);
    			break;
    		case 34: // 左向き
    			centerDir = VGet(-1, 0, 0);
    			break;
    		case 35: // 上向き
    			centerDir = VGet(0, -1, 0);
    			break;
    		}
    		// 2つのベクトルのなす角を計算
    		float cosTheta = VDot(centerDir, dirToPlayer);
    		// cosθの値を-1から1の範囲に制限（浮動小数点の誤差対策）
    		// cosThetaが-1.0より小さければ-1.0にする
    		if (cosTheta < -1.0f)
    		{
    			cosTheta = -1.0f;
    		}
    		// cosThetaが1.0より大きければ1.0にする
    		else if (cosTheta > 1.0f)
    		{
    			cosTheta = 1.0f;
    		}
    		// それ以外はそのままの値を使う
    		float angleToPlayer = acos(cosTheta);

    		// 視野の角度内にいるか
    		if(angleToPlayer <= vision.halfAngleRad)
    		{
    			// プレイヤーが視野内にいる場合、マップチップとの遮蔽判定を行う
    			bool isBlocked = false;

    			// 視野の原点からプレイヤーまでの線分をチェック
    			VECTOR rayStart = vision.origin;
    			VECTOR rayEnd = playerPos;
    			VECTOR rayDir = VNorm(VSub(rayEnd, rayStart));
    			float rayLength = VSize(VSub(rayEnd, rayStart));

    			// レイキャストでマップチップとの衝突をチェック
    			int tileSize = gMapData->GetTileSize();
    			int steps = (int)(rayLength / (tileSize / 4)); // チップサイズの1/4ステップで細かくチェック
    			steps = max(steps, 1); // 最低1ステップは実行

    			for(int step = 1; step < steps; step++)
    			{
    				float t = (float)step / (float)steps;
    				VECTOR checkPos = VAdd(rayStart, VScale(VSub(rayEnd, rayStart), t));

    				// チェック位置のタイル座標を取得
    				int tileX = (int)(checkPos.x / tileSize);
    				int tileY = (int)(checkPos.y / tileSize);

    				// タイル範囲チェック
    				if(tileX >= 0 && tileY >= 0 &&
    					tileX < gMapData->GetWorldSizeW() / tileSize &&
    					tileY < gMapData->GetWorldSizeH() / tileSize)
    				{
    					int chipType = gMapData->CheckHitMapChip(tileX, tileY);
    					int collisionType = gMapData->GetCollisionType(chipType);

    					// 衝突判定があり、かつすり抜けチップでない場合は遮蔽される
    					if(chipType != 0 && collisionType != 4 && collisionType != -1)
    					{
    						isBlocked = true;
    						break;
    					}
    				}
    			}

    			// マップチップに遮蔽されていない場合のみ検知
    			if(!isBlocked && !gSceneGameMain->_reflect.GetLineInfo()._isActive)
    			{
    				// プレイヤーが視野内にいて、遮蔽されていない
    				vision.playerDetected = true;					// 検知フラグをセット
    				vision.detectFrame = 60;						// 1秒間（60フレーム）検知状態を維持
    				anyDetection = true;							// いずれかの視野で検知された
    				_globalVigilance += 20;							// 警戒度を20増加
    				// 検知したらクールタイムを設定
    				vision.isCooldown = true;						// クールタイム開始
    				vision.cooldownTime = vision.cooldownMaxTime;	// クールタイムを設定
					gMusic->PlaySE(SE_VIGILANCE);
                    if(_globalVigilance < 100)
                    {
						gMusic->StopAllVoiceSE();
						gMusic->PlaySE(SE_SENSOR_VOICE);
                    }
					
    			}
    		}
    	}

    	 // 警戒度の上限チェックと処理を一箇所にまとめる
    	if (_globalVigilance >= _globalVigilanceMax)
    	{
    		_globalVigilance = _globalVigilanceMax;		// 上限に設定
    		if (playerIndex != -1)
    		{
				gMusic->StopAllVoiceSE();
				gMusic->PlaySE(SE_VIGILANCE_VOICE);
                gSceneGameMain->Chara[playerIndex].hp = 0;		// プレイヤーのライフを0に設定
    			_globalVigilance = 100;					        // 警戒度をリセット
                gSceneGameMain->_isPause = true;				// ポーズ状態にする
                gSceneGameMain->_Pausecnt = 0;					// ポーズカウントをリセット
    		}
    	}

    	// 検知フレームのカウントダウン
    	if (vision.detectFrame > 0)
    	{
    		vision.detectFrame--;				// フレーム数を減らす
    		if (vision.detectFrame <= 0)
    		{
    			vision.playerDetected = false;	// 検知フラグをリセット
    		}
    	}
    }
}

//// 視野（扇形）描画関数
//void VigilanceCamera::DrawEnemyFOV(int centerX, int centerY, int arrow, float fovAngle, float fovLength, int color)
//{
//    const int SEGMENTS = 24;                                // 扇形を分割するセグメント数
//    float radStart = (arrow == 1 ? 0 : 180) - fovAngle / 2; // 扇形の開始角度
//    float radEnd = (arrow == 1 ? 0 : 180) + fovAngle / 2;   // 扇形の終了角度
//    float radStartR = radStart * 3.14159265f / 180.0f;      // 度をラジアンに変換
//    float radEndR = radEnd * 3.14159265f / 180.0f;          // 度をラジアンに変換
//
//    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 96);               // 半透明モード、透明度96(0-255)
//
//    // 扇形を三角形に分割して描画
//    for(int i = 0; i < SEGMENTS; ++i)
//    {
//        float t0 = radStartR + (radEndR - radStartR) * i / SEGMENTS;        // 現在の角度
//        float t1 = radStartR + (radEndR - radStartR) * (i + 1) / SEGMENTS;  // 次の角度
//        int x0 = centerX + (int)(std::cos(t0) * fovLength);                 // 現在の点のX座標
//        int y0 = centerY + (int)(std::sin(t0) * fovLength);                 // 現在の点のY座標
//        int x1 = centerX + (int)(std::cos(t1) * fovLength);                 // 次の点のX座標
//        int y1 = centerY + (int)(std::sin(t1) * fovLength);                 // 次の点のY座標
//        DrawTriangle(centerX, centerY, x0, y0, x1, y1, color, TRUE);        // 扇形の一部を描画
//    }
//    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);                              // ブレンドモード解除
//}


// 敵からプレイヤーまでの直線上にマップチップがあるかチェック
bool VigilanceCamera::CheckLineOfSight(int startX, int startY, int endX, int endY)
{
    if(gMapData == nullptr) return true;

    const int tileSize = 64;

    // 距離を計算
    int dx = abs(endX - startX);
    int dy = abs(endY - startY);
    int maxDistance = (dx > dy) ? dx : dy;

    // 直線上のポイントをチェック
    for(int i = 0; i <= maxDistance; i += tileSize / 2) // タイルサイズの半分ずつチェック
    {
        // 線形補間で現在のポイントを計算
        float t = (maxDistance > 0) ? (float)i / (float)maxDistance : 0.0f;
        int currentX = startX + (int)((endX - startX) * t);
        int currentY = startY + (int)((endY - startY) * t);

        // タイル座標に変換
        int tileX = currentX / tileSize;
        int tileY = currentY / tileSize;

        // このタイル位置にマップチップがあるかチェック
        int chipNo = gMapData->CheckHitMapChip(tileX, tileY);
        if(chipNo != 0) // 0以外は障害物
        {
            return false; // 視線が遮られている
        }
    }
    return true; // 視線は通っている
}

// 敵の視野判定（監視カメラ風）
// centerX, centerY: 敵の中心座標
// arrow: 敵の向き（-1:左, 1:右）
// fovAngle: 視野角（度）
// fovLength: 視野距離（ピクセル）
// targetX, targetY: プレイヤー座標
bool VigilanceCamera::IsInEnemyFOV(int centerX, int centerY, int arrow, float fovAngle, float fovLength, int targetX, int targetY)
{
    // 敵→プレイヤーのベクトル
    float dx = targetX - centerX;       // X成分
    float dy = targetY - centerY;       // Y成分
    float dist = std::sqrt(dx * dx + dy * dy);// 距離

    if(dist > fovLength) return false; // 距離外

    // 敵の向きベクトル（右向き: (1,0)、左向き: (-1,0)）
    float ex = (float)arrow;
    float ey = 0.0f;
    // 角度計算
    float dot = dx * ex + dy * ey;
    float cosTheta = dot / (dist * std::sqrt(ex * ex + ey * ey));
    float theta = std::acos(cosTheta) * 180.0f / 3.14159265f; // ラジアン→度

    if(theta > fovAngle / 2.0f) return false; // 角度外

    // 視線チェック（マップチップを貫通しないかチェック）
    if(!CheckLineOfSight(centerX, centerY, targetX, targetY))
    {
        return false; // 視線が遮られている
    }
    return true; // 視野内かつ視線が通っている
}

void VigilanceCamera::Process()
{
    if(!gSceneGameMain) return;

    // 点滅タイマーを更新
    if(_isBlinking) 
    {
        _blinkTimer++;
        if(_blinkTimer >= _blinkCycle)
        {
            _blinkTimer = 0;
        }
    }

    // 警戒度の自動増加
    _VigilanceTimer++;
    if((gSceneGameMain->_StageNo == 7 || gSceneGameMain->_StageNo == 8 || gSceneGameMain->_StageNo == 9 || gSceneGameMain-> _StageNo == 10|| gSceneGameMain->_StageNo == 11)  && _VigilanceTimer >= 60)
    {
        _globalVigilance++;
        _VigilanceTimer = 0;
    }

    // 各方向の監視カメラをチェック
    CheckVisionDetection(34); // 左向き監視カメラ
    CheckVisionDetection(35); // 上向き監視カメラ
    CheckVisionDetection(36); // 右向き監視カメラ
    CheckVisionDetection(37); // 下向き監視カメラ
}

void VigilanceCamera::Draw(MATRIX mView)
{
    DrawVigilanceGauge();
    DrawCameraIcons(mView);
}

void VigilanceCamera::DrawVigilanceGauge()
{
    // 画面固定位置での描画（カメラ位置に依存しない）
    int baseX = 64;
    int baseY = 32;

    // 警戒度を2桁で表示
    int displayValue = _globalVigilance;
    if(displayValue > _globalVigilanceMax) displayValue = _globalVigilanceMax;

    // 警戒度に応じてゲージのレベルを決定
    int gaugeLevel = (_globalVigilance * 10) / _globalVigilanceMax;
    if(gaugeLevel > 10) gaugeLevel = 10;

    // メインゲージ
    DrawGraph(baseX, baseY, _cgVigilanceGauge[gaugeLevel], TRUE);

    // 数字描画
    if(displayValue == 100)
    {
        // 100専用の三桁描画
        DrawGraph(baseX + 5, baseY + 35, _cgVigilanceNum[1], TRUE);
        DrawGraph(baseX + 35, baseY + 35, _cgVigilanceNum[0], TRUE);
        DrawGraph(baseX + 75, baseY + 35, _cgVigilanceNum[0], TRUE);
    }
    else
    {
        // 従来の二桁表示（0〜99）
        int tensDigit = displayValue / 10;
        int onesDigit = displayValue % 10;
        DrawGraph(baseX + 25, baseY + 35, _cgVigilanceNum[tensDigit], TRUE);
        DrawGraph(baseX + 75, baseY + 35, _cgVigilanceNum[onesDigit], TRUE);
    }
}

void VigilanceCamera::DrawCameraIcons(MATRIX mView)
{
    if(!gMapData) return;

    int tileSize = gMapData->GetTileSize();
    int mapWidth = gMapData->GetWorldSizeW() / tileSize;
    int mapHeight = gMapData->GetWorldSizeH() / tileSize;

    for(int y = 0; y < mapHeight; y++)
    {
        for(int x = 0; x < mapWidth; x++)
        {
            int chipNo = gMapData->CheckHitMapChip(x, y);

            float chipLeftX = 0;
            float chipCenterY = 0;
            int imageIndex = -1;
            int imageWidth = 0;
            int imageHeight = 0;

            switch(chipNo)
            {
            case 34: // 左向き
                chipLeftX = x * tileSize - tileSize * 2;
                chipCenterY = y * tileSize + tileSize / 2.0f;
                imageIndex = 0;
                imageWidth = 256;
                imageHeight = 128;
                break;
            case 35: // 上向き
                chipLeftX = x * tileSize + tileSize / 2.0f;
                chipCenterY = y * tileSize - tileSize * 2;
                imageIndex = 2;
                imageWidth = 128;
                imageHeight = 256;
                break;
            case 36: // 右向き
                chipLeftX = x * tileSize + tileSize * 3;
                chipCenterY = y * tileSize + tileSize / 2.0f;
                imageIndex = 1;
                imageWidth = 256;
                imageHeight = 128;
                break;
            case 37: // 下向き
                chipLeftX = x * tileSize + tileSize / 2.0f;
                chipCenterY = y * tileSize + tileSize * 3;
                imageIndex = 3;
                imageWidth = 128;
                imageHeight = 256;
                break;
            }

            // 有効なインデックスの場合のみ描画
            if(imageIndex >= 0 && imageIndex < 4)
            {
                // 対応する視野情報を探す
                bool visionIsCooldown = false;
                for(size_t v = 0; v < _visions.size(); v++)
                {
                    const VisionInfo& vision = _visions[v];
                    // 視野の原点とチップ位置が一致するかチェック
                    float visionTileX = (vision.origin.x - tileSize / 2.0f) / tileSize;
                    float visionTileY = (vision.origin.y - tileSize / 2.0f) / tileSize;
                    if(abs((int)visionTileX - x) <= 1 && abs((int)visionTileY - y) <= 1)
                    {
                        visionIsCooldown = vision.isCooldown;
                        break;
                    }
                }

                // クールダウン中は描画をスキップ
                if(visionIsCooldown)
                {
                    continue;
                }

                // 通常の点滅効果の透明度計算
                float alpha = _maxAlpha;
                if(_isBlinking)
                {
                    float progress = (float)_blinkTimer / _blinkCycle;
                    float sinValue = sinf(progress * 2.0f * PI);
                    alpha = _minAlpha + (_maxAlpha - _minAlpha) * (sinValue * 0.5f + 0.5f);
                }
                int alphaValue = (int)(alpha * (255.0f - 70.0f) + 70.0f);

                // 透明度設定
                SetDrawBlendMode(DX_BLENDMODE_ALPHA, alphaValue);

                // 監視カメラを描画
                VECTOR world = VGet(chipLeftX, chipCenterY, 0.0f);
                MyDrawModiGraph(mView, world, 1.f, 0.f, imageWidth, imageHeight, _cgVigilancecg[imageIndex]);

                // 描画モードを元に戻す
                SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            }
        }
    }
}

// 警戒度を増加させる
void VigilanceCamera::AddGlobalVigilance(int amount)
{
    _globalVigilance += amount;
    if(_globalVigilance > _globalVigilanceMax)
    {
        _globalVigilance = _globalVigilanceMax;
    }
}

// 警戒度をリセットする
void VigilanceCamera::SetBlinkParameters(int timer, float cycle, float minAlpha, float maxAlpha, bool isBlinking)
{
    _blinkTimer = timer;
    _blinkCycle = cycle;
    _minAlpha = minAlpha;
    _maxAlpha = maxAlpha;
    _isBlinking = isBlinking;
}

// 警戒度に応じた画面縁の点滅描画
void VigilanceCamera::DrawVigilanceScreenEdge()
{
    if(!_isBlinking) return;

    int vigilanceLevel = GetGlobalVigilance();
    if(vigilanceLevel < 60) return;

    // 警戒度に応じた色を決定
    unsigned int edgeColor = GetColor(255, 255, 255); // デフォルト（白）
    int edgeWidth = 8; // 縁の幅

    if(vigilanceLevel < 90 && vigilanceLevel >= 60)
    {
        // 中警戒：黄色
        edgeColor = GetColor(255, 255, 0);
        edgeWidth = 8;
    }
    else if(vigilanceLevel >= 90)
    {
        // 最高警戒：赤色
        edgeColor = GetColor(255, 0, 0);
        edgeWidth = 12;
    }

    // 点滅の透明度を計算
    float progress = (float)_blinkTimer / _blinkCycle;								// 0.0～1.0の進行度
    float sinValue = sinf(progress * 2.0f * PI);									// サイン波で点滅
    float alpha = _minAlpha + (_maxAlpha - _minAlpha) * (sinValue * 0.5f + 0.5f);	// 0.0～1.0の透明度

    // 警戒度が高いほど点滅が速くなる
    float speedMultiplier = 1.0f + (vigilanceLevel / 100.0f) * 2.0f;				// 1.0～3.0の速度倍率
    float fastProgress = fmod(progress * speedMultiplier, 1.0f);					// 速い進行度
    float fastSinValue = sinf(fastProgress * 2.0f * PI);							// サイン波
    alpha = _minAlpha + (_maxAlpha - _minAlpha) * (fastSinValue * 0.5f + 0.5f);		// 0.0～1.0の透明度

    int alphaValue = (int)(alpha * 255.0f);	// 0～255の透明度に変換

    // 透明度設定
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, alphaValue);

    // 画面の縁を描画（固定座標）
    // 上の縁
    DrawBox(0, 0, SCREEN_W, edgeWidth, edgeColor, TRUE);
    // 下の縁
    DrawBox(0, SCREEN_H - edgeWidth, SCREEN_W, SCREEN_H, edgeColor, TRUE);
    // 左の縁
    DrawBox(0, 0, edgeWidth, SCREEN_H, edgeColor, TRUE);
    // 右の縁
    DrawBox(SCREEN_W - edgeWidth, 0, SCREEN_W, SCREEN_H, edgeColor, TRUE);

    // 描画モードを元に戻す
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

