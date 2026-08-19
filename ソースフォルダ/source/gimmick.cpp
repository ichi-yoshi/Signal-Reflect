#include "gimmick.h"
#include "motiondata.h"
#include "framedata.h"
#include "SceneGameMain.h"
#include "MapData.h"
#include "mydraw.h"
#include "music.h"

extern SceneGameMain* gSceneGameMain;
extern Music* gMusic;
extern Enemy2 gEnemy2;


gimmick::gimmick()
{
    for(int i = 0; i < MAX_GIMMICK; i++)
    {
		gimmickInfo[i].active = false;          // ギミックを無効にする
        gimmickInfo[i].isPaused = false;        // 停止状態フラグを初期化
        gimmickInfo[i].pauseTimer = 0;          // 停止時間カウンタを初期化
        gimmickInfo[i].pauseDuration = 180;     // 3秒間停止（60FPS × 3秒）
    }                     

    LoadDivGraph("res/gimmick/move_floor/gimick1.png", 1, 1, 1, 128, 64, &_cgGimmick[MOTION_GIMMICK1_MOVE]);
	LoadDivGraph("res/gimmick/move_floor/gimick2.png", 1, 1, 1, 256, 64, &_cgGimmick[MOTION_GIMMICK2_MOVE]);
}

gimmick::~gimmick()
{
    DeleteGimmick(gimmickInfo[0].imageHandle);
}

int gimmick::AddGimmick(int type, int x, int y,int arrow)
{
    for(int i = 0; i < MAX_GIMMICK; i++)
    {
        if(!gimmickInfo[i].active) // 空いているスロットを探す
        {
			gimmickInfo[i].type = type;             // ギミックタイプを設定
			gimmickInfo[i].x = x;                   // 配置座標Xを設定
			gimmickInfo[i].y = y;                   // 配置座標Yを設定
			gimmickInfo[i].active = true;           // ギミックを有効にする
            gimmickInfo[i].isPaused = false;        // 停止状態フラグを初期化
            gimmickInfo[i].pauseTimer = 0;          // 停止時間カウンタを初期化
            gimmickInfo[i].pauseDuration = 600;     // 3秒間停止（60FPS × 3秒）

            // 直接移動/実移動量 初期化
            gimmickInfo[i].moveMx = 0;
            gimmickInfo[i].moveMy = 0;
            gimmickInfo[i].useDirectMove = false;
            gimmickInfo[i].lastMoveX = 0;
            gimmickInfo[i].lastMoveY = 0;

            // 停止なし往復 初期化
            gimmickInfo[i].moveBaseMx = 0;
            gimmickInfo[i].moveBaseMy = 0;
            gimmickInfo[i].usePingPong = false;
            gimmickInfo[i].pingForwardFrames = 0;
            gimmickInfo[i].pingBackwardFrames = 0;
            gimmickInfo[i].pingTimer = 0;
            gimmickInfo[i].pingDir = 1;


            switch(type)
            {
			case GIMMICK_TYPE_POINT_1://動く床
            {
                gimmickInfo[i].w = 128;                         // 画像の幅
                gimmickInfo[i].h = 64;                          // 画像の高さ
                gimmickInfo[i].hx = 0;                          // 当たり判定のXオフセット
                gimmickInfo[i].hy = 0;                          // 当たり判定のYオフセット
				gimmickInfo[i].motId = MOTION_GIMMICK1_MOVE;     // モーションIDを設定
				gimmickInfo[i].arrow = arrow;                   // 向き(-1:左, 1:右)
                gimmickInfo[i].canReflect = true;               // 反射可能フラグを設定
               
                break;
            }
            case GIMMICK_TYPE_POINT_2:// 動く床（トリガー式）
            {
                gimmickInfo[i].w = 256;                         // 画像の幅
                gimmickInfo[i].h = 64;                          // 画像の高さ
                gimmickInfo[i].hx = 0;                          // 当たり判定のXオフセット
                gimmickInfo[i].hy = 0;                          // 当たり判定のYオフセット
                gimmickInfo[i].motId = MOTION_GIMMICK2_MOVE;     // モーションIDを設定
                gimmickInfo[i].arrow = arrow;                   // 向き(-1:左, 1:右)
                gimmickInfo[i].canReflect = true;               // 反射可能フラグを設定
                
                // トリガー式 初期化（初期位置保存）
                gimmickInfo[i].trigState = 0;
                gimmickInfo[i].trigMaxFrames = 0;
                gimmickInfo[i].trigCount = 0;
                gimmickInfo[i].trigMx = 0;
                gimmickInfo[i].trigMy = 0;
                gimmickInfo[i].startX = x;
                gimmickInfo[i].startY = y;
                gimmickInfo[i].useTrigger = false;
                gimmickInfo[i].landingRequest = false;

                // 再始動制御フラグ初期化
                gimmickInfo[i].prevOnTop = false;
                gimmickInfo[i].waitLeave = false;
                break;
            }
            case GIMMICK_TYPE_POINT_3:
            {
                gimmickInfo[i].w = 128;                         // 画像の幅
                gimmickInfo[i].h = 64;                          // 画像の高さ
                gimmickInfo[i].hx = 0;                          // 当たり判定のXオフセット
                gimmickInfo[i].hy = 0;                          // 当たり判定のYオフセット
                gimmickInfo[i].motId = MOTION_GIMMICK1_MOVE;     // モーションIDを設定
                gimmickInfo[i].arrow = arrow;                   // 向き(-1:左, 1:右)
                gimmickInfo[i].canReflect = true;               // 反射可能フラグを設定
                break;
            }
            }
			gimmickInfo[i].imageHandle = _cgGimmick[type];      // ギミック画像を設定
            return i;
        }
    }
    return -1; // 追加できなかった場合
}

// ギミック削除
void gimmick::DeleteGimmick(int index)
{
    if (index < 0 || index >= MAX_GIMMICK) return;

    gimmickInfo[index].active = false;
    gimmickInfo[index].type = GIMMICK_TYPE_NONE;
    gimmickInfo[index].lastMoveX = 0;       
    gimmickInfo[index].lastMoveY = 0;
    gimmickInfo[index].isPaused = false;
    gimmickInfo[index].pauseTimer = 0;
    gimmickInfo[index].prevOnTop = false;
    gimmickInfo[index].waitLeave = false;
}

//全ギミック無効化（ギミックが無いステージへ更新する際に使用）
void gimmick::ClearAllGimmicks()
{
    for (int i = 0; i < MAX_GIMMICK; ++i)
    {
		gimmickInfo[i].active = false;          // ギミックを無効にする
		gimmickInfo[i].type = GIMMICK_TYPE_NONE;// ギミックタイプを無しに設定
		gimmickInfo[i].lastMoveX = 0;           // 必要に応じて他フィールドも初期化
        gimmickInfo[i].lastMoveY = 0;           
		gimmickInfo[i].isPaused = false;        // 停止状態フラグを初期化
		gimmickInfo[i].pauseTimer = 0;          // 停止時間カウンタを初期化
		gimmickInfo[i].prevOnTop = false;       // 再始動制御フラグ初期化
		gimmickInfo[i].waitLeave = false;       // 再始動制御フラグ初期化
    }
}

// 指定インデックスの当たり判定矩形を返す
MYRECT gimmick::GetGimmickRect(int index) const
{
    MYRECT rc = { 0, 0, 0, 0 };
    if(index >= 0 && index < MAX_GIMMICK && gimmickInfo[index].type != GIMMICK_TYPE_NONE)
    {
        rc.x = gimmickInfo[index].x + gimmickInfo[index].hx;
        rc.y = gimmickInfo[index].y + gimmickInfo[index].hy;
        rc.w = gimmickInfo[index].w;
        rc.h = gimmickInfo[index].h;
    }
    return rc;
}

//直接移動の設定
void gimmick::SetDirectMove(int index, int mx, int my, bool enable)
{
    if (index < 0 || index >= MAX_GIMMICK) return;
	gimmickInfo[index].moveMx = mx;             // 直接移動量Xを設定
	gimmickInfo[index].moveMy = my;             // 直接移動量Yを設定
	gimmickInfo[index].useDirectMove = enable;  // 直接移動を有効化/無効化
}

//停止なし往復（Ping-Pong）の設定
void gimmick::SetPingPong(int index, int baseMx, int baseMy, int forwardFrames, int backwardFrames)
{
    if (index < 0 || index >= MAX_GIMMICK) return;
    auto& gi = gimmickInfo[index];
	gi.moveBaseMx = baseMx;    // 基準移動量Xを設定
	gi.moveBaseMy = baseMy;    // 基準移動量Yを設定
	gi.pingForwardFrames = (forwardFrames < 0) ? 0 : forwardFrames;     // フレーム数の下限チェック
	gi.pingBackwardFrames = (backwardFrames < 0) ? 0 : backwardFrames;  // フレーム数の下限チェック
    gi.useDirectMove = true;   // 直接移動を有効化
    gi.usePingPong = true;     // 往復を有効化
	gi.pingTimer = 0;          // タイマ初期化
    gi.pingDir = 1;            // 正方向から開始
}

//着地トリガー移動の設定（GIMMICK_TYPE_POINT_2用）
void gimmick::SetTriggerMove(int index, int mx, int my, int maxFrames)
{
    if (index < 0 || index >= MAX_GIMMICK) return;

	gimmickInfo[index].trigMx = mx; // 移動量Xを設定
	gimmickInfo[index].trigMy = my; // 移動量Yを設定

	// 最大フレーム数の下限チェック
    if (maxFrames < 0)
    {
        maxFrames = 0;
    }
    gimmickInfo[index].trigMaxFrames = maxFrames;

	gimmickInfo[index].trigState = 0;                   // 初期状態に設定
	gimmickInfo[index].trigCount = 0;                   // カウンタ初期化
	gimmickInfo[index].x = gimmickInfo[index].startX;   // 初期位置にリセット
	gimmickInfo[index].y = gimmickInfo[index].startY;   // 初期位置にリセット
	gimmickInfo[index].lastMoveX = 0;                   // 実移動量初期化
	gimmickInfo[index].lastMoveY = 0;                   // 実移動量初期化
	gimmickInfo[index].useTrigger = true;               // トリガー移動を有効化
	gimmickInfo[index].landingRequest = false;          // 着地要求フラグ初期化
}

// キャラのモーションを変更
void gimmick::GimmickChangeMotion(int index, int motion)
{
    if(gimmickInfo[index].motId != motion)
    {
        gimmickInfo[index].motId = motion;
        gimmickInfo[index].motcnt = 0;
        gimmickInfo[index].animcnt = 0;
    }
}

// 敵の数を返す
int gimmick::GetGimmickCount() const
{
    int count = 0;
    for(int i = 0; i < MAX_GIMMICK; ++i)
    {
        if(gimmickInfo[i].type != GIMMICK_TYPE_NONE)
        {
            ++count;
        }
    }
    return count;
}

// キャラとギミックの当たり判定チェック
int gimmick::CheckCharacterGimmickCollision(int charaIndex, int mx, int my)
{
    if (!gSceneGameMain) return 0;

    int hit = 0;

    // 自分がギミックと重なっているか？（重なっていたら押し出される）
    for (int gimmick = 0; gimmick < MAX_GIMMICK; gimmick++)
    {
        // ギミックがアクティブで、かつギミックタイプがある
        if (gimmickInfo[gimmick].active && gimmickInfo[gimmick].type != GIMMICK_TYPE_NONE)
        {
            // [charaIndex]と[gimmick]で当たり判定
            MYRECT rc_i = gSceneGameMain->GetHitRectFromChara(charaIndex);
            MYRECT rc_gimmick = GetGimmickRect(gimmick);

            // このフレームの床の実移動量を取得
            int gimmick_mx = 0;
            int gimmick_my = 0;

            // ギミックが停止中でなければ移動量を取得（実移動量 = このフレームに床が実際に動いた量）
            if (!gimmickInfo[gimmick].isPaused)
            {
                gimmick_mx = gimmickInfo[gimmick].lastMoveX;
                gimmick_my = gimmickInfo[gimmick].lastMoveY;
            }

            // ─────────────────────────────────────────────────────────────
            // 非接触でも「床上面のごく近傍」なら追従させる（降下フレームの取りこぼし対策）
            // ─────────────────────────────────────────────────────────────
            {
                // 水平重なり
                bool horizOverlap = !(rc_i.x + rc_i.w <= rc_gimmick.x || rc_gimmick.x + rc_gimmick.w <= rc_i.x);

                // プレイヤー足元と床上面の隙間（正: 床が下にあって離れている）
                int gap = rc_gimmick.y - (rc_i.y + rc_i.h);

                // 床降下量に応じて許容を拡張（速い降下ほど広げる）
                int stickRange = max(40, abs(gimmick_my) + 8);

                if (horizOverlap && gap >= 0 && gap <= stickRange && (gSceneGameMain->Chara[charaIndex].stand == 1 || my >= 0))
                {
                    // 壁衝突チェック（床移動分を仮適用）
                    bool canMoveWithGimmick = true;
                    if (gimmick_mx != 0 || gimmick_my != 0)
                    {
                        MYRECT testRect = rc_i;
                        testRect.x += gimmick_mx;
                        testRect.y += gimmick_my;

                        MapData::HITSLIDE hs = gSceneGameMain->_mapData->IsHitBox(testRect.x, testRect.y, testRect.w, testRect.h, 0, 0);
                        if (hs.hit != 0) canMoveWithGimmick = false;
                    }

                    if (canMoveWithGimmick)
                    {
                        // 横追従は「重力解決中のみ」(my != 0) に限定
                        if (my != 0 && gimmick_mx != 0)
                        {
                            gSceneGameMain->Chara[charaIndex].x += gimmick_mx;
                        }
                        // 縦方向は常に追従
                        if (gimmick_my != 0)
                        {
                            gSceneGameMain->Chara[charaIndex].y += gimmick_my;
                        }
                    }

                    // 最終位置を床の上面にスナップ（視覚/論理のブレ防止）
                    gSceneGameMain->Chara[charaIndex].y = rc_gimmick.y - (gSceneGameMain->Chara[charaIndex].hh + gSceneGameMain->Chara[charaIndex].hy);
                    gSceneGameMain->Chara[charaIndex].stand = 1;   // 地上フラグ
                    gSceneGameMain->Chara[charaIndex].gravity = 0; // 床上では重力を毎フレームキャンセル

                    // 落下モーション中なら即座に立ちモーションへ戻す
                    if (gSceneGameMain->Chara[charaIndex].motId == MOTION_L_JUMP_DOWN ||
                        gSceneGameMain->Chara[charaIndex].motId == MOTION_R_JUMP_DOWN)
                    {
                        if (gSceneGameMain->Chara[charaIndex].arrow < 0)
                        {
                            gSceneGameMain->Chara[charaIndex].motId = MOTION_L_STAND;  // 左向き
                        }
                        else
                        {
                            gSceneGameMain->Chara[charaIndex].motId = MOTION_R_STAND;  // 右向き
                        }
                        gSceneGameMain->Chara[charaIndex].motcnt = 0;
                        gSceneGameMain->Chara[charaIndex].animcnt = 0;
                    }

                    hit = 1;
                    continue; // このギミックは処理完了（通常の矩形交差チェックは不要）
                }
            }

            // RECTの当たり判定
            if (IsHitBox(rc_i.x, rc_i.y, rc_i.w, rc_i.h,
                rc_gimmick.x, rc_gimmick.y, rc_gimmick.w, rc_gimmick.h) == 1)
            {
                // プレイヤーがギミックの「上」にいるかどうか
                int playerBottom = rc_i.y + rc_i.h;
                int gimmickTop = rc_gimmick.y;

                int toleranceBase = 40;
                int tolerance = toleranceBase + abs(gimmick_my);

                bool isOnTop = false;

				// プレイヤーの移動方向に応じて許容範囲を調整
                if (my > 0)
                {
                    isOnTop = (playerBottom >= gimmickTop - tolerance / 2 &&
                        playerBottom <= gimmickTop + tolerance);
                }
                else
                {
                    isOnTop = (playerBottom >= gimmickTop - tolerance &&
                        playerBottom <= gimmickTop + tolerance / 2);
                }

				// 高速落下時の特別対応
                bool isHighSpeedFalling = (my > 15);
                if (isHighSpeedFalling && playerBottom >= gimmickTop - 10 && playerBottom <= gimmickTop + 30)
                {
                    isOnTop = true;
                }

				// 新規着地
                if (isOnTop && my > 0)
                {
                    // 着地フラグ
                    bool canMoveWithGimmick = true;

                    if (gimmick_mx != 0 || gimmick_my != 0)
                    {
                        MYRECT testRect = rc_i;
                        testRect.x += gimmick_mx;
                        testRect.y += gimmick_my;

                        MapData::HITSLIDE gimmickHitSlide = gSceneGameMain->_mapData->IsHitBox(
                            testRect.x, testRect.y, testRect.w, testRect.h, 0, 0);

						// 壁衝突がある場合は追従しない
                        if (gimmickHitSlide.hit != 0)
                        {
                            canMoveWithGimmick = false;
                        }
                    }

					// ギミック移動分を追従
                    if (canMoveWithGimmick)
                    {
                        // ここは必ず my > 0 なので my != 0 で横追従（重複適用防止）
                        if (my != 0 && gimmick_mx != 0)
                        {
                            gSceneGameMain->Chara[charaIndex].x += gimmick_mx;
                        }
                        // 縦方向は常に追従
                        if (gimmick_my != 0)
                        {
                            gSceneGameMain->Chara[charaIndex].y += gimmick_my;
                        }
                    }

                    // スナップと状態
                    gSceneGameMain->Chara[charaIndex].y = rc_gimmick.y - (gSceneGameMain->Chara[charaIndex].hh + gSceneGameMain->Chara[charaIndex].hy);
                    gSceneGameMain->Chara[charaIndex].stand = 1;
                    gSceneGameMain->Chara[charaIndex].gravity = 0;

					// 着地
                    if (gSceneGameMain->Chara[charaIndex].motId == MOTION_L_JUMP_DOWN ||
                        gSceneGameMain->Chara[charaIndex].motId == MOTION_R_JUMP_DOWN)
                    {
                        if (gSceneGameMain->Chara[charaIndex].arrow < 0)
                        {
                            gSceneGameMain->Chara[charaIndex].motId = MOTION_L_STAND;  // 左向き
                        }
                        else
                        {
                            gSceneGameMain->Chara[charaIndex].motId = MOTION_R_STAND;  // 右向き
                        }
                        gSceneGameMain->Chara[charaIndex].motcnt = 0;
                        gSceneGameMain->Chara[charaIndex].animcnt = 0;
                    }

                    hit = 1;
                }
                // 既に床上（水平移動中も含む）
                else if (isOnTop && gSceneGameMain->Chara[charaIndex].stand == 1)
                {
                    if (gimmick_mx != 0 || gimmick_my != 0)
                    {
                        MYRECT testRect = rc_i;
                        testRect.x += gimmick_mx;
                        testRect.y += gimmick_my;

                        MapData::HITSLIDE gimmickHitSlide = gSceneGameMain->_mapData->IsHitBox(
                            testRect.x, testRect.y, testRect.w, testRect.h, 0, 0);

                        if (gimmickHitSlide.hit == 0)
                        {
                            // 横追従は重力解決中のみ（my != 0）。入力処理側(my == 0)では適用しない
                            if (my != 0 && gimmick_mx != 0)
                            {
                                gSceneGameMain->Chara[charaIndex].x += gimmick_mx;
                            }
                            // 縦方向は常に追従
                            if (gimmick_my != 0)
                            {
                                gSceneGameMain->Chara[charaIndex].y += gimmick_my;
                            }
                        }
                    }

                    // 床上に維持
                    gSceneGameMain->Chara[charaIndex].y = rc_gimmick.y - (gSceneGameMain->Chara[charaIndex].hh + gSceneGameMain->Chara[charaIndex].hy);
                    gSceneGameMain->Chara[charaIndex].stand = 1;
                    gSceneGameMain->Chara[charaIndex].gravity = 0;

					// 落下モーション中なら立ちモーションへ戻す
                    if (gSceneGameMain->Chara[charaIndex].motId == MOTION_L_JUMP_DOWN ||
                        gSceneGameMain->Chara[charaIndex].motId == MOTION_R_JUMP_DOWN)
                    {
                        gSceneGameMain->Chara[charaIndex].motId = (gSceneGameMain->Chara[charaIndex].arrow < 0) ? MOTION_L_STAND : MOTION_R_STAND;
                        gSceneGameMain->Chara[charaIndex].motcnt = 0;
                        gSceneGameMain->Chara[charaIndex].animcnt = 0;
                    }

                    hit = 1;
                }
                else
                {
                    // 床の「上」以外の衝突（側面/下面など）
                    if (mx == 0 && my == 0 && (gimmick_mx != 0 || gimmick_my != 0))
                    {
                        // ギミックの移動方向に基づいて押し出し方向を決定
                        if (abs(gimmick_mx) > abs(gimmick_my))
                        {
                            // ギミックが主に横方向に移動している場合
                            if (gimmick_mx > 0)
                            {
                                // ギミックが右に移動している場合、プレイヤーを右に押し出す
                                gSceneGameMain->Chara[charaIndex].x = rc_gimmick.x + rc_gimmick.w - gSceneGameMain->Chara[charaIndex].hx;
                            }
                            else
                            {
                                // ギミックが左に移動している場合、プレイヤーを左に押し出す
                                gSceneGameMain->Chara[charaIndex].x = rc_gimmick.x - (gSceneGameMain->Chara[charaIndex].hw + gSceneGameMain->Chara[charaIndex].hx);
                            }
                        }
                        else
                        {
                            // ギミックが主に縦方向に移動している場合
                            if (gimmick_my > 0)
                            {
                                // ギミックが下に移動している場合、プレイヤーを下に押し出す
                                gSceneGameMain->Chara[charaIndex].y = rc_gimmick.y + rc_gimmick.h - gSceneGameMain->Chara[charaIndex].hy;
                            }
                            else
                            {
                                // ギミックが上に移動している場合、プレイヤーを上に押し出す
                                gSceneGameMain->Chara[charaIndex].y = rc_gimmick.y - (gSceneGameMain->Chara[charaIndex].hh + gSceneGameMain->Chara[charaIndex].hy);
                            }
                        }
                    }
                    else
                    {
                        // 横から/下からの重なりに対する一般的な押し出し処理
                        int overlapLeft = (rc_i.x + rc_i.w) - rc_gimmick.x;
                        int overlapRight = (rc_gimmick.x + rc_gimmick.w) - rc_i.x;
                        int overlapTop = (rc_i.y + rc_i.h) - rc_gimmick.y;
                        int overlapBottom = (rc_gimmick.y + rc_gimmick.h) - rc_i.y;

						int minOverlap = min(min(overlapLeft, overlapRight), min(overlapTop, overlapBottom));// 最小の重なり量を見つける

                        if (minOverlap == overlapLeft && mx <= 0)
                        {
                            gSceneGameMain->Chara[charaIndex].x = rc_gimmick.x - (gSceneGameMain->Chara[charaIndex].hw + gSceneGameMain->Chara[charaIndex].hx);
                        }
                        else if (minOverlap == overlapRight && mx >= 0)
                        {
                            gSceneGameMain->Chara[charaIndex].x = rc_gimmick.x + rc_gimmick.w - gSceneGameMain->Chara[charaIndex].hx;
                        }
                        else if (minOverlap == overlapTop && my <= 0)
                        {
                            gSceneGameMain->Chara[charaIndex].y = rc_gimmick.y - (gSceneGameMain->Chara[charaIndex].hh + gSceneGameMain->Chara[charaIndex].hy);
                        }
                        else if (minOverlap == overlapBottom && my >= 0)
                        {
                            gSceneGameMain->Chara[charaIndex].y = rc_gimmick.y + rc_gimmick.h - gSceneGameMain->Chara[charaIndex].hy;
                        }
                    }

                    // 横からの衝突や単純な押し出しの場合はhitを返さない
                    if (!(isOnTop && my > 0))
                    {
                        continue; // hitフラグを設定せずに次のギミックへ
                    }
                }
                // ここに来るのは、床上にいる/着地したケース
                hit = 1;
            }
        }
    }
    return hit;
}

// 弾とギミックの当たり判定
void gimmick::CheckBulletGimmickHit()
{
    // gSceneGameMain が有効でない場合は何もしない
    if(!gSceneGameMain) return;

    // プレイヤーの弾（lineInfo）とギミックの当たり判定
    if(gSceneGameMain->_reflect.GetLineInfo()._isActive)
    {
        for(int i = 0; i < MAX_GIMMICK; i++)
        {
            if(!gimmickInfo[i].active || gimmickInfo[i].type == GIMMICK_TYPE_NONE) continue;

            // ギミックの当たり判定矩形を取得
            MYRECT gimmickRect = GetGimmickRect(i);

            // 弾の位置
            VECTOR bulletPos = gSceneGameMain->_reflect.GetLineInfo().startPos;
            float bulletRadius = 10.0f; // 弾の当たり判定半径

            // 円と矩形の当たり判定
            if(IsHitRectCircle((int)bulletPos.x, (int)bulletPos.y, (int)bulletRadius,
                gimmickRect.x, gimmickRect.y, gimmickRect.w, gimmickRect.h))
            {
                if(gimmickInfo[i].canReflect)
                {
                    switch(gimmickInfo[i].type)
                    {
                    case GIMMICK_TYPE_POINT_1://動く床
                    {
                        // ギミックを停止状態にする
                        gimmickInfo[i].isPaused = true;                           // 停止状態フラグをセット
                        gimmickInfo[i].pauseTimer = gimmickInfo[i].pauseDuration; // 停止時間をセット
						gMusic->PlaySE(SE_REFLECT);
                        break;
                    }
                    case GIMMICK_TYPE_POINT_2://動く床
                    {
						gMusic->PlaySE(SE_REFLECT);
                        break;
                    }
                    }
                }
                // 反射処理をギミッククラス内で実行
                ProcessReflection(i, bulletPos);
            }
        }
    }

    // 敵の弾（reflectBullets）とギミックの当たり判定
    for(int b = 0; b < gEnemy2.MAX_REFLECT_BULLETS; ++b)
    {
        if(!gEnemy2.reflectBullets[b].active) continue;

        for(int i = 0; i < MAX_GIMMICK; i++)
        {
			// ギミックがアクティブで、かつギミックタイプがある
            if(!gimmickInfo[i].active || gimmickInfo[i].type == GIMMICK_TYPE_NONE) continue;

            // ギミックの当たり判定矩形を取得
            MYRECT gimmickRect = GetGimmickRect(i);

            // 敵の弾の位置
            VECTOR enemyBulletPos = gEnemy2.reflectBullets[b].pos;
            float enemyBulletRadius = 32.0f; // 敵の弾の当たり判定半径

            // 円と矩形の当たり判定
            if(IsHitRectCircle((int)enemyBulletPos.x, (int)enemyBulletPos.y, (int)enemyBulletRadius,
                gimmickRect.x, gimmickRect.y, gimmickRect.w, gimmickRect.h))
            {
                if(gimmickInfo[i].canReflect)
                {
                    switch(gimmickInfo[i].type)
                    {
                    case GIMMICK_TYPE_POINT_1://動く床
                    {
                        // ギミックを停止状態にする
                        gimmickInfo[i].isPaused = true;                           // 停止状態フラグをセット
                        gimmickInfo[i].pauseTimer = gimmickInfo[i].pauseDuration; // 停止時間をセット
						gMusic->PlaySE(SE_REFLECT);
                        break;
                    }
                    case GIMMICK_TYPE_POINT_2://動く床
                    {
						gMusic->PlaySE(SE_REFLECT);
                        break;
                    }
                    }
                }

                // 敵の弾の反射処理
                ProcessEnemyBulletReflection(i, b, enemyBulletPos);
            }
        }
    }
}

// ギミックでの反射処理
void gimmick::ProcessReflection(int gimmickIndex, VECTOR bulletPos)
{
    if(!gSceneGameMain) return;

    // ギミックの当たり判定矩形を取得
    MYRECT gimmickRect = GetGimmickRect(gimmickIndex);

    // 反射描画用の設定
	gSceneGameMain->_reflect.GetLineInfo().reflectDrawPos = bulletPos;// 反射開始位置
	gSceneGameMain->_reflect.GetLineInfo().reflectDrawFrame = 8;      // 反射エフェクトの表示フレーム数

    // ギミックとの衝突位置から法線を計算
    VECTOR hitNormal = CalculateReflectionNormal(gimmickIndex, bulletPos);

    // 反射ベクトルの計算: R = I - 2(N・I)N
	VECTOR dirVec = gSceneGameMain->_reflect.GetLineInfo().dirVec;  // 入射ベクトル
	float dot = VDot(dirVec, hitNormal);                            // 入射ベクトルと法線の内積
	VECTOR reflect = VSub(dirVec, VScale(hitNormal, 2.0f * dot));   // 反射ベクトルの計算

	gSceneGameMain->_reflect.GetLineInfo().dirVec = VNorm(reflect); // 反射ベクトルを正規化
	gSceneGameMain->_reflect.GetLineInfo().reflectDrawDir = gSceneGameMain->_reflect.GetLineInfo().dirVec;  // 反射方向を保存

    gSceneGameMain->_reflect.GetLineInfo()._refcount++;  // 反射回数をカウント

    // 多段ヒット防止
	gSceneGameMain->_reflect.GetLineInfo()._noHitFrame = 5;    // 次の5フレームは無敵
    gSceneGameMain->_reflect.GetLineInfo()._lastHitChipX = -1; // ギミック用に-1で初期化
	gSceneGameMain->_reflect.GetLineInfo()._lastHitChipY = -1; // ギミック用に-1で初期化

    // エフェクトを追加（反射エフェクト）
    gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, (int)bulletPos.x, (int)bulletPos.y);
}

// 敵の弾の反射処理
void gimmick::ProcessEnemyBulletReflection(int gimmickIndex, int bulletIndex, VECTOR bulletPos)
{
    if(!gSceneGameMain) return;

    // ギミックとの衝突位置から法線を計算
    VECTOR hitNormal = CalculateReflectionNormal(gimmickIndex, bulletPos);

    // 敵の弾の反射ベクトルの計算: R = I - 2(N・I)N
    VECTOR dirVec = gEnemy2.reflectBullets[bulletIndex].vel;        // 入射ベクトル
    VECTOR normalizedDir = VNorm(dirVec);                                           // 正規化された方向ベクトル
    float speed = VSize(dirVec);                                                   // 元の速度を保存

    float dot = VDot(normalizedDir, hitNormal);                                    // 入射ベクトルと法線の内積
    VECTOR reflect = VSub(normalizedDir, VScale(hitNormal, 2.0f * dot));           // 反射ベクトルの計算

    // 反射後の速度ベクトルを設定（元の速度を維持）
    gEnemy2.reflectBullets[bulletIndex].vel = VScale(VNorm(reflect), speed);

    // 反射回数を減らす
    gEnemy2.reflectBullets[bulletIndex].reflectCount--;

    // 反射回数が0以下になったら弾を無効化
    if(gEnemy2.reflectBullets[bulletIndex].reflectCount <= 0)
    {
        gEnemy2.reflectBullets[bulletIndex].active = false;
    }

    // エフェクトを追加（反射エフェクト）
    gSceneGameMain->_effect.AddEffect(EFFECT_TYPE_POINT_1, (int)bulletPos.x, (int)bulletPos.y);
}

// ギミックとの衝突時の法線ベクトルを計算
VECTOR gimmick::CalculateReflectionNormal(int gimmickIndex, VECTOR bulletPos)
{
	MYRECT gimmickRect = GetGimmickRect(gimmickIndex);// ギミックの当たり判定矩形を取得
	VECTOR hitNormal = VGet(0, 0, 0);                 // 法線ベクトル初期化

    // ギミックの各辺からの距離を計算
    float distLeft = bulletPos.x - gimmickRect.x;
    float distRight = (gimmickRect.x + gimmickRect.w) - bulletPos.x;
    float distTop = bulletPos.y - gimmickRect.y;
    float distBottom = (gimmickRect.y + gimmickRect.h) - bulletPos.y;

    // 最も近い辺を特定
    float minDist = min(min(distLeft, distRight), min(distTop, distBottom));

    // 弾の進行方向も考慮して法線を決定
    VECTOR dirVec = gSceneGameMain->_reflect.GetLineInfo().dirVec;

    if(minDist == distLeft && dirVec.x > 0)
        hitNormal = VGet(-1, 0, 0);  // 左側からの衝突
    else if(minDist == distRight && dirVec.x < 0)
        hitNormal = VGet(1, 0, 0);   // 右側からの衝突
    else if(minDist == distTop && dirVec.y > 0)
        hitNormal = VGet(0, -1, 0);  // 上側からの衝突
    else if(minDist == distBottom && dirVec.y < 0)
        hitNormal = VGet(0, 1, 0);   // 下側からの衝突
    else
    {
        // 角からの衝突の場合、進行方向の反対向きを法線とする
        hitNormal = VScale(dirVec, -1.0f);
        hitNormal = VNorm(hitNormal);
    }

    return hitNormal;
}

void gimmick::Input()
{
    // 何もしない
}

// キャラのモーション計算
void gimmick::CheckGimmickMotion()
{
    // プレイヤー矩形を先に1回だけ取得
    MYRECT playerRc = { 0, 0, 0, 0 };
    bool playerFound = false;
    if (gSceneGameMain)
    {
        for (int c = 0; c < CHARA_MAX; ++c)
        {
            if (gSceneGameMain->Chara[c].type == CHARA_TYPE_PLAYER1)
            {
                playerRc = gSceneGameMain->GetHitRectFromChara(c);
                playerFound = true;
                break;
            }
        }
    }

    int i;
    for(i = 0; i < MAX_GIMMICK; i++)
    {

        if(gimmickInfo[i].type != GIMMICK_TYPE_NONE)
        {
            // 停止状態の処理
            if(gimmickInfo[i].isPaused)
            {
				gimmickInfo[i].pauseTimer--;            // 停止時間をカウントダウン
                if(gimmickInfo[i].pauseTimer <= 0)
                {
                    gimmickInfo[i].isPaused = false;    // 停止状態を解除
                }

                // 停止中はモーション処理をスキップ
                gimmickInfo[i].lastMoveX = 0;
                gimmickInfo[i].lastMoveY = 0;
                continue;
            }

            // gimmick2 の着地トリガー移動（専用処理）
            if (gimmickInfo[i].type == GIMMICK_TYPE_POINT_2 && gimmickInfo[i].useTrigger)
            {
                auto& gi = gimmickInfo[i];

                // プレイヤーが床の「上」にいるか判定
                bool onTopNow = false;
                if (playerFound)
                {
                    MYRECT rc_g = GetGimmickRect(i);
                    int playerBottom = playerRc.y + playerRc.h;
                    int gimmickTop = rc_g.y;

                    // 水平重なり
                    bool horizOverlap = !(playerRc.x + playerRc.w <= rc_g.x || rc_g.x + rc_g.w <= playerRc.x);
                    // 上面付近の許容（食い込み/浮きへの許容）
                    const int tolTopMin = -8;
                    const int tolTopMax = 20;
                    bool nearTop = (playerBottom >= gimmickTop + tolTopMin && playerBottom <= gimmickTop + tolTopMax);

                    onTopNow = horizOverlap && nearTop;
                }

                bool landing = (onTopNow && !gi.prevOnTop); // 新規着地

                // 離れたらロック解除（再始動できるように）
                if (!onTopNow)
                {
                    gi.waitLeave = false;
                }

                int mx = 0, my = 0;

                // ステート: 0=前進待ち / 1=前進中 / 2=停止(逆走待ち) / 3=逆走中
                switch (gi.trigState)
                {
                case 0: // 前進待ち
                    if (landing && !gi.waitLeave)
                    {
                        gi.trigState = 1;
                        gi.trigCount = 0;
                    }
                    break;
                case 1: // 前進中（離れても規定フレームまで動き続ける）
                    mx = gi.trigMx;
                    my = gi.trigMy;
                    gi.trigCount++;
                    if (gi.trigCount >= gi.trigMaxFrames)
                    {
                        // 規定フレーム到達で必ず停止（直前で着地していても止める）
                        gi.trigState = 2;
                        gi.trigCount = 0;
                        gi.waitLeave = true; // 一度離脱するまで再始動禁止
                        mx = 0; my = 0;
                    }
                    break;
                case 2: // 停止中（逆走待ち）
                    if (landing && !gi.waitLeave)
                    {
                        gi.trigState = 3; // 逆走開始
                        gi.trigCount = 0;
                    }
                    break;
                case 3: // 逆走中（初期位置に戻る）
                    mx = -gi.trigMx;
                    my = -gi.trigMy;
                    gi.trigCount++;
                    if (gi.trigCount >= gi.trigMaxFrames)
                    {
                        // 初期位置にスナップして停止→前進待ちへ
                        gi.x = gi.startX;
                        gi.y = gi.startY;
                        gi.trigState = 0;
                        gi.trigCount = 0;
                        gi.waitLeave = true; // 一度離脱するまで再始動禁止
                        mx = 0; my = 0;
                    }
                    break;
                }

                // 位置更新（移動床としてプレイヤーを運ぶため lastMove を必ず更新）
                gi.x += mx;
                gi.y += my;
                gi.lastMoveX = mx;
                gi.lastMoveY = my;

                // 次フレーム用に着地状態を保存
                gi.prevOnTop = onTopNow;

                // モーション更新（従来と同じ）
                gi.animcnt++;
                if (tblMotion[gi.motId].item[gi.motcnt].frameCnt <= gi.animcnt)
                {
                    gi.motcnt++;
                    gi.animcnt = 0;

                    int loop = 1;
                    while (loop == 1)
                    {
                        switch (tblMotion[gi.motId].item[gi.motcnt].frameId)
                        {
                        case CHARA_MOTION_CMD_LOOP:
                        {
                            int motionIndex = tblMotion[gi.motId].item[gi.motcnt].frameCnt;
                            gi.motcnt = motionIndex;
                            break;
                        }
                        case CHARA_MOTION_CMD_MOTION:
                        {
                            int motionId = tblMotion[gi.motId].item[gi.motcnt].frameCnt;
                            GimmickChangeMotion(i, motionId);
                            loop = 0;
                            break;
                        }
                        default:
                            loop = 0;
                        }
                    }
                }
                continue; // gimmick2 はここで完了。通常処理へは行かない
            }

            int motChg = -1;// モーションを変更する場合、ここに指定する
            // モーションは変更されないか？
            if(motChg == -1 || motChg == gimmickInfo[i].motId)
            {
                // モーション分移動
                int mx_tbl = tblMotion[gimmickInfo[i].motId].item[gimmickInfo[i].motcnt].mx;
                int my_tbl = tblMotion[gimmickInfo[i].motId].item[gimmickInfo[i].motcnt].my;

                // mx,myに移動値を得る
                // 実際に適用する移動量
                int mx = mx_tbl;
                int my = my_tbl;

                // 直接移動を優先（往復指定時は状態機械で上書き）
                if (gimmickInfo[i].useDirectMove)
                {
                    int curMx = gimmickInfo[i].moveMx;
                    int curMy = gimmickInfo[i].moveMy;

                    if (gimmickInfo[i].usePingPong)
                    {
                        auto& gi = gimmickInfo[i];

                        // 現在方向の速度
                        curMx = gi.moveBaseMx * gi.pingDir;
                        curMy = gi.moveBaseMy * gi.pingDir;

                        // 経過フレームを進め、規定フレームに達したら反転
                        gi.pingTimer++;
                        const int limit = (gi.pingDir > 0) ? gi.pingForwardFrames : gi.pingBackwardFrames;
                        if (limit > 0 && gi.pingTimer >= limit)
                        {
                            gi.pingTimer = 0;
                            gi.pingDir = -gi.pingDir;
                        }
                    }

                    mx = curMx;
                    my = curMy;
                }

                // 移動してみる
                gimmickInfo[i].x += mx;
                gimmickInfo[i].y += my;

                // 移動可能か？当たり判定。移動不可なら中で位置調整
                gimmickInfo[i].lastMoveX = mx;
                gimmickInfo[i].lastMoveY = my;

                // 今のモーションのままなので、カウンタを進める
               gimmickInfo[i].animcnt++;

                // モーションの今のフレームは終了したか？
                if(tblMotion[gimmickInfo[i].motId].item[gimmickInfo[i].motcnt].frameCnt <= gimmickInfo[i].animcnt)
                {
                    // 次のフレームへ
                    gimmickInfo[i].motcnt++;		// モーションの次のフレームへ進める
                    gimmickInfo[i].animcnt = 0;	// アニメーションカウンタをリセット

                    // 次のフレームはコマンドか？
                    // コマンドが複数連続で処理できるように、ループをさせておく
                    int loop = 1;			// コマンドがある限りループする
                    while(loop == 1)
                    {
                        // コマンド分岐
                        switch(tblMotion[gimmickInfo[i].motId].item[gimmickInfo[i].motcnt].frameId)
                        {
                        case CHARA_MOTION_CMD_LOOP:
                        {	// モーションをループする(frameCntにモーションindex指定)
                            int motionIndex = tblMotion[gimmickInfo[i].motId].item[gimmickInfo[i].motcnt].frameCnt;		// モーションの先頭に戻す
                            gimmickInfo[i].motcnt = motionIndex;													// モーションの先頭に戻す
                            break;
                        }
                        case CHARA_MOTION_CMD_MOTION:
                        {	// 別のモーションへ(frameCntはモーションID)
                            int motionId = tblMotion[gimmickInfo[i].motId].item[gimmickInfo[i].motcnt].frameCnt;		// モーションID
                            GimmickChangeMotion(i, motionId);													// モーションを変更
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
            if(motChg != -1 && motChg != gimmickInfo[i].motId)
            {
                // 今と別のモーションに変更
               GimmickChangeMotion(i, motChg);
            }
        }
    }
}



void gimmick::Process()
{
    CheckGimmickMotion();
}


void gimmick::Draw(const MATRIX& mView)
{
    int x = 0, y = 0;
    for(int i = 0; i < MAX_GIMMICK; i++)
    {
        if(gimmickInfo[i].active)
        {
            // ワールド座標→画面座標に変換
            VECTOR screenPos = VTransform(VGet(gimmickInfo[i].x, gimmickInfo[i].y, 0), mView);
            int imageIndex = 0;

            if(gimmickInfo[i].type != GIMMICK_TYPE_NONE)
            {
                int frameId = gSceneGameMain->SearchFrame(tblMotion[gimmickInfo[i].motId].item[gimmickInfo[i].motcnt].frameId);
                int cgId = tblFrame[frameId].cgId;

                VECTOR world = VGet(gimmickInfo[i].x, gimmickInfo[i].y, 0);

                if(tblMotion[gimmickInfo[i].motId].mirror_lr == 0)
                {
                    // しない
                    // 描画位置は、基点分ずらした場所
                    x = gimmickInfo[i].x - tblFrame[frameId].cx;
                    y = gimmickInfo[i].y - tblFrame[frameId].cy;

                    // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない


                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgGimmick[cgId]);
                }
                else
                {
                    // する
                    // 描画位置は、左右反転してから基点分ずらした場所
                    x = gimmickInfo[i].x - (tblFrame[frameId].w - tblFrame[frameId].cx);
                    y = gimmickInfo[i].y - tblFrame[frameId].cy;

                    // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

                    
                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawTurnModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgGimmick[cgId]);
                }
            }

            ////デバッグ用
            //// 当たり判定（コリジョン）の可視化
            //// 半透明の赤い矩形で表示
            //SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128); // 半透明設定
            //DrawBox(
            //    (int)screenPos.x, (int)screenPos.y,
            //    (int)screenPos.x + gimmickInfo[i].w, (int)screenPos.y + gimmickInfo[i].h,
            //    GetColor(255, 0, 0), FALSE); // 赤い枠線
            //SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); // ブレンドモードをリセッ

        }
    }

}