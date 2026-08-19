#include "effect.h"
#include "motiondata.h"
#include "framedata.h"
#include "SceneGameMain.h"
#include "MapData.h"
#include "mydraw.h"

extern SceneGameMain* gSceneGameMain;
extern Enemy gEnemy;
extern Enemy2 gEnemy2;

effect::effect()
{
    for(int i = 0; i < MAX_EFFECT; i++)
    {
        effectInfo[i].active = false;     
    }
	// 画像の読み込み
    //プレイヤー関連
	LoadDivGraph("res/effect/player/effect_02.png", 26, 26, 1, 128, 128, &_cgEffect[PT_EFFECT_REFLECT]);
	LoadDivGraph("res/effect/player/effect_01.png", 101, 101, 1, 128, 192, &_cgEffect[PT_EFFECT_MOVE]); 
    LoadDivGraph("res/effect/player/effect_03.png", 73, 73, 1, 128, 192, &_cgEffect[PT_EFFECT_CHARGE]);
    LoadDivGraph("res/effect/player/glass_effect.png", 61, 61, 1, 128, 128, &_cgEffect[PT_GLASS_BREAK]);

    //敵1関連
    LoadDivGraph("res/effect/enemy_1/enemy1_attack_effect.png", 201, 201, 1, 128, 128, &_cgEffect[PT_ENEMY_ATTACK_EFFECT]); 
	LoadDivGraph("res/effect/enemy_1/enemy1_break_effect.png", 15, 15, 1, 128, 128, &_cgEffect[PT_ENEMY_BREAK_EFFECT]);     
    
    //敵2関連
    LoadDivGraph("res/effect/enemy_2/enemy2_bullet.png", 101, 101, 1, 96, 96, &_cgEffect[PT_ENEMY2_ATTACK_BULLET_EFFECT]);      
	LoadDivGraph("res/effect/enemy_2/enemy2_stun_effect.png", 101, 101, 1, 256, 192, &_cgEffect[PT_ENEMY2_STAN_EFFECT]);        
	LoadDivGraph("res/effect/enemy_2/enemy2_charge_effect.png", 22, 22, 1, 192, 192, &_cgEffect[PT_ENEMY2_CHARGE_EFFECT]);   
}

effect::~effect()
{
    for (int i = 0; i < MAX_EFFECT; i++)
    {
        DeleteEffect(effectInfo[i].imageHandle);
    }
}

int effect::AddEffect(int type, int x, int y) 
{
    for(int i=0;i<MAX_EFFECT;i++)
    {
        if(!effectInfo[i].active) 
        {
			effectInfo[i].type = type;  // エフェクトのタイプを設定
			effectInfo[i].x = x;        // 位置を設定
			effectInfo[i].y = y;        // 位置を設定
			effectInfo[i].frame = 0;    // フレームカウンタを初期化
			effectInfo[i].active = true;// 有効フラグを立てる
            effectInfo[i].animcnt = 0;  // アニメーションカウンタを初期化
            effectInfo[i].motcnt = 0;   // モーションカウンタを初期化

            switch(type)
            {
            case EFFECT_TYPE_POINT_1:
            {
                effectInfo[i].w = 128;
                effectInfo[i].h = 128;
                effectInfo[i].motId = MOTION_EFFECT_REFLECT;
                effectInfo[i].maxFrame = 26 * 4;
                break;
            }
            case EFFECT_TYPE_POINT_2:
            {
                effectInfo[i].w = 64;
                effectInfo[i].h = 64;
                effectInfo[i].motId = MOTION_EFFECT_MOVE;
                effectInfo[i].maxFrame = 14;
                break;
            }
            case EFFECT_TYPE_POINT_3:
            {
                effectInfo[i].w = 128;
                effectInfo[i].h = 192;
                effectInfo[i].motId = MOTION_ENEMY2_ATTACK_BULLET_EFFECT;
                effectInfo[i].maxFrame = 10;
                break;
            }
            case EFFECT_TYPE_POINT_4:
            {
                effectInfo[i].w = 256;
                effectInfo[i].h = 192;
                if(gEnemy2.enemies2[i].arrow < 0)
                {
                    effectInfo[i].motId = MOTION_ENEMY2_STAN_EFFECT_L;  // 左向き
                }
                else
                {
                    effectInfo[i].motId = MOTION_ENEMY2_STAN_EFFECT_R;    // 右向き
                }
                effectInfo[i].maxFrame = 600;
                break;
            }
            case EFFECT_TYPE_POINT_5:
            {
                effectInfo[i].w = 256;
                effectInfo[i].h = 192;
                if(gEnemy2.enemies2[i].arrow < 0)
                {
                    effectInfo[i].motId = MOTION_ENEMY2_ATTACK_CHARGE_EFFECT_L;  // 左向き
                }
                else
                {
                    effectInfo[i].motId = MOTION_ENEMY2_ATTACK_CHARGE_EFFECT_R;    // 右向き
                }
                effectInfo[i].maxFrame = 2;
                break;
            }
            case EFFECT_TYPE_POINT_6:
            {
                effectInfo[i].w = 128;
                effectInfo[i].h = 128;
                if(gEnemy.enemies[i].arrow < 0)
                {
                    effectInfo[i].motId = MOTION_ENEMY_BREAK_EFFECT_L;  // 左向き
                }
                else
                {
                    effectInfo[i].motId = MOTION_ENEMY_BREAK_EFFECT_R;    // 右向き
                }
                effectInfo[i].maxFrame = 15*3;
                break;
            }
            case EFFECT_TYPE_POINT_7:
            {
                effectInfo[i].w = 128;
                effectInfo[i].h = 128;
                if(gEnemy.enemies[i].arrow < 0)
                {
                    effectInfo[i].motId = MOTION_ENEMY_ATTACK_EFFECT_L;  // 左向き
                }
                else
                {
                    effectInfo[i].motId = MOTION_ENEMY_ATTACK_EFFECT_R;    // 右向き
                }
                effectInfo[i].maxFrame = 20;
                break;
            }
            case EFFECT_TYPE_POINT_8:
            {
                effectInfo[i].w = 128;
                effectInfo[i].h = 192;
                effectInfo[i].motId = MOTION_EFFECT_CHARGE;
                effectInfo[i].maxFrame = -1; // スティックモード中は無限に表示
                effectInfo[i].autoEnd = false; // 自動削除しない
                break;
            }
            case EFFECT_TYPE_POINT_9:
            {
                effectInfo[i].w = 128;
                effectInfo[i].h = 128;
                effectInfo[i].motId = MOTION_GLASS_BREAK;
                effectInfo[i].maxFrame = 15 * 4;
                break;
            }
            case EFFECT_TYPE_POINT_10:
            {
                effectInfo[i].w = 192;
                effectInfo[i].h = 192;
                effectInfo[i].motId =  MOTION_ENEMY2_CHARGE_EFFECT_R; 
                effectInfo[i].maxFrame = 197;
                break;
            }
            case EFFECT_TYPE_POINT_11:
            {
                effectInfo[i].w = 192;
                effectInfo[i].h = 192;
                effectInfo[i].motId = MOTION_ENEMY2_CHARGE_EFFECT_L;
                effectInfo[i].maxFrame = 197;
                break;
            }
            }
            return i;
        }
	}
	return -1; // 追加できなかった場合
}

// エフェクト削除
void effect::DeleteEffect(int index)
{
    if(index >= 0 && index < MAX_EFFECT)
    {
        effectInfo[index].active = false;
	}
}

// キャラのモーションを変更
void effect::EffectChangeMotion(int index, int motion)
{
    if(effectInfo[index].motId != motion)
    {
        effectInfo[index].motId = motion;
        effectInfo[index].motcnt = 0;
        effectInfo[index].animcnt = 0;
    }
}

void effect::Input()
{
	// 何もしない
}

// キャラのモーション計算
void effect::CheckEffectMotion()
{
    int i;
    for(i = 0; i < MAX_EFFECT; i++)
    {
        if(effectInfo[i].type != EFFECT_TYPE_NONE)
        {
            int motChg = -1;// モーションを変更する場合、ここに指定する
            // モーションは変更されないか？
            if(motChg == -1 || motChg == effectInfo[i].motId)
            {
                // モーション分移動
                // mx,myに移動値を得る
                int mx, my;
                mx = tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].mx;
                my = tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].my;

                // 移動してみる
                effectInfo[i].x += mx;
                effectInfo[i].y += my;

                // 移動可能か？当たり判定。移動不可なら中で位置調整
                //CheckCharaMove(i, mx, my);

                // 今のモーションのままなので、カウンタを進める
                effectInfo[i].animcnt++;

                // モーションの今のフレームは終了したか？
                if(tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].frameCnt <=effectInfo[i].animcnt)
                {
                    // 次のフレームへ
                    effectInfo[i].motcnt++;		// モーションの次のフレームへ進める
                    effectInfo[i].animcnt = 0;	// アニメーションカウンタをリセット

                    // 次のフレームはコマンドか？
                    // コマンドが複数連続で処理できるように、ループをさせておく
                    int loop = 1;			// コマンドがある限りループする
                    while(loop == 1) 
                    {
                        // コマンド分岐
                        switch(tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].frameId)
                        {
                        case CHARA_MOTION_CMD_LOOP:
                        {	// モーションをループする(frameCntにモーションindex指定)
                            int motionIndex = tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].frameCnt;		// モーションの先頭に戻す
                           effectInfo[i].motcnt = motionIndex;													// モーションの先頭に戻す
                            break;
                        }
                        case CHARA_MOTION_CMD_MOTION:
                        {	// 別のモーションへ(frameCntはモーションID)
                            int motionId = tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].frameCnt;		// モーションID
                            EffectChangeMotion(i, motionId);													// モーションを変更
                            //effectInfo[i].active = false; // エフェクトを終了
                            loop = 0;	// ループ終了
                            break;
                        }
                        case CHARA_MOTION_CMD_END:
                        {	// モーション終了（エフェクト削除）
                            effectInfo[i].active = false; // エフェクトを終了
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
            if(motChg != -1 && motChg != effectInfo[i].motId)
            {
                // 今と別のモーションに変更
                EffectChangeMotion(i, motChg);
            }
        }
    }
}

// エフェクトタイプ毎の描画位置調整を取得
void effect::GetDrawOffset(int type, int& offsetX, int& offsetY, int frameCount)
{
    switch(type)
    {
    case EFFECT_TYPE_POINT_1:
    {
        // 反射エフェクト：中央固定
        offsetX = 64 - 128;  // -64: 中央からcxまでの差分;
        offsetY = 64 - 128;  // -64: 中央からcyまでの差分;
        break;
    }
    case EFFECT_TYPE_POINT_2:
    {
        // 反射エフェクト：中央固定
        offsetX = 64 - 128;  // -64: 中央からcxまでの差分;
        offsetY = 96 - 192;  // -96: 中央からcyまでの差分;
        break;
    }
    case EFFECT_TYPE_POINT_3:
    {
        // 反射エフェクト：中央固定
        offsetX = 48 - 96;  // -48: 中央からcxまでの差分;
        offsetY = 48 - 96;  // -48: 中央からcyまでの差分;
        break;
    }
    case EFFECT_TYPE_POINT_4:
    {
        // 反射エフェクト：中央固定
        offsetX = 128 - 256;  // -128: 中央からcxまでの差分;
        offsetY = 96-192;     // -96: 中央からcyまでの差分;
        break;
	}
    case EFFECT_TYPE_POINT_5:
    {
        // 反射エフェクト：中央固定
        offsetX = 128 - 256;  // -128: 中央からcxまでの差分;
        offsetY = 96 - 192;   // -96: 中央からcyまでの差分;
        break;
    }
    case EFFECT_TYPE_POINT_6:
    {
        // 反射エフェクト：中央固定
        offsetX = 64 - 128;  // -64: 中央からcxまでの差分;
        offsetY = 64 - 128;  // -64: 中央からcyまでの差分;
        break;
	}
    case EFFECT_TYPE_POINT_7:
    {
        // 反射エフェクト：中央固定
        offsetX = 64 - 128;  // -64: 中央からcxまでの差分;
        offsetY = 64 - 128;  // -64: 中央からcyまでの差分;
        break;
	}
    case EFFECT_TYPE_POINT_8:
    {
        // 反射エフェクト：中央固定
        offsetX = 64 - 128;  // -64: 中央からcxまでの差分;
        offsetY = 24 - 192;  // -96: 中央からcyまでの差分;
        break;
	}
    case EFFECT_TYPE_POINT_9:
    {
        // 反射エフェクト：中央固定
        offsetX = 64 - 128;  // -64: 中央からcxまでの差分;
        offsetY = 64 - 128;  // -64: 中央からcyまでの差分;
        break;
    }
    case EFFECT_TYPE_POINT_10:
    {
        // 反射エフェクト：中央固定
        offsetX = 190-192;  // -96: 中央からcxまでの差分;
        offsetY = 96 - 192; // -96: 中央からcyまでの差分;
        break;
	}
    case EFFECT_TYPE_POINT_11:
    {
        // 反射エフェクト：中央固定
        offsetX = 2 - 192;  // -96: 中央からcxまでの差分;
        offsetY = 96 - 192; // -96: 中央からcyまでの差分;
        break;
    }
    default:
    {
        offsetX = 0;
        offsetY = 0;
        break;
    }
    }
}

// エフェクト位置を更新
void effect::UpdateEffectPosition(int index, int x, int y)
{
    if(index >= 0 && index < MAX_EFFECT && effectInfo[index].active)
    {
        effectInfo[index].x = x;
        effectInfo[index].y = y;
    }
}

// 処理
void effect::Process()
{
	CheckEffectMotion();// モーション計算

    for(int i=0;i<MAX_EFFECT;i++)
    {
        if(effectInfo[i].active)
        {
			effectInfo[i].frame++;// フレームカウンタを進める
            // maxFrame が -1 の場合は無限ループ（スティックモード用）
            if(effectInfo[i].maxFrame > 0 && effectInfo[i].frame >= effectInfo[i].maxFrame)
            {
                effectInfo[i].active = false;// エフェクト終了
            }
        }
        
        // モーション終了の検知
        if(tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].frameId == CHARA_MOTION_CMD_END)
        {
            if(effectInfo[i].autoEnd)
            {
                DeleteEffect(i); // エフェクトを終了
                effectInfo[i].active = false; // 自動終了
            }
        }
	}
}


void effect::Draw(const MATRIX& mView)
{
	int x = 0, y = 0;
    for(int i=0;i<MAX_EFFECT;i++)
    {
        if(effectInfo[i].active)
        {
            // EFFECT_TYPE_POINT_6は後で描画するためここではスキップ
            if(effectInfo[i].type == EFFECT_TYPE_POINT_6) continue;

            // ワールド座標→画面座標に変換
            VECTOR screenPos = VTransform(VGet(effectInfo[i].x, effectInfo[i].y, 0), mView);
            int imageIndex = 0;

            if(effectInfo[i].type != EFFECT_TYPE_NONE)
            {
                int frameId = gSceneGameMain->SearchFrame(tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].frameId);
                int cgId = tblFrame[frameId].cgId;
                // エフェクトタイプ毎の描画位置調整を取得
                int offsetX, offsetY;
                GetDrawOffset(effectInfo[i].type, offsetX, offsetY, effectInfo[i].frame);
                VECTOR world = VGet(effectInfo[i].x + offsetX, effectInfo[i].y + offsetY, 0);

                // フェードアウト効果：時間経過とともに透明度を下げる
                int alpha = 255;
                if(effectInfo[i].maxFrame > 0)
                {
                    if(effectInfo[i].type == EFFECT_TYPE_POINT_10|| effectInfo[i].type == EFFECT_TYPE_POINT_11 || effectInfo[i].type == EFFECT_TYPE_POINT_4)
                    {
                        // EFFECT_TYPE_POINT_10は最終フレームで瞬間的に透明になる
                        if(effectInfo[i].frame >= effectInfo[i].maxFrame - 1)
                        {
                            alpha = 0; // 瞬間的に透明
                        }
                        else
                        {
                            alpha = 255; // それ以外は完全に不透明
                        }
                    }
                    else
                    {
                        // 他のエフェクトは従来通りの緩やかなフェードアウト
                        alpha = 255 - (255 * effectInfo[i].frame / effectInfo[i].maxFrame);
                    }
                    if(alpha < 0) alpha = 0;    // 念のため範囲内に収める
                    if(alpha > 255) alpha = 255;// 念のため範囲内に収める
                }
     
                // アルファブレンディングを設定
                SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

                if(tblMotion[effectInfo[i].motId].mirror_lr == 0)
                {
                    // しない
                    // 描画位置は、基点分ずらした場所
                    x = effectInfo[i].x - tblFrame[frameId].cx;
                    y = effectInfo[i].y - tblFrame[frameId].cy;

                    // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

                    
                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEffect[cgId]);
                }
                else
                {
                    // する
                    // 描画位置は、左右反転してから基点分ずらした場所
                    x = effectInfo[i].x - (tblFrame[frameId].w - tblFrame[frameId].cx);
                    y = effectInfo[i].y - tblFrame[frameId].cy;

                    // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

                    //VECTOR world = VGet(effectInfo[i].x, effectInfo[i].y, 0);
                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawTurnModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEffect[cgId]);
                }
                // ブレンドモードをリセット
                SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            }
        }
	}  
}


// EFFECT_TYPE_POINT_6専用の描画メソッドを追加
void effect::DrawForegroundEffects(const MATRIX& mView)
{
    int x = 0, y = 0;
    for(int i = 0; i < MAX_EFFECT; i++)
    {
        if(effectInfo[i].active && effectInfo[i].type == EFFECT_TYPE_POINT_6)
        {
            // ワールド座標→画面座標に変換
            VECTOR screenPos = VTransform(VGet(effectInfo[i].x, effectInfo[i].y, 0), mView);
            int imageIndex = 0;

            if(effectInfo[i].type != EFFECT_TYPE_NONE)
            {
                int frameId = gSceneGameMain->SearchFrame(tblMotion[effectInfo[i].motId].item[effectInfo[i].motcnt].frameId);
                int cgId = tblFrame[frameId].cgId;
                // エフェクトタイプ毎の描画位置調整を取得
                int offsetX, offsetY;
                GetDrawOffset(effectInfo[i].type, offsetX, offsetY, effectInfo[i].frame);
                VECTOR world = VGet(effectInfo[i].x + offsetX, effectInfo[i].y + offsetY, 0);

                // フェードアウト効果：時間経過とともに透明度を下げる
                int alpha = 255;
                if(effectInfo[i].maxFrame > 0)
                {
                    // フレーム進行度に応じて透明度を計算（255から0へ）
                    alpha = 255 - (255 * effectInfo[i].frame / effectInfo[i].maxFrame);// 0～255の範囲
                    if(alpha < 0) alpha = 0;    // 念のため範囲内に収める
                    if(alpha > 255) alpha = 255;// 念のため範囲内に収める
                }

                // アルファブレンディングを設定
                SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

                if(tblMotion[effectInfo[i].motId].mirror_lr == 0)
                {
                    // しない
                    // 描画位置は、基点分ずらした場所
                    x = effectInfo[i].x - tblFrame[frameId].cx;
                    y = effectInfo[i].y - tblFrame[frameId].cy;


                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEffect[cgId]);
                }
                else
                {
                    // する
                    // 描画位置は、左右反転してから基点分ずらした場所
                    x = effectInfo[i].x - (tblFrame[frameId].w - tblFrame[frameId].cx);
                    y = effectInfo[i].y - tblFrame[frameId].cy;

                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawTurnModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgEffect[cgId]);
                }
                // ブレンドモードをリセット
                SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            }
        }
    }
}