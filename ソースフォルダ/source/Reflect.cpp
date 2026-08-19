#include "Reflect.h"
#include "SceneGameMain.h"
#include "winmain.h"
#include "gamemain.h"
#include <cmath>
#include <algorithm>

extern Music* gMusic;
extern GameRecorder gGameRecorder;
extern SceneGameMain* gSceneGameMain;
extern MapData* gMapData;

const int LINE_LENGTH = 50;

Reflect::Reflect()
{
    // LineInfo初期化
	_lineInfo._isActive = false;                // ラインがアクティブかどうか
	_lineInfo.startPos = VGet(0, 0, 0);         // 始点
	_lineInfo.endPos = VGet(0, 0, 0);           // 終点
	_lineInfo.dirVec = VGet(0, 0, 0);           // 進行方向（正規化ベクトル）
	_lineInfo._speed = 30.0f;                   // 速度（1フレームの進み幅）
	_lineInfo._refcount = 0;                    // 反射回数
	_lineInfo._noHitFrame = 3;                  // 0なら通常判定、1以上なら当たり判定無効
	_lineInfo._lastHitChipX = -1;               // 最後に当たったチップのX座標
	_lineInfo._lastHitChipY = -1;               // 最後に当たったチップのY座標
	_lineInfo.originalDirVec = VGet(0, 0, 0);   // 初期値をゼロベクトルに設定
	_lineInfo.bottan = false;                   // ボタンが押されたかどうか
	_lineInfo.bulletHitActive = false;          // 弾が当たったかどうか
	_lineInfo.bulletHitEffectActive = false;    // 弾が当たったときのエフェクトがアクティブかどうか
	_lineInfo.gimmickHit = false;               // ギミックに当たったかどうか
	_lineInfo.bulletHitPos = VGet(0, 0, 0);     // 弾が当たった位置
	_lineInfo.reflectDrawPos = VGet(0, 0, 0);   // 反射座標
	_lineInfo.reflectDrawDir = VGet(0, 0, 0);   // 反射方向ベクトル
	_lineInfo.bulletHitEffectFrame = 0;         // 弾が当たったときのエフェクトのフレーム数
	_lineInfo.reflectDrawFrame = 0;             // 何フレーム描画するか（例: 8フレーム）
	_lineInfo.hitGimmickIndex = 0;              // 当たったギミックのインデックス
	_lineInfo.hitChipType = 0;                  // 衝突したチップの種類

    // StickInfo初期化
	_stickInfo._angleDeg = 0.0f;        // スティックの角度（度）
	_stickInfo._lastAngleRad = 0.0f;    // スティックの前回の角度（ラジアン）
	_stickInfo._wasActive = false;      // 前フレームでスティックが倒れていたか    
	_stickInfo._x = 0.0f;               // X成分
	_stickInfo._y = 0.0f;               // Y成分
	_stickInfo._endX = 0;               // スティックの終了座標X
	_stickInfo._endY = 0;               // スティックの終了座標Y
	_stickInfo._lastVec = VGet(0, 0, 0);// 最後に倒していたときのベクトル（正規化）

	_sceneGameMain = nullptr;// シーンゲームメインのポインタ初期化
}

Reflect::~Reflect()
{

}

void Reflect::Initialize(SceneGameMain* sceneGameMain)
{
	_sceneGameMain = sceneGameMain;// シーンゲームメインのポインタを保存
}

void Reflect::Process()
{
	// シーンゲームメインが存在しない場合は処理を中断
    if (!_sceneGameMain) return;

	// スティック入力の処理
	StickInput();

	// 弾の移動処理
    if (_lineInfo._isActive)
    {
		BulletMovement();// 弾の移動処理
    }

    // ワープマネージャーとスティック状態の更新
    _sceneGameMain->_warpManager.IsWarpActive();

    // ギミック反射フラグのリセット
    if (_lineInfo._lastHitChipX == -1 && _lineInfo._lastHitChipY == -1 && _lineInfo._noHitFrame <= 0)
    {
		_lineInfo._lastHitChipX = 0;// ギミック用に0でリセット
		_lineInfo._lastHitChipY = 0;// ギミック用に0でリセット
    }
}

// スティック入力の処理
void Reflect::StickInput()
{
    // プレイヤー座標取得
    int playerX = 0, playerY = 0, playerW = 0, playerH = 0;
    int playerIndex = -1;

    for (int i = 0; i < CHARA_MAX; i++)
    {
        if (_sceneGameMain->Chara[i].type == CHARA_TYPE_PLAYER1)
        {
            // プレイヤーインデックスを保存
			playerIndex = i;    

            // プレイヤーX座標
			playerX = _sceneGameMain->Chara[i].x;   
			playerY = _sceneGameMain->Chara[i].y; 

            // モーションフレームから画像サイズを取得
            int frameId = _sceneGameMain->SearchFrame(tblMotion[_sceneGameMain->Chara[i].motId].item[_sceneGameMain->Chara[i].motcnt].frameId);
            playerW = tblFrame[frameId].w;
            playerH = tblFrame[frameId].h;

            // プレイヤー画像の中心座標を計算
            playerX = playerX - tblFrame[frameId].cx + playerW / 2;
            playerY = playerY - tblFrame[frameId].cy + playerH / 2;
            break;
        }
    }

	// 弾が当たったかどうかリセット
    _lineInfo.bulletHitActive = false;

	float x = gPad._m[0]._dirX;                 // スティックのX成分
	float y = gPad._m[0]._dirY;                 // スティックのY成分
	float threshold = 10.0f;                    // スティックの有効閾値
	float stickLen = sqrt(x * x + y * y);       // スティックの長さ
	bool stickActive = (stickLen > threshold);  // スティックが倒されているかどうか

    _stickInfo._x = x;
    _stickInfo._y = y;

    // プレイヤー1が存在し、controlmode==1のときのみ処理
    if (playerIndex != -1 && _sceneGameMain->Chara[playerIndex].controlmode == 1 && !_sceneGameMain->_cam._CameraMove)
    {
		// スティックが倒されている場合、最後に倒していた角度とベクトルを更新
        if (stickActive)
        {
            _stickInfo._lastAngleRad = atan2f(y, x);
            _stickInfo._lastVec = VGet(x, y, 0.0f);
        }

        // スティックの角度を計算
        if (stickLen > threshold)
        {
            float angle = atan2f(y, x);
            _stickInfo._angleDeg = angle * 180.0f / 3.14159f;
        }
        else
        {
            _stickInfo._angleDeg = 0.0f;
        }

        // スティックが倒されていて、かつRTボタンが押された瞬間
        if (stickActive && (gPad._trg & PAD_INPUT_21) && !_lineInfo._isActive)
        {
            VECTOR playerPos = VGet((float)playerX, (float)playerY, 0.0f);
            VECTOR dirVec = VNorm(VScale(_stickInfo._lastVec, 1.0f));

            _lineInfo.startPos = playerPos;
            _lineInfo.dirVec = dirVec;
            _lineInfo.originalDirVec = dirVec;
            _lineInfo._isActive = true;
            _lineInfo._refcount = 0;
            _lineInfo._noHitFrame = 3;

            gMusic->StopAllVoiceSE();
            gMusic->PlaySE(SE_ATTACK_VOICE);
            gGameRecorder.AddShot();
        }
    }
    // スティックが倒されていたかどうか
	_stickInfo._wasActive = stickActive;
}


// 弾の移動処理
void Reflect::BulletMovement()
{
    int steps = 8;
    float stepSpeed = _lineInfo._speed / steps;

    _sceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_2, (int)_lineInfo.startPos.x, (int)_lineInfo.startPos.y);

	_stickInfo._angleDeg = 0.0f;    // 移動中は角度リセット
	_stickInfo._lastAngleRad = 0.0f;// 移動中は前回の角度リセット

    for (int s = 0; s < steps; ++s)
    {
		VECTOR prevPos = _lineInfo.startPos;                    // 現在の位置を保存
		VECTOR moveVec = VScale(_lineInfo.dirVec, stepSpeed);   // 移動ベクトル計算
		VECTOR nextPos = VAdd(_lineInfo.startPos, moveVec);     // 次の位置計算

        // 無敵フレームのカウントダウン
        if (_lineInfo._noHitFrame > 0)
        {
            _lineInfo._noHitFrame--;
            _lineInfo.startPos = nextPos;
            continue;
        }

		CollisionDetection();// 衝突判定処理

        // プレイヤーのライフが0以下なら線を消す
        int playerIndex = -1;
        for (int j = 0; j < CHARA_MAX; j++)
        {
            if (_sceneGameMain->Chara[j].type == CHARA_TYPE_PLAYER1)
            {
                playerIndex = j;
                break;
            }
        }

		// プレイヤーのライフが0以下なら線を消す
        if (playerIndex != -1 && _sceneGameMain->Chara[playerIndex].hp <= 0)
        {
			_lineInfo._isActive = false;                        // ラインを非アクティブにする
			_sceneGameMain->Chara[playerIndex].controlmode = 0; // プレイヤーの操作を無効化
			_lineInfo._refcount = 0;                            // 反射回数リセット
            break;
        }

        // 反射回数が3回以上なら終了し、プレイヤーをテレポート
        if (_lineInfo._refcount >= 3)
        {
			PlayerTeleport(playerIndex);// プレイヤーをテレポート
			_lineInfo._refcount = 0;    // 反射回数リセット
            break;
        }
    }
}


// 衝突判定処理
void Reflect::CollisionDetection()
{
    VECTOR nextPos = VAdd(_lineInfo.startPos, VScale(_lineInfo.dirVec, _lineInfo._speed / 8));

    // 衝突判定用の円の設定
	float circleRadius = 10.0f; // 弾の半径
    int tileSize = _sceneGameMain->_mapData->GetTileSize();

	bool hit = false;                   // 衝突が検出されたかどうか
	VECTOR hitNormal = VGet(0, 0, 0);   // 衝突時の法線ベクトル
	int hitChipX = -1, hitChipY = -1;   // 衝突したチップの座標

    // タイル衝突判定
    hit = CheckTileCollision(nextPos, circleRadius, tileSize, hitNormal, hitChipX, hitChipY);

    // 他オブジェクトとの当たり判定
    _sceneGameMain->_enemy.CheckBulletEnemyHit();
    _sceneGameMain->_enemy2.CheckBulletEnemy2Hit();
    _sceneGameMain->_items.CheckBulletItemHit();
    _sceneGameMain->_gimmick.CheckBulletGimmickHit();

    bool gimmickReflected = false;

	// ギミックでの反射があった場合、マップチップ処理をスキップ
    if (_lineInfo._refcount > 0 && _lineInfo._lastHitChipX == -1)
    {
        gimmickReflected = true;
    }

    // 反射処理
    if (hit && !gimmickReflected)
    {
		Reflection(hit, hitNormal, hitChipX, hitChipY);// 反射処理
    }
    else
    {
		_lineInfo.startPos = nextPos;// 衝突がない場合は位置を更新
    }
}


// タイル衝突判定
bool Reflect::CheckTileCollision(VECTOR nextPos, float circleRadius, int tileSize,
    VECTOR& hitNormal, int& hitChipX, int& hitChipY)
{
    // 周辺のタイルをチェック
    int leftTile = (int)((nextPos.x - circleRadius) / tileSize);
    int rightTile = (int)((nextPos.x + circleRadius) / tileSize);
    int topTile = (int)((nextPos.y - circleRadius) / tileSize);
    int bottomTile = (int)((nextPos.y + circleRadius) / tileSize);

    // 範囲制限
    leftTile = max(0, leftTile);
    rightTile = min(rightTile, _sceneGameMain->_mapData->GetWorldSizeW() / tileSize - 1);
    topTile = max(0, topTile);
    bottomTile = min(bottomTile, _sceneGameMain->_mapData->GetWorldSizeH() / tileSize - 1);

    // タイル検索
    for (int ty = topTile; ty <= bottomTile; ty++)
    {
        for (int tx = leftTile; tx <= rightTile; tx++)
        {
            int chipType = _sceneGameMain->_mapData->CheckHitMapChip(tx, ty);
            if (chipType != 0)
            {
				// タイルの左上座標
                float tileX = tx * tileSize;
                float tileY = ty * tileSize;

                // 円と矩形の当たり判定
                if (IsHitRectCircle((int)nextPos.x, (int)nextPos.y, (int)circleRadius,
                    tileX, tileY, tileSize, tileSize))
                {
					hitChipX = tx;// 衝突したチップのX座標
					hitChipY = ty;// 衝突したチップのY座標
					_lineInfo.hitChipType = chipType;// 衝突したチップの種類を保存
					_lineInfo.bulletHitPos = nextPos;// 衝突位置の記録

					hitNormal = CalculateHitNormal(nextPos, tileX, tileY, tileSize);// 法線計算
                    return true;
                }
            }
        }
    }
    return false;
}


// 法線計算
VECTOR Reflect::CalculateHitNormal(VECTOR nextPos, float tileX, float tileY, int tileSize)
{
    // 進入方向に基づいて法線を決定
    float distLeft = nextPos.x - tileX;
    float distRight = tileX + tileSize - nextPos.x;
    float distTop = nextPos.y - tileY;
    float distBottom = tileY + tileSize - nextPos.y;
	float minDist = min(min(distLeft, distRight), min(distTop, distBottom));// 最小距離

	// 最小距離に基づいて法線を決定
    if (minDist == distLeft && _lineInfo.dirVec.x > 0)
        return VGet(-1, 0, 0);
    else if (minDist == distRight && _lineInfo.dirVec.x < 0)
        return VGet(1, 0, 0);
    else if (minDist == distTop && _lineInfo.dirVec.y > 0)
        return VGet(0, -1, 0);
    else if (minDist == distBottom && _lineInfo.dirVec.y < 0)
        return VGet(0, 1, 0);
	else// 角の場合
    {
        VECTOR hitNormal = VScale(_lineInfo.dirVec, -1.0f);
        return VNorm(hitNormal);
    }
}


// 反射処理
void Reflect::Reflection(bool hit, VECTOR hitNormal, int hitChipX, int hitChipY)
{
    // 反射位置のデバッグ描画
    _lineInfo.reflectDrawPos = _lineInfo.bulletHitPos;
    _lineInfo.reflectDrawFrame = 8;

    int collisionType = _sceneGameMain->_mapData->GetCollisionType(_lineInfo.hitChipType);

    // すり抜けチップの場合
    if (collisionType == 4 || collisionType == -1)
    {
        _lineInfo.startPos = VAdd(_lineInfo.startPos, VScale(_lineInfo.dirVec, _lineInfo._speed / 8));
        return;
    }

	// プレイヤーインデックス取得
    int playerIndex = -1;
    for (int j = 0; j < CHARA_MAX; j++)
    {
        if (_sceneGameMain->Chara[j].type == CHARA_TYPE_PLAYER1)
        {
            playerIndex = j;
            break;
        }
    }

    int tileSize = _sceneGameMain->_mapData->GetTileSize();

    // 特殊チップ処理
    if (!_sceneGameMain->_bosskill)
    {
		SpecialChips(hitChipX, hitChipY, tileSize, playerIndex);// 特殊チップ処理
    }
}


// 特殊チップ処理
void Reflect::SpecialChips(int hitChipX, int hitChipY, int tileSize, int playerIndex)
{
	float dot = 0.0f;// 法線との内積
	VECTOR reflect = VGet(0.0f, 0.0f, 0.0f);// 反射ベクトル
	VECTOR hitNormal = CalculateHitNormal(_lineInfo.bulletHitPos, hitChipX * tileSize, hitChipY * tileSize, tileSize);// 法線計算

	// チップタイプに応じた処理
    switch (_lineInfo.hitChipType)
    {
    // 信号状態即死壁
    case 68: 
        if (playerIndex >= 0)
        {
            dot = VDot(_lineInfo.dirVec, hitNormal);
            reflect = VSub(_lineInfo.dirVec, VScale(hitNormal, 2.0f * dot));
            _lineInfo.dirVec = VNorm(reflect);
            _lineInfo._refcount = 3;
            _lineInfo.reflectDrawDir = _lineInfo.dirVec;
            _lineInfo._noHitFrame = 5;
            _lineInfo._lastHitChipX = hitChipX;
            _lineInfo._lastHitChipY = hitChipY;
            _sceneGameMain->Chara[playerIndex].hp = 0;
            _sceneGameMain->Chara[playerIndex].hh = 10;
            _sceneGameMain->Chara[playerIndex].hy = -10;
			_sceneGameMain->Chara[playerIndex].hw = 40;
            _sceneGameMain->_isPause = true;
            _sceneGameMain->_Pausecnt = 0;
            _sceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, _lineInfo.bulletHitPos.x, _lineInfo.bulletHitPos.y);
            gMusic->StopAllReflectSE();
            gMusic->PlaySE(SE_SIGNAL_DEATH);
        }
        break;
    // 反射しない壁
    case 69: 
        dot = VDot(_lineInfo.dirVec, hitNormal);
        reflect = VSub(_lineInfo.dirVec, VScale(hitNormal, 2.0f * dot));
        _lineInfo.dirVec = VNorm(reflect);
        _lineInfo._refcount = 3;
        _lineInfo.reflectDrawDir = _lineInfo.dirVec;
        _lineInfo._noHitFrame = 5;
        _lineInfo._lastHitChipX = hitChipX;
        _lineInfo._lastHitChipY = hitChipY;
        _sceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, _lineInfo.bulletHitPos.x, _lineInfo.bulletHitPos.y);
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_SIGNAL_NORMAL);
        break;
    // 両状態即死壁
    case 70: 
        if (playerIndex >= 0)
        {
            dot = VDot(_lineInfo.dirVec, hitNormal);
            reflect = VSub(_lineInfo.dirVec, VScale(hitNormal, 2.0f * dot));
            _lineInfo.dirVec = VNorm(reflect);
            _lineInfo._refcount = 3;
            _lineInfo.reflectDrawDir = _lineInfo.dirVec;
            _lineInfo._noHitFrame = 5;
            _lineInfo._lastHitChipX = hitChipX;
            _lineInfo._lastHitChipY = hitChipY;
            _sceneGameMain->Chara[playerIndex].hp = 0;
            _sceneGameMain->_isPause = true;
            _sceneGameMain->_Pausecnt = 0;
            _sceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, _lineInfo.bulletHitPos.x, _lineInfo.bulletHitPos.y);
            gMusic->StopAllReflectSE();
            gMusic->PlaySE(SE_INSTANT_DEATH);
        }
        break;
    // 壊せる壁
    case 79: 
		// チップを0に置き換え
        _sceneGameMain->_mapData->SetMapChip(hitChipX, hitChipY, 0);
        {
            int worldX = hitChipX * tileSize + tileSize / 2;
            int worldY = hitChipY * tileSize + tileSize / 2;
            _sceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_9, worldX, worldY);
        }
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_GLASS_BREAK);
        _sceneGameMain->_shakeFrame = 5;
        _sceneGameMain->_shakePower = 4.0f;
        break;
    //スイッチ
    case 42:
    case 43:
    {
		// チップ番号42と43の入れ替え
        int mapWidth = _sceneGameMain->_mapData->GetWorldSizeW() / tileSize;
        int mapHeight = _sceneGameMain->_mapData->GetWorldSizeH() / tileSize;
        for (int y = 0; y < mapHeight; ++y)
        {
            for (int x = 0; x < mapWidth; ++x)
            {
                int chipNo = _sceneGameMain->_mapData->CheckHitMapChip(x, y);
                if (chipNo == 42)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 43);
                }
                else if (chipNo == 43)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 42);
                }
            }
        }
        // チップ番号38～41の入れ替え
        for (int y = 0; y < mapHeight; ++y)
        {
            for (int x = 0; x < mapWidth; ++x)
            {
                int chipNo = _sceneGameMain->_mapData->CheckHitMapChip(x, y);
                if (chipNo == 38)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 40);
                }
                else if (chipNo == 40)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 38);
                }
                else if (chipNo == 39)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 41);
                }
                else if (chipNo == 41)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 39);
                }
            }
        }
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_SWITCH);
        _sceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, _lineInfo.bulletHitPos.x, _lineInfo.bulletHitPos.y);
        dot = VDot(_lineInfo.dirVec, hitNormal);
        reflect = VSub(_lineInfo.dirVec, VScale(hitNormal, 2.0f * dot));
        _lineInfo.dirVec = VNorm(reflect);
        _lineInfo._refcount++;
        _lineInfo.reflectDrawDir = _lineInfo.dirVec;
        _lineInfo._noHitFrame = 5;
        _lineInfo._lastHitChipX = hitChipX;
        _lineInfo._lastHitChipY = hitChipY;
    }
    break;
	//ワープポイント
    case 71:
    case 105:
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_WARP);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 71, 75, tileSize);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 105, 75, tileSize);
        break;
    case 72:
    case 106:
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_WARP);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 72, 76, tileSize);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 106, 76, tileSize);
        break;
    case 73:
    case 107:
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_WARP);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 73, 77, tileSize);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 107, 77, tileSize);
        break;
    case 74:
    case 108:
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_WARP);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 74, 78, tileSize);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 108, 78, tileSize);
        break;
    case 109:
    case 110:
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_WARP);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 109, 113, tileSize);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 110, 113, tileSize);
        break;
    case 111:
    case 112:
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_WARP);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 111, 114, tileSize);
        _sceneGameMain->_warpManager.WarpToOtherPoint(hitChipX, hitChipY, 112, 114, tileSize);
        break;
    //ボスコア
    case 92:
    case 93:
    case 94:
    case 95:
    case 96:
    case 97:
    case 98:
    case 99:
    case 100:
    {
        int mapWidth = gMapData->GetWorldSizeW() / tileSize;
        int mapHeight = gMapData->GetWorldSizeH() / tileSize;
        for (int y = 0; y < mapHeight; ++y)
        {
            for (int x = 0; x < mapWidth; ++x)
            {
                int chipNo = gMapData->CheckHitMapChip(x, y);
                if (chipNo == 92 || chipNo == 93 || chipNo == 94 || chipNo == 95 ||
                    chipNo == 96 || chipNo == 97 || chipNo == 98 || chipNo == 99 || chipNo == 100)
                {
                    gMapData->SetMapChip(x, y, 0);
                    gSceneGameMain->_bosskill = true;
                }
            }
        }
    }
    break;
    //コア
    case 84:
    case 85:
    case 86:
    case 87:
    {
        int mapWidth = _sceneGameMain->_mapData->GetWorldSizeW() / tileSize;
        int mapHeight = _sceneGameMain->_mapData->GetWorldSizeH() / tileSize;
        for (int y = 0; y < mapHeight; ++y)
        {
            for (int x = 0; x < mapWidth; ++x)
            {
                int chipNo = _sceneGameMain->_mapData->CheckHitMapChip(x, y);
                if (chipNo == 84 || chipNo == 85 || chipNo == 86 || chipNo == 87 || chipNo == 101)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 0);
                }
            }
        }
        gMusic->PlaySE(SE_BOSS_CORE);
    }
    break;
    //コア
    case 88:
    case 89:
    case 90:
    case 91:
    {
        int mapWidth = _sceneGameMain->_mapData->GetWorldSizeW() / tileSize;
        int mapHeight = _sceneGameMain->_mapData->GetWorldSizeH() / tileSize;
        for (int y = 0; y < mapHeight; ++y)
        {
            for (int x = 0; x < mapWidth; ++x)
            {
                int chipNo = _sceneGameMain->_mapData->CheckHitMapChip(x, y);
                if (chipNo == 88 || chipNo == 89 || chipNo == 90 || chipNo == 91 || chipNo == 102)
                {
                    _sceneGameMain->_mapData->SetMapChip(x, y, 0);
                }
            }
        }
        gMusic->PlaySE(SE_BOSS_CORE);
    }
    break;
    default: // 通常の反射壁
        dot = VDot(_lineInfo.dirVec, hitNormal);
        reflect = VSub(_lineInfo.dirVec, VScale(hitNormal, 2.0f * dot));
        _lineInfo.dirVec = VNorm(reflect);
        _lineInfo._refcount++;
        _lineInfo.reflectDrawDir = _lineInfo.dirVec;
        _lineInfo._noHitFrame = 5;
        _lineInfo._lastHitChipX = hitChipX;
        _lineInfo._lastHitChipY = hitChipY;
        _sceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, _lineInfo.bulletHitPos.x, _lineInfo.bulletHitPos.y);
        gMusic->StopAllReflectSE();
        gMusic->PlaySE(SE_REFLECT);
        break;
    }
}

// プレイヤーをテレポートさせる処理
void Reflect::PlayerTeleport(int playerIndex)
{
    // ワープ一時停止中は通常のテレポート処理を行わない
    if (!_sceneGameMain->_warpManager._warpInfo._warpPauseActive)
    {
        _lineInfo._isActive = false;			// 線を非アクティブにする

        // プレイヤーをテレポート
        if (_sceneGameMain->Chara[playerIndex].type == CHARA_TYPE_PLAYER1)
        {
            // 最終位置を線の先端に設定
            VECTOR finalPos = VAdd(_lineInfo.startPos, VScale(_lineInfo.dirVec, LINE_LENGTH));

            // キャラのサイズ分だけずらす
            int frameId = _sceneGameMain->SearchFrame(tblMotion[_sceneGameMain->Chara[playerIndex].motId].item[_sceneGameMain->Chara[playerIndex].motcnt].frameId);
            int charaW = tblFrame[frameId].w;
            int charaH = tblFrame[frameId].h;

            _sceneGameMain->Chara[playerIndex].x = (int)finalPos.x;	// プレイヤーをテレポート
            _sceneGameMain->Chara[playerIndex].y = (int)finalPos.y;	// プレイヤーをテレポート

            // tp直後の当たり判定
            MYRECT rc = _sceneGameMain->GetHitRectFromChara(playerIndex);

            // マップチップとの重なり判定
            MapData::HITSLIDE hitSlide = _sceneGameMain->_mapData->IsHitBox(rc.x, rc.y, rc.w, rc.h, 0, 0);

            int mx = 0;
            int my = 0;

            // X方向とY方向の重なり量で押し出し方向を決定
            if (hitSlide.hit != 0)
            {

                // X方向とY方向の重なり量で押し出し方向を決定
                if (std::abs(hitSlide.slide_x) > std::abs(hitSlide.slide_y))
                {
                    // X方向の重なりが大きい場合は、X方向に押し出す
                    if (hitSlide.slide_x > 0)
                    {
                        mx = charaW;	// 右方向に押し出す
                    }
                    else
                    {
                        mx = -charaW;	// 左方向に押し出す
                    }
                    my = 0;			// Y方向は押し出さない
                }
                else
                {
                    // Y方向の重なりが大きい場合は、Y方向に押し出す
                    if (hitSlide.slide_y > 0)
                    {
                        my = charaH;	// 下方向に押し出す
                    }
                    else
                    {
                        my = -charaH;	// 上方向に押し出す
                    }
                    mx = 0;			// X方向は押し出さない
                }
                // 押し出しを複数回試す
                for (int n = 0; n < 8; n++)
                {
                    if (_sceneGameMain->CheckCharaMove(playerIndex, mx, my) == 0)
                        break;
                }
            }
            _sceneGameMain->Chara[playerIndex].controlmode = 0;	// テレポート後はコントロールモードを無効化
        }
    }
    _lineInfo._refcount = 0;// 反射回数をリセット
}
