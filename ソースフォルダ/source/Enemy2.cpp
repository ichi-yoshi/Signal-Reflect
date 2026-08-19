#include "Enemy2.h"
#include "SceneGameMain.h"
#include "Character.h"
#include "player.h"
#include "DxLib.h"
#include "mymath.h"
#include "MapData.h"
#include <cmath>
#include "mydraw.h"
#include "music.h"

extern SceneGameMain* gSceneGameMain;
extern Music* gMusic;

Enemy2::Enemy2()
{
    // 敵の初期化
    for(int i = 0; i < MAX_ENEMY2; i++)
    {
        enemies2[i].isActive = false;       // 敵を無効にする
        enemies2[i].type = ENEMY2_TYPE_NONE;// 敵のタイプを無効に設定
        enemies2[i].x = 0;                  // 座標を初期化
        enemies2[i].y = 0;                  // 座標を初期化
        bulletCooldown[i] = 0;              // クールダウン用
        enemies2[i].Fainting = 0;           // 気絶フレーム
        enemies2[i].FaintingFlag = false;   // 気絶フラグ
		prevInFOV[i] = false;               // 前フレームの視界内フラグ
		isCharging[i] = false;              // チャージ状態フラグ
        attackTimer[i] = 0;                 // 攻撃タイマー初期化
        isAttacking[i] = false;             // 攻撃待機状態初期化
        enemies2[i].playerFound = false;    // プレイヤー発見フラグ初期化 
		faintingEffect[i] = false;          // 気絶エフェクトフラグ初期化
        faintingBlink[i] = false;           // 気絶点滅フラグ初期化
        faintingBlinkTimer[i] = 0;          // 気絶点滅タイマー初期化
    }

	// 反射弾の初期化
    for(int i = 0; i < MAX_REFLECT_BULLETS; i++)
    {
        reflectBullets[i].active = false;
    }

    // 画像の読み込み（実際のファイルパスに変更してください）
    LoadDivGraph("res/motion/enemy_2/enemy2_run.png", 25, 25, 1, 256, 192, &_cgEnemy2[PT_ENEMY2_WALK]);
    LoadDivGraph("res/motion/enemy_2/enemy2_charge.png", 25, 25, 1, 256, 192, &_cgEnemy2[PT_ENEMY2_ATTACK_CHARGE]);
    LoadDivGraph("res/motion/enemy_2/enemy2_attack.png", 25, 25, 1, 256, 192, &_cgEnemy2[PT_ENEMY2_STUN]);
    LoadDivGraph("res/motion/enemy_2/enemy2_stun.png", 25, 25, 1, 256, 192, &_cgEnemy2[PT_ENEMY2_ATTACK]);
    LoadDivGraph("res/Game_UI/alert_UI/alertsensor_big_left_01.png", 1, 1, 1, 448, 128, &_cgVigilance2[0]);

    VigilanceFlame = 0;     // 警戒度の増減フレーム
}


Enemy2::~Enemy2()
{
    for (int i = 0; i < MAX_ENEMY2; ++i)
    {
        DeleteGraph(enemies2[i].imageHandle);
        DeleteEnemy2(i);
    }
}


// 敵の数を返す
int Enemy2::GetEnemy2Count() const
{
    int count = 0;
    for(int i = 0; i < MAX_ENEMY2; ++i)
    {
        if(enemies2[i].type != ENEMY2_TYPE_NONE)
        {
            ++count;
        }
    }
    return count;
}


// 指定インデックスの当たり判定矩形を返す
MYRECT Enemy2::GetEnemy2Rect(int index) const
{
    MYRECT rc = { 0, 0, 0, 0 };
    if(index >= 0 && index < MAX_ENEMY2 && enemies2[index].type != ENEMY2_TYPE_NONE) 
    {
			if(enemies2[index].FaintingFlag) // 気絶中は当たり判定なし
            {
                return rc;
            }
			else  // 気絶していない場合は通常の当たり判定を返す
            {
                rc.x = enemies2[index].x + enemies2[index].hx;
                rc.y = enemies2[index].y + enemies2[index].hy;
                rc.w = enemies2[index].w;
                rc.h = enemies2[index].h;
            }
    }
    return rc;
}


// キャラのモーションを変更
void Enemy2::Enemy2ChangeMotion(int index, int motion)
{
    if(enemies2[index].motId != motion)
    {
        enemies2[index].motId = motion;
        enemies2[index].motcnt = 0;
        enemies2[index].animcnt = 0;
    }
}


// 敵を追加する関数（タイプ、X座標、Y座標、向き）
int Enemy2::AddEnemy2(int type, int x, int y, int arrow)
{

    for(int i = 0; i < MAX_ENEMY2; i++)
    {
        if(!enemies2[i].isActive)
        {
            enemies2[i].x = x;           // 位置座標
            enemies2[i].y = y;
            enemies2[i].type = type;     // 敵のタイプ(CHARA_TYPE_xxxx_POINT)
            enemies2[i].arrow = arrow;   // 向き(-1:左, 1:右)
            enemies2[i].useGravity = 1;  // 重力処理を有効にする

            // タイプに応じたサイズ設定
            switch(enemies2[i].type)
            {
            case CHARA_TYPE_ENEMY2_POINT_1:
            {
                enemies2[i].w = 256;
                enemies2[i].h = 192;
                enemies2[i].gravity = 24;
                // 敵の向きに応じて歩行モーションを設定
                if(enemies2[i].arrow < 0)
                {
                    enemies2[i].motId = MOTION_ENEMY2_WALK_L;  // 左向き
                }
                else
                {
                    enemies2[i].motId = MOTION_ENEMY2_WALK;    // 右向き
                }
                break;
            }
            }
			enemies2[i].hp = 3000;                      // 体力
			enemies2[i].speed = 2;                      // 移動速度
			enemies2[i].isActive = true;                // 敵を有効にする
            enemies2[i].imageHandle = _cgEnemy2[type];  // タイプに応じた画像設定
			chargingTimer[i] = 60;                      // チャージタイマー初期化
            return i;  // 作成した敵のインデックスを返す
        }
    }
    return -1;  // 敵を作成できなかった場合
}

// 敵の着地判定
void Enemy2::Enemy2Stand()
{
    for(int i = 0; i < MAX_ENEMY2; i++)
    {
        if(enemies2[i].isActive && enemies2[i].useGravity != 0)
        {
            // 足元座標を計算
            int footX = enemies2[i].x + enemies2[i].w / 2;
            int footY = enemies2[i].y + enemies2[i].h;
            int tileSize = 64;
            int footChipX = footX / tileSize;
            int footChipY = footY / tileSize;
			bool onGround = false;// 地面にいるかどうかのフラグ

            if(gMapData != nullptr)
            {
                int footChipNo = gMapData->CheckHitMapChip(footChipX, footChipY);
                //空中,壁など、床判定
                if(footChipNo != 0)
                {
                    int collisionType = gMapData->GetCollisionType(footChipNo);
                    // コリジョンタイプ -1, 4 は無視
                    if(collisionType != -1 && collisionType != 4 && collisionType != 5)
                    {
                        onGround = true;
                    }
                }
            }

            if(onGround)
            {
                // 床に着地したらY座標を揃える
				enemies2[i].gravity = 0;                // 重力リセット
				enemies2[i].stand = 1;                  // 地上フラグ
				enemies2[i].y = footChipY * tileSize - enemies2[i].h;// Y座標を床の上端に合わせる
            }
            else
            {
                enemies2[i].gravity += 1;               // 重力加速度
                enemies2[i].y += enemies2[i].gravity;   // Y座標に加算
                enemies2[i].stand = 0;                  // 空中フラグ
            }
        }
    }
}


void Enemy2::Input()
{
    // 入力処理は特に必要ない
}

// キャラのモーション計算
void Enemy2::CheckEnemy2Motion()
{
    int i;
    for(i = 0; i < MAX_ENEMY2; i++)
    {
        if(enemies2[i].type != ENEMY2_TYPE_NONE)
        {
            int motChg = -1;// モーションを変更する場合、ここに指定する
            // モーションは変更されないか？
            if(motChg == -1 || motChg == enemies2[i].motId)
            {
                // モーション分移動
                // mx,myに移動値を得る
                int mx, my;
                mx = tblMotion[enemies2[i].motId].item[enemies2[i].motcnt].mx;
                my = tblMotion[enemies2[i].motId].item[enemies2[i].motcnt].my;

                // モーション移動前に衝突判定を行う
                if(mx != 0)
                {
                    int nextX = enemies2[i].x + mx;
                    int tileSize = 64;
                    bool canMove = true;

                    // 移動先の衝突判定
                    int checkStartX = (mx > 0) ? nextX + enemies2[i].w - 16 : nextX + 16;
                    int checkEndX = (mx > 0) ? nextX + enemies2[i].w : nextX;

                    for(int checkY = enemies2[i].y; checkY < enemies2[i].y + enemies2[i].h; checkY += 32)
                    {
                        for(int checkX = checkStartX; checkX != checkEndX; checkX += (mx > 0) ? 16 : -16)
                        {
                            int chipX = checkX / tileSize;
                            int chipY = checkY / tileSize;

                            if(gMapData != nullptr)
                            {
                                int chipNo = gMapData->CheckHitMapChip(chipX, chipY);
                                if(chipNo != 0)
                                {
                                    int collisionType = gMapData->GetCollisionType(chipNo);
                                    if(collisionType != -1 && collisionType != 4 && collisionType != 5)
                                    {
                                        canMove = false;
                                        break;
                                    }
                                }
                            }
                        }
                        if(!canMove) break;
                    }

                    // 衝突する場合は移動を無効化
                    if(!canMove)
                    {
                        mx = 0;
                    }
                }

                // 移動してみる
                enemies2[i].x += mx;
                enemies2[i].y += my;

                // 今のモーションのままなので、カウンタを進める
                enemies2[i].animcnt++;

                // モーションの今のフレームは終了したか？
                if(tblMotion[enemies2[i].motId].item[enemies2[i].motcnt].frameCnt <= enemies2[i].animcnt)
                {
                    // 次のフレームへ
                    enemies2[i].motcnt++;		// モーションの次のフレームへ進める
                    enemies2[i].animcnt = 0;	// アニメーションカウンタをリセット

                    // 次のフレームはコマンドか？
                    // コマンドが複数連続で処理できるように、ループをさせておく
                    int loop = 1;			// コマンドがある限りループする
                    while(loop == 1) 
                    {
                        // コマンド分岐
                        switch(tblMotion[enemies2[i].motId].item[enemies2[i].motcnt].frameId)
                        {
                        case CHARA_MOTION_CMD_LOOP:
                        {	// モーションをループする(frameCntにモーションindex指定)
                            int motionIndex = tblMotion[enemies2[i].motId].item[enemies2[i].motcnt].frameCnt;		// モーションの先頭に戻す
                            enemies2[i].motcnt = motionIndex;													// モーションの先頭に戻す
                            break;
                        }
                        case CHARA_MOTION_CMD_MOTION:
                        {	// 別のモーションへ(frameCntはモーションID)
                            int motionId = tblMotion[enemies2[i].motId].item[enemies2[i].motcnt].frameCnt;		// モーションID
                            Enemy2ChangeMotion(i, motionId);													// モーションを変更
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
            if(motChg != -1 && motChg != enemies2[i].motId)
            {
                // 今と別のモーションに変更
                Enemy2ChangeMotion(i, motChg);
            }
        }
    }
}


// 反射弾の発射
void Enemy2::FireReflectBullet(int enemyIndex, int targetX, int targetY, float degree)
{
    // 空きスロットを探す
    for(int b = 0; b < MAX_REFLECT_BULLETS; ++b) 
    {
        if(!reflectBullets[b].active) 
        {
			int sx = enemies2[enemyIndex].x + enemies2[enemyIndex].w / 2;   // 発射位置（敵の中心）
			int sy = enemies2[enemyIndex].y + enemies2[enemyIndex].h / 2;   // 発射位置（敵の中心）
			float dx = targetX - sx;                                        // 敵→プレイヤーのベクトル
			float dy = targetY - sy;                                        // 敵→プレイヤーのベクトル
			float len = std::sqrt(dx * dx + dy * dy);                       // ベクトルの長さ
			if(len == 0) len = 1.0f;                                        // 0除算防止
			float vx = dx / len;                                            // 正規化
			float vy = dy / len;                                            // 正規化
			float rad = degree * 3.14159265f / 180.0f;                      // 角度をラジアンに変換
			float rx = vx * std::cos(rad) - vy * std::sin(rad);             // 回転後の方向ベクトル
			float ry = vx * std::sin(rad) + vy * std::cos(rad);             // 回転後の方向ベクトル
			float speed = 28.0f;                                            // 速度
			reflectBullets[b].active = true;                                // 発射フラグ
			reflectBullets[b].pos = VGet(sx, sy, 0);                        // 発射位置
			//reflectBullets[b].vel = VNorm(VGet(dx, dy, 0));               // 基本方向
			reflectBullets[b].vel = VNorm(VGet(rx, ry, 0));                 // 回転後の方向
			reflectBullets[b].vel = VScale(reflectBullets[b].vel, speed);   // 速度を掛ける
			reflectBullets[b].reflectCount = 3;                             // 反射回数
            break;
        }
    }
}

// 反射弾の更新
void Enemy2::UpdateReflectBullets()
{
	int tileSize = gMapData->GetTileSize();// タイルサイズ
	int worldW = gMapData->GetWorldSizeW();// ワールドサイズ
	int worldH = gMapData->GetWorldSizeH();// ワールドサイズ

    for(int b = 0; b < MAX_REFLECT_BULLETS; ++b)
    {
        if(!reflectBullets[b].active) continue;

        // より細かいステップで移動（貫通防止）
        int steps = 8;
		gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_3, (int)reflectBullets[b].pos.x, (int)reflectBullets[b].pos.y);

        for(int s = 0; s < steps; ++s)
        {
			VECTOR prevPos = reflectBullets[b].pos;                     // 前の位置
			VECTOR step = VScale(reflectBullets[b].vel, 1.0f / steps);  // ステップごとの移動量
			VECTOR nextPos = VAdd(prevPos, step);                       // 次の位置
           
            // ワールド外判定（画面サイズではなくマップサイズで判定）
            const int outMargin = 64; // 少しの余白で見切れを許容
            if(nextPos.x < -outMargin || nextPos.x > worldW + outMargin ||
                nextPos.y < -outMargin || nextPos.y > worldH + outMargin)
            {
                reflectBullets[b].active = false;
                break;
            }

            // 衝突判定用の円
            float circleRadius = 32.0f;

            int leftTile = (int)((nextPos.x - circleRadius) / tileSize);
            int rightTile = (int)((nextPos.x + circleRadius) / tileSize);
            int topTile = (int)((nextPos.y - circleRadius) / tileSize);
            int bottomTile = (int)((nextPos.y + circleRadius) / tileSize);

            leftTile = max(0, leftTile);
            rightTile = min(rightTile, gMapData->GetWorldSizeW() / tileSize - 1);
            topTile = max(0, topTile);
            bottomTile = min(bottomTile, gMapData->GetWorldSizeH() / tileSize - 1);

            bool hit = false;
            VECTOR hitNormal = VGet(0, 0, 0);

            for(int ty = topTile; ty <= bottomTile; ++ty) 
            {
                for(int tx = leftTile; tx <= rightTile; ++tx)
                {
                    float tileX = tx * tileSize;
                    float tileY = ty * tileSize;
                    int chipType = gMapData->CheckHitMapChip(tx, ty);	// チップ番号を取得
                    if(chipType != 0)									// 空白でないチップを見つけた
                    {
                        // 円と矩形の当たり判定
                        if(IsHitRectCircle((int)nextPos.x, (int)nextPos.y, (int)circleRadius, tileX, tileY, tileSize, tileSize)) 
                        {
                            reflectBullets[b].hitChipType = chipType;
                            // 法線計算
                            float distLeft = nextPos.x - tileX;
                            float distRight = tileX + tileSize - nextPos.x;
                            float distTop = nextPos.y - tileY;
                            float distBottom = tileY + tileSize - nextPos.y;
                            float minDist = min(min(distLeft, distRight), min(distTop, distBottom));

                            if(minDist == distLeft && reflectBullets[b].vel.x > 0)
                                hitNormal = VGet(-1, 0, 0);
                            else if(minDist == distRight && reflectBullets[b].vel.x < 0)
                                hitNormal = VGet(1, 0, 0);
                            else if(minDist == distTop && reflectBullets[b].vel.y > 0)
                                hitNormal = VGet(0, -1, 0);
                            else if(minDist == distBottom && reflectBullets[b].vel.y < 0)
                                hitNormal = VGet(0, 1, 0);
                            else 
                            {
                                // 角の場合
								VECTOR dir = reflectBullets[b].vel;// 進行方向
								hitNormal = VNorm(VScale(dir, -1.0f));// 進行方向の逆ベクトルを法線とする（簡易的に処理
                            }
                            hit = true;
                            break;
                        }
                    }
                }
                if(hit) break;
            }

			// 衝突した場合の処理
            if(hit) 
            {
                // ここでcollisionTypeを取得
                int collisionType = gMapData->GetCollisionType(reflectBullets[b].hitChipType);

                // collisionTypeが4ならすり抜け（何もせず弾を進める）
                if(collisionType == 4)
                {
                    reflectBullets[b].pos = nextPos;
					continue; // 次のステップへ
                }
                else 
                {
					gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_3, (int)nextPos.x, (int)nextPos.y);// 衝突エフェクト
					gMusic->StopAllReflectSE();
					gMusic->PlaySE(SE_REFLECT);
                }
                if(reflectBullets[b].reflectCount > 0) 
                {
                    // 反射: 進行ベクトルを法線で反射
					VECTOR v = reflectBullets[b].vel;                   // 入射ベクトル
					VECTOR n = hitNormal;                               // 法線ベクトル
					float dot = VDot(v, n);                             // 内積
					VECTOR reflectV = VSub(v, VScale(n, 2.0f * dot));   // 反射ベクトル計算
					reflectBullets[b].vel = reflectV;                   // 反射ベクトルに更新
					reflectBullets[b].reflectCount--;                   // 反射回数を減らす
                }
                else 
                {
					reflectBullets[b].active = false;// 反射回数がなくなったら消滅
                }
                break; // 反射したらこのステップは終了
            }
            // 衝突しなければ位置を更新
            reflectBullets[b].pos = nextPos;
        }
    }
}

// 弾とEnemyの当たり判定（CheckCharaRefrect内などで使用）
void Enemy2::CheckBulletEnemy2Hit()
{
    for(int e = 0; e < MAX_ENEMY2; ++e)
    {
        if(!enemies2[e].isActive || enemies2[e].type == ENEMY2_TYPE_NONE)
            continue; // 死んでいる敵はスキップ

        for(int i = 0; i < CHARA_MAX; i++)
        {
            MYRECT enemyRect = GetEnemy2Rect(e);

			// プレイやーの弾がアクティブかチェック
            if(gSceneGameMain->_reflect.GetLineInfo()._isActive)
            {
				VECTOR bulletPos = gSceneGameMain->_reflect.GetLineInfo().startPos;// 弾の位置
				VECTOR enemyPos = VGet(enemyRect.x + enemyRect.w / 2, enemyRect.y + enemyRect.h / 2, 0);// Enemyの中心位置

                float dist = VSize(VSub(enemyPos, bulletPos));  // 弾とEnemyの距離
                float hitRadius = 100.0f;                       // 当たり判定の半径
                if(dist < hitRadius)
                {
                    // Enemyの向き
                    int enemyArrow = enemies2[e].arrow; // -1:左, 1:右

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
						gSceneGameMain->_reflect.GetLineInfo()._isActive = false; // 弾を無効化
						enemies2[e].hp -= 1;// ダメージを与える
						enemies2[e].Fainting = 600; // 気絶フレーム数設定
                        gMusic->StopAllVoiceSE();
						//gMusic->PlaySE(SE_ATTACK);
						gMusic->PlaySE(SE_BREAK_VOICE);
                        gSceneGameMain->_shakeFrame = 5;
                        gSceneGameMain->_shakePower = 18.0f;

                        switch(gSceneGameMain->_reflect.GetLineInfo()._refcount)
                        {
                        case 0:
                        {
                            enemies2[e].hp -= 1;// ダメージを与える
                            break;
                        }
                        case 1:
                        {
                            enemies2[e].hp -= 60;// ダメージを与える
                            break;
                        }
                        case 2:
                        {
                            enemies2[e].hp -= 300;// ダメージを与える
                            break;
                        }
                        }
                        if(enemies2[e].hp <= 0)
                        {
							DeleteEnemy2(e);// 敵を削除
							gSceneGameMain->_vigilanceCamera._globalVigilance = 0;// 警戒度リセット
						}
                    }
                    else
                    {
                        // 前側ヒットの効果
                        gSceneGameMain->_isPause = true;        // ポーズ状態にする
                        gSceneGameMain->_Pausecnt = 0;          // ポーズカウントをリセット
                        gSceneGameMain->_playerKill = true;
                    }

					gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, (int)bulletPos.x, (int)bulletPos.y);// ヒットエフェクト
					gSceneGameMain->_reflect.GetLineInfo()._isActive = false;// 弾を無効化
					gSceneGameMain->_reflect.GetLineInfo()._refcount = 3;    // 反射回数を３にセット
                    break;
                }
            }
        }
    }
}

// 敵の弾がプレイヤーに当たったかチェック
void Enemy2::CheckEnemy2BulletHit() 
{
    for(int i = 0; i < CHARA_MAX; i++)
    {
        MYRECT playerRect = gSceneGameMain->GetHitRectFromChara(i);
        for(int b = 0; b < MAX_REFLECT_BULLETS; ++b) 
        {
			if(!reflectBullets[b].active) continue;         // 無効な弾はスキップ
			VECTOR bulletPos = reflectBullets[b].pos;       // 弾の位置
			VECTOR playerPos = VGet(playerRect.x + playerRect.w / 2, playerRect.y + playerRect.h / 2, 0);// プレイヤーの中心位置
            float dist = VSize(VSub(playerPos, bulletPos)); // 弾とプレイヤーの距離
            float hitRadius = 48.0f;                        // 当たり判定の半径
            if(dist < hitRadius)
            {
                gMusic->StopAllVoiceSE();
				gMusic->PlaySE(SE_DAMAGE_DOWN_VOICE);
                gSceneGameMain->_isPause = true;        // ポーズ状態にする
                gSceneGameMain->_Pausecnt = 0;          // ポーズカウントをリセット
                reflectBullets[b].active = false;       // 弾を無効化
                break;
            }
		}
    }
}

// 敵の移動処理
void Enemy2::Enemy2Move(int type, int i)
{
    // 向いている方向に少しずつ進む
    int mx = 0;             // X移動量
    int normalSpeed = 2;    // 通常速度
    int fovAngle = 29;      // 視野角
    int fovLength = 520;    // 視野距離
    int centerX = enemies2[i].x + enemies2[i].w / 2;// 敵の中心座標
    int centerY = enemies2[i].y + enemies2[i].h / 2;// 敵の中心座標
    int playerX = gSceneGameMain->Chara[0].x;       // プレイヤー座標
    int playerY = gSceneGameMain->Chara[0].y;       // プレイヤー座標
    static int chargeEffect = -1;

    // 気絶中なら止める
    if(enemies2[i].Fainting > 0 && enemies2[i].hp > 0)
    {
        // 気絶エフェクトを一度だけ表示
        if(!faintingEffect[i])
        {
            gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_4, centerX, centerY);
            faintingEffect[i] = true; // フラグを立てる
        }

        // 気絶終了が近い場合は点滅開始
        if(enemies2[i].Fainting <= FAINTING_BLINK_THRESHOLD && !faintingBlink[i])
        {
            faintingBlink[i] = true;
            faintingBlinkTimer[i] = 0;
        }

        // 点滅タイマーの更新
        if(faintingBlink[i])
        {
            faintingBlinkTimer[i]++;
            if(faintingBlinkTimer[i] >= FAINTING_BLINK_CYCLE)
            {
                faintingBlinkTimer[i] = 0;
            }
        }

        enemies2[i].speed = 0;              // 気絶中は停止
        enemies2[i].Fainting--;             // 気絶フレームをカウントダウン
        enemies2[i].FaintingFlag = true;    // 気絶中フラグ
        int stunMotion = enemies2[i].motId = (enemies2[i].arrow < 0) ? MOTION_ENEMY2_STAN_L : MOTION_ENEMY2_STAN_R; // 気絶モーション
        Enemy2ChangeMotion(i, stunMotion);  // モーション変更
        return;
    }
    else
    {
        // 気絶から回復した瞬間のみ音を再生
        if(enemies2[i].FaintingFlag == true)
        {
            enemies2[i].FaintingFlag = false;                                               // 気絶終了時にフラグを下ろす
            faintingEffect[i] = false;
            faintingBlink[i] = false;      // 点滅フラグもリセット
            faintingBlinkTimer[i] = 0;     // 点滅タイマーもリセット
			gMusic->PlaySE(SE_FAINTING_CLEAR);
            // 気絶から回復時は索敵状態をリセット
            enemies2[i].playerFound = false;
        }
    }

    // FOV判定（プレイヤーを発見していない場合のみ実行）
    bool currentInFOV = false;
    if(!enemies2[i].playerFound&&!gSceneGameMain->_reflect.GetLineInfo()._isActive)
    {
        currentInFOV = gSceneGameMain->_vigilanceCamera.IsInEnemyFOV(centerX, centerY, enemies2[i].arrow, fovAngle, fovLength, playerX, playerY);
    }

    // 視野内、チャージ中、または攻撃中の場合の処理
    if((currentInFOV || isCharging[i] || isAttacking[i]))
    {
        // プレイヤーを発見した瞬間のみ音を再生（視野内の場合のみ）
        if(currentInFOV && !prevInFOV[i] && !gSceneGameMain->_reflect.GetLineInfo()._isActive)
        {
            enemies2[i].playerFound = true; // プレイヤー発見フラグを立てる
            gSceneGameMain->_vigilanceCamera._globalVigilance += 30; // 警戒度を上げる（1度だけ）
            gMusic->StopAllVoiceSE();
			gMusic->PlaySE(SE_PLAYER_FOUND);
            gMusic->PlaySE(SE_SENSOR_VOICE);
        }

        // チャージタイマーの減少（視野内または既にチャージ開始済みの場合）
        if(currentInFOV || isCharging[i])
        {
            chargingTimer[i]--;// チャージタイマーをカウント
        }

        if(chargingTimer[i] > 0)
        {
            enemies2[i].speed = 0;// チャージ中は停止
            // チャージ開始時に一度だけ音を再生
            if(!isCharging[i])
            {
                if(enemies2[i].arrow < 0)
                {
                    chargeEffect = gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_11, centerX, centerY);// チャージエフェクト
                }
                else 
                {
                    chargeEffect = gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_10, centerX, centerY);// チャージエフェクト
                }
                
                int chargeMotion = enemies2[i].motId = (enemies2[i].arrow < 0) ? MOTION_ENEMY2_ATTACK_CHARGE_L : MOTION_ENEMY2_ATTACK_CHARGE_R;// チャージモーション
                Enemy2ChangeMotion(i, chargeMotion);// チャージモーションに変更
                gMusic->PlaySE(SE_ENEMY2_CHARGE);
                isCharging[i] = true;               // チャージ開始フラグを立てる
            }
        }
        // チャージ完了後、攻撃アニメーション待機状態に移行
        else if(chargingTimer[i] <= 0 && !isAttacking[i])
        {
            enemies2[i].speed = 0;              // 攻撃準備中は停止
            attackTimer[i] = 150;               // 1秒（60フレーム）の攻撃アニメーション時間
            isAttacking[i] = true;              // 攻撃待機状態に入る
        }
        // 攻撃アニメーション実行中
        else if(isAttacking[i] && attackTimer[i] > 0)
        {
            enemies2[i].speed = 0;              // 攻撃中は停止
            attackTimer[i]--;                   // 攻撃タイマーを減らす
        }
        
        // 攻撃アニメーション完了後に弾発射
        else if(isAttacking[i] && attackTimer[i] <= 70)
        {
            if(bulletCooldown[i] <= 0)
            {
                // 攻撃モーションに変更
                int attackMotion = (enemies2[i].arrow < 0) ? MOTION_ENEMY2_ATTACK_L : MOTION_ENEMY2_ATTACK_R;
                Enemy2ChangeMotion(i, attackMotion);

                // 弾発射
                FireReflectBullet(i, playerX, playerY, 0.0f);
                FireReflectBullet(i, playerX, playerY, 45.0f);
                FireReflectBullet(i, playerX, playerY, -45.0f);

                bulletCooldown[i] = 125;         // 125フレームクールダウン
                chargingTimer[i] = 60;          // チャージタイマー上限
                enemies2[i].arrow *= -1;         // 発射後に向きを反転
                
				gMusic->PlaySE(SE_ENEMY2_ATTACK);
            }
        }
    }
    else // 視野外かつチャージ・攻撃中でない場合の処理
    {
        enemies2[i].speed = normalSpeed; // 視野外なら通常速度

        // 視野外では歩行モーションに戻す
        if(enemies2[i].motId == MOTION_ENEMY2_ATTACK_R || enemies2[i].motId == MOTION_ENEMY2_ATTACK_L || !enemies2[i].FaintingFlag)
        {
            int moveMotion = enemies2[i].motId = (enemies2[i].arrow < 0) ? MOTION_ENEMY2_WALK_L : MOTION_ENEMY2_WALK;
            Enemy2ChangeMotion(i, moveMotion);// 歩行モーションに変更
        }
    }

    prevInFOV[i] = currentInFOV;  // 現在の状態を次フレーム用に保存

    if(bulletCooldown[i] > 0) bulletCooldown[i]--;// クールダウン減少

    // 攻撃モーション終了後、歩行モーションに戻す（攻撃後30フレーム経過したら）
    if(bulletCooldown[i] > 0 && bulletCooldown[i] <= 95 &&
        (enemies2[i].motId == MOTION_ENEMY2_ATTACK_R || enemies2[i].motId == MOTION_ENEMY2_ATTACK_L))
    {
        enemies2[i].speed = normalSpeed; // 通常速度に戻す
        int walkMotion = (enemies2[i].arrow < 0) ? MOTION_ENEMY2_WALK_L : MOTION_ENEMY2_WALK;
        Enemy2ChangeMotion(i, walkMotion);
        isCharging[i] = false;           // チャージ状態をリセット
        isAttacking[i] = false;          // 攻撃状態をリセット
        enemies2[i].playerFound = false; // 攻撃完了後に索敵状態をリセット
    }

    mx = enemies2[i].arrow * enemies2[i].speed;// 移動量
    enemies2[i].x += mx;// 移動

    int nextX = enemies2[i].x + mx;
    int nextY = enemies2[i].y;
    int tileSize = 64;

    // 正面の高さ64*3（192ピクセル）をチェックするための修正
    int checkHeight = 64 * 3; // 192ピクセル
    bool frontBlocked = false;

    // 前方の壁チェック - 複数の高さでチェック
    int frontX = nextX + (mx > 0 ? enemies2[i].w : 0);
    for(int heightOffset = 0; heightOffset < checkHeight; heightOffset += 32) // 32ピクセル間隔でチェック
    {
        int frontY = nextY + heightOffset;
        int frontChipX = frontX / tileSize;
        int frontChipY = frontY / tileSize;

        if(gMapData != nullptr)
        {
            int frontChipNo = gMapData->CheckHitMapChip(frontChipX, frontChipY);
            if(frontChipNo != 0)
            {
                int collisionType = gMapData->GetCollisionType(frontChipNo);
                // コリジョンタイプ -1, 4 は無視（すり抜け可能）
                if(collisionType != -1 && collisionType != 4 && collisionType != 5)
                {
                    frontBlocked = true;
                    break;
                }
            }
        }
    }

    // 足元の座標（敵の中心の下）
    int footX = nextX + enemies2[i].w / 2;
    int footY = nextY + enemies2[i].h;
    int footChipX = footX / tileSize;
    int footChipY = footY / tileSize;

    if(gMapData != nullptr)
    {
        int footChipNo = gMapData->CheckHitMapChip(footChipX, footChipY);   // 足元のチップ番号

        // 前方に壁があるか、足元に地面がない場合は向きを反転
        if(frontBlocked || footChipNo == 0)
        {
            enemies2[i].arrow *= -1;// 向きを反転
            int walkMotion = (enemies2[i].arrow < 0) ? MOTION_ENEMY2_WALK_L : MOTION_ENEMY2_WALK;
            Enemy2ChangeMotion(i, walkMotion);// 歩行モーションに変更
        }
        else
        {
            enemies2[i].x = nextX;
        }
    }
}


void Enemy2::DeleteEnemy2(int index)
{
    if(index >= 0 && index < MAX_ENEMY2) 
    {
        enemies2[index].type = ENEMY2_TYPE_NONE;
        enemies2[index].isActive = false;   // 敵を無効化
        enemies2[index].hp = 0;             // HPもリセット
    }
}


void Enemy2::Process()
{
	CheckEnemy2Motion();// モーション処理
    Enemy2Stand();      // 重力処理

    for(int i = 0; i < MAX_ENEMY2; i++)
    {
        if(enemies2[i].isActive)
        {
			Enemy2Move(enemies2[i].type, i);// 敵の移動処理
        }
    }

	UpdateReflectBullets();// 反射弾更新

    if(!gSceneGameMain->_reflect.GetLineInfo()._isActive)
    {
        CheckEnemy2BulletHit();// 反射弾とプレイヤーの当たり判定
    }
}
	

void Enemy2::Draw(const MATRIX& mView)
{
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    int x = 0, y = 0;
    // 各敵の描画
    for(int i = 0; i < MAX_ENEMY2; i++)
    {
        // アイテムタイプに応じた画像を描画
        int imageIndex = 0; // デフォルトの画像インデックス

        if(enemies2[i].type != ENEMY2_TYPE_NONE)
        {
            int frameId = gSceneGameMain->SearchFrame(tblMotion[enemies2[i].motId].item[enemies2[i].motcnt].frameId);
            int cgId = tblFrame[frameId].cgId;

            // 気絶点滅の透明度計算
            int alphaValue = 255;
            if(faintingBlink[i])
            {
                float progress = (float)faintingBlinkTimer[i] / FAINTING_BLINK_CYCLE;
                float sinValue = sinf(progress * 2.0f * 3.14159265f);
                // 透明度を50%〜100%の間で変化させる
                float alpha = 0.5f + 0.5f * (sinValue * 0.5f + 0.5f);
                alphaValue = (int)(alpha * 255.0f);
            }
            // 点滅中の場合はアルファブレンドを使用
            if(faintingBlink[i])
            {
                SetDrawBlendMode(DX_BLENDMODE_ALPHA, alphaValue);
            }
            else
            {
                SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            }
            
            if(tblMotion[enemies2[i].motId].mirror_lr == 0)
            {
                // しない
                // 描画位置は、基点分ずらした場所
                x = enemies2[i].x - tblFrame[frameId].cx;
                y = enemies2[i].y - tblFrame[frameId].cy;

                // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

                VECTOR world = VGet(enemies2[i].x, enemies2[i].y, 0);
                // 画像の中心をworld座標とするので、サイズ/2だけずらす
                world.x += tblFrame[frameId].w / 2;
                world.y += tblFrame[frameId].h / 2;
                MyDrawModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEnemy2[cgId]);
            }
            else
            {
                // する
                // 描画位置は、左右反転してから基点分ずらした場所
                x = enemies2[i].x - (tblFrame[frameId].w - tblFrame[frameId].cx);
                y = enemies2[i].y - tblFrame[frameId].cy;

                // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

                VECTOR world = VGet(enemies2[i].x, enemies2[i].y, 0);
                // 画像の中心をworld座標とするので、サイズ/2だけずらす
                world.x += tblFrame[frameId].w / 2;
                world.y += tblFrame[frameId].h / 2;
                MyDrawTurnModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEnemy2[cgId]);
            }
        }

        if(enemies2[i].isActive)
        {
            // ワールド座標→画面座標に変換
            VECTOR screenPos = VTransform(VGet(enemies2[i].x, enemies2[i].y, 0), mView);

            // アイテムタイプに応じた画像を描画
            int imageIndex = 0;                     // デフォルトの画像インデックス
            int fovAngle = 29;                      // 視野角
            int fovLength = 448;                    // 視野距離
            int fovColor = GetColor(255, 255, 0);   // 視野色（黄色）

            switch(enemies2[i].type)
            {
            case CHARA_TYPE_ENEMY2_POINT_1:
                if(!enemies2[i].playerFound&&!enemies2[i].FaintingFlag)
                {
                    // DrawEnemy2FOV((int)screenPos.x + enemies2[i].w / 2, (int)screenPos.y + enemies2[i].h / 2, enemies2[i].arrow, fovAngle, fovLength, fovColor);
                    // 警戒度ゲージの表示位置を敵の前側に調整
                    int gaugeX, gaugeY;
                    gaugeY = (int)screenPos.y + enemies2[i].h / 8;  // Y座標は敵の下部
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
                  

                    if(enemies2[i].arrow < 0) // 右向きの場合
                    {
                        gaugeX = (int)screenPos.x - 448;  // 敵の左側（前方）、ゲージ幅448pxを考慮

                        DrawGraph(gaugeX, gaugeY, _cgVigilance2[0], TRUE);
                    }
                    else // 左向きの場合
                    {
                        gaugeX = (int)screenPos.x + enemies2[i].w;  // 敵の右側（前方）
                        DrawTurnGraph(gaugeX, gaugeY, _cgVigilance2[0], TRUE);
                    }
                    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
                }
                break;
            }

            ////デバッグ用
            //// 当たり判定（コリジョン）の可視化
            //// 半透明の赤い矩形で表示
            //SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);  // 半透明設定
            //DrawBox(
            //    (int)screenPos.x, (int)screenPos.y,
            //    (int)screenPos.x + enemies2[i].w, (int)screenPos.y + enemies2[i].h,
            //    GetColor(255, 0, 0), FALSE);            // 赤い枠線
            //SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);  // ブレンドモードをリセット
        }
    }
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
  //  for(int b = 0; b < MAX_REFLECT_BULLETS; ++b) 
  //  {
  //      if(!reflectBullets[b].active) continue;
		//DrawCircle((int)reflectBullets[b].pos.x, (int)reflectBullets[b].pos.y, 32, GetColor(0, 255, 255), TRUE);// シアンの円で描画
  //  }
}