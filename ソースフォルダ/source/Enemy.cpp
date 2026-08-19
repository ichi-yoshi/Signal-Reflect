#include "Enemy.h"
#include "SceneGameMain.h"
#include "Character.h"
#include "player.h"
#include "DxLib.h"
#include "mymath.h"
#include "MapData.h"
#include <cmath>
#include "mydraw.h"
#include "VigilanceCamera.h"
#include "music.h"

extern SceneGameMain* gSceneGameMain;
extern Music* gMusic;
extern Enemy gEnemy;


Enemy::Enemy()
{
    // 敵の初期化
    for(int i = 0; i < MAX_ENEMY; i++)
    {
        enemies[i].isActive = false;
        enemies[i].isFading = false;
        enemies[i].fadeTimer = 0;
        enemies[i].fadeMaxTime = 180;
        enemies[i].playerFound = false;
		enemies[i].attackTimer = 0; // 攻撃タイマー初期化
    }

    // 画像の読み込み（実際のファイルパスに変更してください）
    LoadDivGraph("res/motion/enemy_1/enemy1_move.png", 17, 17, 1, 128, 128, &_cgEnemy[PT_ENEMY_WALK]);
	LoadDivGraph("res/motion/enemy_1/enemy1_attack.png", 17, 17, 1, 128, 128, &_cgEnemy[PT_ENEMY_ATTACK]);
	LoadDivGraph("res/motion/enemy_1/enemy1_break.png", 17, 17, 1, 128, 128, &_cgEnemy[PT_ENEMY_BREAK]);
	LoadDivGraph("res/Game_UI/alert_UI/alertsensor_small_left_01.png", 1, 1, 1, 256, 128,&_cgVigilance[0]);// 警戒度ゲージ用の分割画像
    LoadDivGraph("res/Game_UI/alert_UI/alertsensor_small_right_01.png", 1, 1, 1, 256, 128, &_cgVigilance[1]);// 警戒度ゲージ用の分割画像

    VigilanceFlame = 0;
}

Enemy::~Enemy()
{
    DeleteGraph(enemies[0].imageHandle);
}

// 敵の数を返す
int Enemy::GetEnemyCount() const
{
    int count = 0;
    for(int i = 0; i < MAX_ENEMY; ++i)
    {
        if(enemies[i].type != ENEMY_TYPE_NONE)
        {
            ++count;
        }
    }
    return count;
}

// 指定インデックスの当たり判定矩形を返す
MYRECT Enemy::GetEnemyRect(int index) const
{
    MYRECT rc = { 0, 0, 0, 0 };
    if(index >= 0 && index < MAX_ENEMY && enemies[index].type != ENEMY_TYPE_NONE)
    {
        // 透明化中は当たり判定を無効にする
        if(enemies[index].isFading)
        {
            return rc;
        }
        rc.x = enemies[index].x + enemies[index].hx;
        rc.y = enemies[index].y + enemies[index].hy;
        rc.w = enemies[index].w;
        rc.h = enemies[index].h;
    }
    return rc;
}

void Enemy::EnemyChangeMotion(int index, int motion)
{
    if(enemies[index].motId != motion)
    {
        enemies[index].motId = motion;
        enemies[index].motcnt = 0;
        enemies[index].animcnt = 0;
    }
}

// 敵を追加する関数（タイプ、X座標、Y座標、向き）
int Enemy::AddEnemy(int type, int x, int y, int arrow)
{
    for(int i = 0; i < MAX_ENEMY; i++)
    {
        if(!enemies[i].isActive)
        {
            enemies[i].x = x;           // 位置座標
            enemies[i].y = y;
            enemies[i].type = type;     // 敵のタイプ(CHARA_TYPE_xxxx_POINT)
            enemies[i].arrow = arrow;   // 向き(-1:左, 1:右)
            enemies[i].useGravity = 1;  // 重力処理を有効にする

            // タイプに応じたサイズ設定
            switch(enemies[i].type)
            {
            case CHARA_TYPE_ENEMY_POINT_0:
            {
                enemies[i].w = 128;
                enemies[i].h = 128;
                enemies[i].gravity = 24;
                if(enemies[i].arrow < 0) 
                {
                    enemies[i].motId = MOTION_ENEMY_WALK_L;  // 左向き
                }
                else 
                {
                    enemies[i].motId = MOTION_ENEMY_WALK;    // 右向き
                }
                break;
            }
            }
            enemies[i].hp = 1;
            enemies[i].speed = 2;
            enemies[i].isActive = true;
            enemies[i].imageHandle = _cgEnemy[type];  // タイプに応じた画像設定
            // 透明化関連の初期化
            enemies[i].isFading = false;
            enemies[i].fadeTimer = 0;
            enemies[i].fadeMaxTime = 180;

            return i;  // 作成した敵のインデックスを返す
        }
    }
    return -1;  // 敵を作成できなかった場合
}

void Enemy::EnemyStand()
{
    for(int i = 0; i < MAX_ENEMY; i++)
    {
        if(enemies[i].isActive && enemies[i].useGravity != 0)
        {
            // 足元座標を計算
            int footX = enemies[i].x + enemies[i].w / 2;
            int footY = enemies[i].y + enemies[i].h;
            int tileSize = 64;
            int footChipX = footX / tileSize;
            int footChipY = footY / tileSize;

            bool onGround = false;
            if(gMapData != nullptr)
            {
                int footChipNo = gMapData->CheckHitMapChip(footChipX, footChipY);
                //空中,壁など、床判定
                if(footChipNo != 0)
                {
                    onGround = true;
                }
            }

            if(onGround)
            {
                // 床に着地したらY座標を揃える
                enemies[i].gravity = 0;
                enemies[i].stand = 1;
                // Y座標を床の上端に合わせる
                enemies[i].y = footChipY * tileSize - enemies[i].h;
            }
            else
            {
                enemies[i].gravity += 1;            // 重力加速度
                enemies[i].y += enemies[i].gravity; // Y座標に加算
                enemies[i].stand = 0;               // 空中フラグ
            }
        }
    }
}
void Enemy::Input()
{
    // 入力処理は特に必要ない
}

void Enemy::CheckEnemyMotion()
{
    int i;
    for(i = 0; i < MAX_ENEMY; i++)
    {
        if(enemies[i].type != ENEMY_TYPE_NONE)
        {
            int motChg = -1;// モーションを変更する場合、ここに指定する
            // モーションは変更されないか？
            if(motChg == -1 || motChg == enemies[i].motId)
            {
                // モーション分移動
                // mx,myに移動値を得る
                int mx, my;
                mx = tblMotion[enemies[i].motId].item[enemies[i].motcnt].mx;
                my = tblMotion[enemies[i].motId].item[enemies[i].motcnt].my;

                // 死亡中は移動しない
                if(!enemies[i].isdie)
                {
                    // 移動してみる
                    enemies[i].x += mx;
                    enemies[i].y += my;
                }

                // 今のモーションのままなので、カウンタを進める
                enemies[i].animcnt++;

                // モーションの今のフレームは終了したか？
                if(tblMotion[enemies[i].motId].item[enemies[i].motcnt].frameCnt <= enemies[i].animcnt)
                {
                    // 次のフレームへ
                    enemies[i].motcnt++;		// モーションの次のフレームへ進める
                    enemies[i].animcnt = 0;	// アニメーションカウンタをリセット

                    // 次のフレームはコマンドか？
                    // コマンドが複数連続で処理できるように、ループをさせておく
                    int loop = 1;			// コマンドがある限りループする
                    while(loop == 1) {
                        // コマンド分岐
                        switch(tblMotion[enemies[i].motId].item[enemies[i].motcnt].frameId)
                        {
                        case CHARA_MOTION_CMD_LOOP:
                        {	// モーションをループする(frameCntにモーションindex指定)
                            int motionIndex = tblMotion[enemies[i].motId].item[enemies[i].motcnt].frameCnt;		// モーションの先頭に戻す
                            enemies[i].motcnt = motionIndex;													// モーションの先頭に戻す
                            break;
                        }
                        case CHARA_MOTION_CMD_MOTION:
                        {	// 別のモーションへ(frameCntはモーションID)
                            int motionId = tblMotion[enemies[i].motId].item[enemies[i].motcnt].frameCnt;		// モーションID
                            EnemyChangeMotion(i, motionId);													// モーションを変更
                            loop = 0;	// ループ終了
                            break;
                        }
                        default:
                        {	// コマンドじゃなかったのでループ終了
                            loop = 0; // ループ終了
                        }
                        }
                    }
                }
            }
            // モーションは変更されるか？
            if(motChg != -1 && motChg != enemies[i].motId)
            {
                // 今と別のモーションに変更
                EnemyChangeMotion(i, motChg);
            }
        }
    }
}

void Enemy::EnemyMove(int type, int i) 
{
    // 死亡中は移動しない
    if(enemies[i].isdie || enemies[i].isFading)
    {
        return;
    }

    // 向いている方向に少しずつ進む
    int mx = 0;
    // --- 加速処理 ---
    int normalSpeed = 2;
    int acceleratedSpeed = 6;
    int fovAngle = 60;    // 視野角60度
    int fovLength = 300;  // 視野距離200px
    int centerX = enemies[i].x + enemies[i].w / 2;
    int centerY = enemies[i].y + enemies[i].h / 2;
    int playerX = gSceneGameMain->Chara[0].x;
    int playerY = gSceneGameMain->Chara[0].y;
    
    // FOV判定
    bool isPlayerInFOV = gSceneGameMain->_vigilanceCamera.IsInEnemyFOV(centerX, centerY, enemies[i].arrow, fovAngle, fovLength, playerX, playerY);

    // FOV判定
    if(isPlayerInFOV&&!gSceneGameMain->_reflect.GetLineInfo()._isActive)
    {
        // プレイヤーを初めて発見した場合のみ警戒度を上げる
        if(!enemies[i].playerFound)
        {
            gSceneGameMain->_vigilanceCamera._globalVigilance += 25; // 警戒度を上げる（1度だけ）
            gMusic->StopAllVoiceSE();
            gMusic->PlaySE(SE_SENSOR_VOICE);
        }
        enemies[i].playerFound = true;
    }
    
	// プレイヤーを発見している場合の処理
    if(enemies[i].playerFound)
    {
        enemies[i].attackTimer++;

        // 発見した瞬間だけSE再生
        if(enemies[i].attackTimer == 1)
        {
            gMusic->StopAllVoiceSE();
            gMusic->PlaySE(SE_SENSOR_VOICE);
        }

		// 攻撃モーションに変更
        if(enemies[i].attackTimer > 0)
        {
            enemies[i].speed = acceleratedSpeed;
            int attackMotion = (enemies[i].arrow < 0) ? MOTION_ENEMY_ATTACK_L : MOTION_ENEMY_ATTACK_R;
            EnemyChangeMotion(i, attackMotion);
            gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_7, centerX, centerY);

            // 攻撃開始時だけ攻撃SE再生
            if(enemies[i].attackTimer == 1)
            {
                gMusic->PlaySE(SE_ENEMY_ATTACK);
            }
        }

		// 攻撃モーション終了後、歩行モーションに戻す（攻撃後280フレーム経過したら）
        if(enemies[i].attackTimer > 280)
        {
            enemies[i].attackTimer = 0;
            enemies[i].playerFound = false; // 攻撃後にリセット
        }
    }
    else 
    {
        enemies[i].speed = normalSpeed; // 視野外なら通常速度
        int walkMotion = (enemies[i].arrow < 0) ? MOTION_ENEMY_WALK_L : MOTION_ENEMY_WALK;
        EnemyChangeMotion(i, walkMotion);
        
    }
    
    mx = enemies[i].arrow * enemies[i].speed;

    int nextX = enemies[i].x + mx;
    int nextY = enemies[i].y;
    //壁の座標（敵の中心の前）
    int frontX = nextX + (mx > 0 ? enemies[i].w : 0);
    int frontY = nextY + enemies[i].h / 2;
    int tileSize = 64;
    int frontChipX = frontX / tileSize;
    int frontChipY = frontY / tileSize;
    // 足元の座標（敵の中心の下）
    int footX = nextX + enemies[i].w / 2;
    int footY = nextY + enemies[i].h;
    int footChipX = footX / tileSize;
    int footChipY = footY / tileSize;

    if(gMapData != nullptr)
    {
        int frontChipNo = gMapData->CheckHitMapChip(frontChipX, frontChipY);// 前方のチップ番号
        int footChipNo = gMapData->CheckHitMapChip(footChipX, footChipY);// 足元のチップ番号
        // 壁や床に当たった場合の処理
        if(frontChipNo != 0 || footChipNo == 0)
        {
            // プレイヤーを発見している場合は向きを変えずその場でアニメーション
            if(enemies[i].playerFound)
            {
                enemies[i].speed = 0;
                // 移動せずその場でアニメーション継続
                // 攻撃モーションを維持
                int attackMotion = (enemies[i].arrow < 0) ? MOTION_ENEMY_ATTACK_L : MOTION_ENEMY_ATTACK_R;
                EnemyChangeMotion(i, attackMotion);
            }
            else
            {
                // プレイヤーを発見していない場合は通常通り向きを変える
                enemies[i].arrow *= -1;
                int currentMotion = (enemies[i].arrow < 0) ? MOTION_ENEMY_WALK_L : MOTION_ENEMY_WALK;
                EnemyChangeMotion(i, currentMotion);
            }
        }
        else
        {
            enemies[i].x = nextX;
        }
    }     
}

// 弾とEnemyの当たり判定（CheckCharaRefrect内などで使用）
void Enemy::CheckBulletEnemyHit()
{
    int enemyCount = GetEnemyCount();
    for(int e = 0; e < enemyCount; ++e)
    {
        for(int i = 0; i < CHARA_MAX; i++)
        {
            MYRECT enemyRect = GetEnemyRect(e);

            if(gSceneGameMain->_reflect.GetLineInfo()._isActive)
            {
                VECTOR bulletPos = gSceneGameMain->_reflect.GetLineInfo().startPos;
                VECTOR enemyPos = VGet(enemyRect.x + enemyRect.w / 2, enemyRect.y + enemyRect.h / 2, 0);

                float dist = VSize(VSub(enemyPos, bulletPos));// 弾とEnemyの距離
                float hitRadius = 64.0f;// 当たり判定の半径
                if(dist < hitRadius)
                {
                    // Enemyの向き
                    int enemyArrow = enemies[e].arrow; // -1:左, 1:右

                    // 弾の進行方向
                    VECTOR dir = gSceneGameMain->_reflect.GetLineInfo().dirVec;

                    // 弾がEnemyの後ろ側から当たったか判定
                    bool isFrontHit = false;
                    if(enemyArrow == 1) // 右向き
                    {
                        if(bulletPos.x < enemyPos.x && dir.x > 0)
                            isFrontHit = true;
                    }
                    else if(enemyArrow == -1) // 左向き
                    {
                        if(bulletPos.x > enemyPos.x && dir.x < 0)
                            isFrontHit = true;
                    }

                    if(isFrontHit)
                    {
                        // 後側ヒットの効果
                        // 死亡アニメーションを開始
                        if(!enemies[e].isdie)
                        {
                            enemies[e].isdie = true;
                            enemies[e].motId = (enemies[e].arrow < 0) ? MOTION_ENEMY_BREAK_L : MOTION_ENEMY_BREAK_R;
                            enemies[e].isFading = true;
                            enemies[e].fadeTimer = 0;
                            gMusic->StopAllVoiceSE();
                            gMusic->PlaySE(SE_ENEMY_BREAK);
                            gMusic->PlaySE(SE_BREAK_VOICE);
                            gSceneGameMain->_shakeFrame = 5;
                            gSceneGameMain->_shakePower = 18.0f;
                        }
                    }
                    else
                    {
                        // 前側ヒットの効果
                        gSceneGameMain->_isPause = true;       // ポーズ状態にする
                        gSceneGameMain->_Pausecnt = 0;         // ポーズカウントをリセット
						gSceneGameMain->_playerKill = true;    // プレイヤーが攻撃を受けたフラグ
                    }
                    gSceneGameMain->_reflect.GetLineInfo()._isActive = false;
                    gSceneGameMain->_reflect.GetLineInfo()._refcount = 3;
                    break;
                }
            }
        }
    }
}

void Enemy::DeleteEnemy(int index)
{
    if(index >= 0 && index < MAX_ENEMY) 
    {
        enemies[index].type = ENEMY_TYPE_NONE;
        enemies[index].isFading = false;
        enemies[index].fadeTimer = 0;
        // 必要なら座標やHPもリセット
    }
}

void Enemy::Process()
{
    CheckEnemyMotion();
    EnemyStand();// 重力処理

    for(int i = 0; i < MAX_ENEMY; i++)
    {
        if(enemies[i].isActive)
        {
            // 敵が倒れた時の破壊エフェクト
            if(enemies[i].isFading)
            {
                // フェードが開始された最初のフレームのみエフェクトを追加
                if(enemies[i].fadeTimer == 0)
                {
                    gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_6, enemies[i].x + enemies[i].w / 2, enemies[i].y + enemies[i].h / 2);
                }

                enemies[i].fadeTimer++;

                // フェード処理が完了したら敵を削除
                if(enemies[i].fadeTimer >= enemies[i].fadeMaxTime)
                {
                    DeleteEnemy(i);
                    continue;
                }
            }
            EnemyMove(enemies[i].type, i);
        }
    }
}

// 警戒度ゲージがマップチップと重なっているかチェック
bool IsGaugeObstructed(int gaugeX, int gaugeY, int gaugeW, int gaugeH)
{
    if(gMapData == nullptr) return false;

    const int tileSize = 64;

    // ゲージの範囲をタイル座標で確認
    int startTileX = gaugeX / tileSize;
    int startTileY = gaugeY / tileSize;
    int endTileX = (gaugeX + gaugeW) / tileSize;
    int endTileY = (gaugeY + gaugeH) / tileSize;

    // ゲージの範囲内にマップチップがあるかチェック
    for(int ty = startTileY; ty <= endTileY; ++ty)
    {
        for(int tx = startTileX; tx <= endTileX; ++tx)
        {
            if(gMapData->CheckHitMapChip(tx, ty) != 0)
            {
                return true; // 障害物がある
            }
        }
    }

    return false; // 障害物なし
}

// ゲージを分割描画する関数（マップチップを避けて描画）
void DrawGaugeWithObstacleAvoidance(int gaugeX, int gaugeY, int gaugeW, int gaugeH, int gaugeHandle, bool turnFlag, int enemyX, int enemyY)
{
    if(gMapData == nullptr)
    {
        // マップデータがない場合は通常描画
        if(turnFlag)
            DrawTurnGraph(gaugeX, gaugeY, gaugeHandle, TRUE);
        else
            DrawGraph(gaugeX, gaugeY, gaugeHandle, TRUE);
        return;
    }


    const int tileSize = 64;
    const int segmentSize = 16; // 細かくチェックする単位

    // 敵の位置（視線の起点）
    // この関数が呼ばれる時点で敵の位置情報が必要
    // 代替として、ゲージの反対端を起点とする
    int startX, startY;
    if(turnFlag) // 右向き
    {
        startX = gaugeX - gaugeW; // ゲージの左端から
        startY = gaugeY + gaugeH / 2;
    }
    else // 左向き
    {
        startX = gaugeX + gaugeW; // ゲージの右端から
        startY = gaugeY + gaugeH / 2;
    }

    // ゲージを小さなセグメントに分割して描画
    for(int y = 0; y < gaugeH; y += segmentSize)
    {
        for(int x = 0; x < gaugeW; x += segmentSize)
        {
            int currentX = gaugeX + x;
            int currentY = gaugeY + y;
            int currentW = (x + segmentSize > gaugeW) ? (gaugeW - x) : segmentSize;
            int currentH = (y + segmentSize > gaugeH) ? (gaugeH - y) : segmentSize;

            // このセグメントの中心座標
            int segmentCenterX = currentX + currentW / 2;
            int segmentCenterY = currentY + currentH / 2;

            //// 視線チェック：起点からこのセグメントまでの視線が通っているか
            //if(CheckLineOfSight(startX, startY, segmentCenterX, segmentCenterY))
            //{
            //    // 視線が通っている場合のみ描画
            //    if(turnFlag)
            //    {
            //        DrawRectGraph(currentX, currentY, x, y, currentW, currentH, gaugeHandle, TRUE, FALSE);
            //    }
            //    else
            //    {
            //        // 左向きの場合：通常描画を追加
            //        DrawRectGraph(currentX, currentY, x, y, currentW, currentH, gaugeHandle, TRUE, FALSE);
            //    }
            //}
            // 視線が遮られている場合は何も描画しない（復活もしない）
            // 視線が通っている場合のみ描画
            if(turnFlag)
            {
                DrawRectGraph(currentX, currentY, x, y, currentW, currentH, gaugeHandle, TRUE, FALSE);
            }
            else
            {
                // 左向きの場合：通常描画を追加
                DrawRectGraph(currentX, currentY, x, y, currentW, currentH, gaugeHandle, TRUE, FALSE);
            }
        }
    }
}

void Enemy::Draw(const MATRIX& mView)
{
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	int x = 0, y = 0;
    // 各敵の描画
    for(int i = 0; i < MAX_ENEMY; i++)
    {
        // アイテムタイプに応じた画像を描画
        int imageIndex = 0; // デフォルトの画像インデックス

        if(enemies[i].type != ENEMY_TYPE_NONE)
        {
            int frameId = gSceneGameMain->SearchFrame(tblMotion[enemies[i].motId].item[enemies[i].motcnt].frameId);
            int cgId = tblFrame[frameId].cgId;
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            // 透明度の計算
            int alpha = 255; // デフォルトは不透明
            if(enemies[i].isFading)
            {
                // 透明化の進行度に応じてアルファ値を計算（255から0へ）
                float fadeProgress = (float)enemies[i].fadeTimer / (float)enemies[i].fadeMaxTime;
                alpha = (int)(255 * (1.0f - fadeProgress));
                if(alpha < 0) alpha = 0;
                if(alpha > 255) alpha = 255;
            }

            if(alpha < 255)
            {
                SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
            }

            // 描画位置の計算
            VECTOR world = VGet(enemies[i].x, enemies[i].y, 0);
            // 画像の中心をworld座標とするので、サイズ/2だけずらす
            world.x += tblFrame[frameId].w / 2;
            world.y += tblFrame[frameId].h / 2;

            if(tblMotion[enemies[i].motId].mirror_lr == 0)
            {
                // 反転しない（右向き）
                MyDrawModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEnemy[cgId]);
            }
            else
            {
                // 反転する（左向き）
                MyDrawTurnModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEnemy[cgId]);
            }
        }

        if(enemies[i].isActive)
        {
            // ワールド座標→画面座標に変換
            VECTOR screenPos = VTransform(VGet(enemies[i].x, enemies[i].y, 0), mView);

            // アイテムタイプに応じた画像を描画
            int imageIndex = 0;                     // デフォルトの画像インデックス
            int fovAngle = 15;                      // 視野角
            int fovLength = 256;                    // 視野距離
            int fovColor = GetColor(255, 255, 0);   // 視野色（黄色）

            switch(enemies[i].type)
            {
            case CHARA_TYPE_ENEMY_POINT_0:
                if(!enemies[i].isFading&&!enemies[i].playerFound)
                {
                   // 警戒度ゲージの表示位置を敵の前側に調整
                    int gaugeX, gaugeY;
                    const int gaugeW = 256; // ゲージの幅
                    const int gaugeH = 128; // ゲージの高さ
                    gaugeY = (int)screenPos.y + enemies[i].h / 8;  // Y座標は敵の下部

                    // 警戒度ゲージを点滅させながら描画
                    float gaugeAlpha = gSceneGameMain->_vigilanceCamera._maxAlpha;
                    if(gSceneGameMain->_vigilanceCamera._isBlinking)
                    {
                        float progress = (float)gSceneGameMain->_vigilanceCamera._blinkTimer / gSceneGameMain->_vigilanceCamera._blinkCycle;
                        float sinValue = sinf(progress * 2.0f * 3.14159265f);
                        gaugeAlpha = gSceneGameMain->_vigilanceCamera._minAlpha + (gSceneGameMain->_vigilanceCamera._maxAlpha - gSceneGameMain->_vigilanceCamera._minAlpha) * (sinValue * 0.5f + 0.5f);
                    }
                    int gaugeAlphaValue = (int)(gaugeAlpha * 255.0f);

                    SetDrawBlendMode(DX_BLENDMODE_ALPHA, gaugeAlphaValue);
                   
                    if(enemies[i].arrow < 0) // 左向きの場合
                    {
                        gaugeX = (int)screenPos.x - gaugeW;  // 敵の左側（前方）

                        // マップチップとの重なりをチェックして分割描画
                        DrawGaugeWithObstacleAvoidance(gaugeX, gaugeY, gaugeW, gaugeH, _cgVigilance[0], false, (int)screenPos.x, (int)screenPos.y);
                    }
                    else// 右向きの場合
                    {
                        gaugeX = (int)screenPos.x +enemies[i].w;  // 敵の右側（前方）

                        // マップチップとの重なりをチェックして分割描画
                        DrawGaugeWithObstacleAvoidance(gaugeX, gaugeY, gaugeW, gaugeH, _cgVigilance[1], true, (int)screenPos.x, (int)screenPos.y);
                    }
                    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
                }
                break;
            }

            ////デバッグ用
            //// 当たり判定（コリジョン）の可視化
            //// 半透明の赤い矩形で表示
            //SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128); // 半透明設定
            //DrawBox(
            //    (int)screenPos.x, (int)screenPos.y,
            //    (int)screenPos.x + enemies[i].w, (int)screenPos.y + enemies[i].h,
            //    GetColor(255, 0, 0), FALSE); // 赤い枠線
            //SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); // ブレンドモードをリセット
        }
    }
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}