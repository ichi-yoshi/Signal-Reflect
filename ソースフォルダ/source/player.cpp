#include "player.h"
#include "gamemain.h"
#include "SceneGameMain.h"
#include "gamepad.h"
#include <DxLib.h>
#include "framedata.h"
#include "motiondata.h"
#include "Character.h"
#include "music.h"
#include "Camera.h"
#include "mydraw.h"

//GamePad gPad; 
extern SceneGameMain* gSceneGameMain;
extern Music* gMusic;


player::player():CHARACTER()
{
    type = CHARA_TYPE_PLAYER1;          // キャラタイプ。 CHARA_TYPE_xxxx  
    x = 0;                              // 配置座標X
    y = 0;                              // 配置座標Y   
    hx = -30;                           // 当たり判定Xオフセット
    hy = -180;                          // 当たり判定Yオフセット
    hw = 45;                            // 当たり判定幅
    hh = 185;                           // 地形/キャラ用当たり判定(配置座標からの差分)  
    hp = 1;                             // 体力/最大体力
    maxhp = 1;                          // 体力/最大体力  
    arrow = 1;                          // 向き。左 = -1, 右 = 1  
    motId = MOTION_R_STAND;             // モーションID。 MOTION_xxxx_xxxxx  
    motcnt = 0;                         // モーションカウンタ。0～  
    animcnt = 0;                        // アニメーションカウンタ。0～  
    useGravity = 1;                     // 重力処理をするなら1, 落ちないなら0  
    gravity = 0;                        // 重力による加速値  
    stand = 0;                          // 床フラグ。着地していたら1  
    respawn = 0;                        // リスポーンフラグ。リスポーンするなら1  
    respawn_x = x;
    respawn_y = y;                      // リスポーン座標  
    controlmode = 0;                    // スティックモード初期化
    Downpoint = 0;                      // 死亡判定ポイント 
}

player::~player()
{
    // 特に何もしない
}
  
void player::Init() 
{
    
}


void player::UpdateControl()
{
    if(standTimer > 0) return;

    if(!gSceneGameMain->_cam._CameraMove)
    {
        // Bボタンでモード切り替え
        if(stand == 1)
        {
            if(gPad._trg & PAD_INPUT_B && !gSceneGameMain->_reflect.GetLineInfo()._isActive)
            {
                int newMode = (controlmode == 0) ? 1 : 0;
                controlmode = newMode;
                if(controlmode == 1)
                {
                    gMusic->PlaySE(SE_PLAYERSTICKMODE);
                    gMusic->StopAllVoiceSE();
                    gMusic->PlaySE(SE_CHARGE_VOICE);
                }
            }
        }

        int padNo = 0;
        int useLRMove = 0;
        int moveSpeed = 10;
        int motChg = -1;
        mx = 0;

        // 現在のモーションによって操作を分ける
        switch(motId)
        {
        case MOTION_R_STAND:
        case MOTION_L_STAND:
        case MOTION_R_RUN:
        case MOTION_L_RUN:
            // 何も入力が無ければ立ち
            if(arrow < 0)
            {
                motChg = MOTION_L_STAND;
            }
            else
            {
                motChg = MOTION_R_STAND;
            }
            useLRMove = 1;
            // 左右でモーションだけ切り替える
            if(gPad._key & PAD_INPUT_LEFT && controlmode == 0)
            {
                motChg = MOTION_L_RUN;
                arrow = -1;
            }
            if(gPad._key & PAD_INPUT_RIGHT && controlmode == 0)
            {
                motChg = MOTION_R_RUN;
                arrow = 1;
            }
            //// ジャンプ（デバック用にXボタン）
   //         if ((gPad._trg & PAD_INPUT_X) && controlmode == 0 && stand == 1)
   //         {
   //             gravity=-24;
   //             
   //         }
   //         break;
                    // 下降しはじめたか？
// 変更後
            if (gravity > 0 && stand == 0)
            {
                if(arrow < 0)
                {
                    motChg = MOTION_L_JUMP_DOWN;
                }
                else
                {
                    motChg = MOTION_R_JUMP_DOWN;
                }
            }

            if(Downpoint == 1)
            {
                // 死亡時にcontrolmodeはリセットしない
                if(arrow < 0)
                {
                    motChg = MOTION_L_DOWN;
                }
                else
                {
                    motChg = MOTION_R_DOWN;
                }
            }
            else if(controlmode == 1)
            {
                if(arrow < 0)
                {
                    motChg = MOTION_L_CHARGE;
                }
                else
                {
                    motChg = MOTION_R_CHARGE;
                }
            }
            break;
        case MOTION_L_CHARGE:
        case MOTION_R_CHARGE:
            useLRMove = 1;
            // 死亡判定を追加
            if(Downpoint == 1)
            {
                // 死亡時にcontrolmodeはリセットしない
                if(arrow < 0)
                {
                    motChg = MOTION_L_DOWN;
                }
                else
                {
                    motChg = MOTION_R_DOWN;
                }
            }
            else if(controlmode == 0)
            {
                if(arrow < 0)
                {
                    motChg = MOTION_L_STAND;
                }
                else
                {
                    motChg = MOTION_R_STAND;
                }
            }
            break;
        case MOTION_L_JUMP_DOWN:
        case MOTION_R_JUMP_DOWN:
            useLRMove = 1;
            if(stand != 0)
                // 死亡判定を追加
                if(Downpoint == 1)
                {
                    // 死亡時にcontrolmodeはリセットしない
                    if(arrow < 0)
                    {
                        motChg = MOTION_L_DOWN;
                    }
                    else
                    {
                        motChg = MOTION_R_DOWN;
                    }
                }
                else if(stand != 0)
                {
                    //  着地したら立ち状態へ戻す
                    if(arrow < 0)
                    {
                        motChg = MOTION_L_STAND;
                    }
                    else
                    {
                        motChg = MOTION_R_STAND;
                    }
                    gMusic->PlaySE(SE_STAND);
                }
                break;
        case MOTION_L_DOWN:
        case MOTION_R_DOWN:
			this->hh = 10; // ダウン中は当たり判定を小さくする
			this->hy = -10;// ダウン中は当たり判定を小さくする
			this->hw = 40;// ダウン中は当たり判定を小さくする
            break;
        }

        // 入力によって操作
        if(useLRMove != 0)
        {
            if(gPad._key & PAD_INPUT_LEFT && controlmode == 0)
            {
                mx = -moveSpeed;
            }
            if(gPad._key & PAD_INPUT_RIGHT && controlmode == 0)
            {
                mx = moveSpeed;
            }
            x += mx;

            if(mx != 0)
            {
                // 移動中は移動SEをループ再生（未再生時のみ）
                if(gMusic->GetSEHandle(SE_PLAYERMOVE) != -1)
                {
                    // 既に再生中でない場合のみ再生
                    if(CheckSoundMem(gMusic->GetSEHandle(SE_PLAYERMOVE)) == 0)
                    {
                        gMusic->PlaySE(SE_PLAYERMOVE, DX_PLAYTYPE_LOOP);
                    }
                }
            }
            else 
            {
                // 移動していない場合は音を停止
                if(gMusic->GetSEHandle(SE_PLAYERMOVE) != -1)
                {
                    gMusic->StopSE(SE_PLAYERMOVE);
                }
            }
            // プレイヤーのキャラ番号（例: 0）を指定

            gSceneGameMain->CheckCharaMove(0, mx, 0);

        }
        else
        {
            // 移動していない場合は音を停止
            if(gMusic->GetSEHandle(SE_PLAYERMOVE) != -1)
            {
                gMusic->StopSE(SE_PLAYERMOVE);
            }
        }

        //// 攻撃
        //if (gPad._trg & PAD_INPUT_A) 
        // {
        //    motChg = (getArrow() < 0) ? MOTION_L_ATTACK : MOTION_R_ATTACK;
        //}

        // 床上では落下モーションへ切り替えない（移動床対策）
        if (stand == 1 && (motChg == MOTION_L_JUMP_DOWN || motChg == MOTION_R_JUMP_DOWN))
        {
            motChg = (arrow < 0) ? MOTION_L_STAND : MOTION_R_STAND;
        }

        // モーション切替
        if(motChg != -1 && motChg != motId)
        {
            motId = motChg;
            motcnt = 0;
            animcnt = 0;
        }
    }
}

void player::Process() 
{
    // 必要な処理を書く
}

void player::Draw(MATRIX mView)
{  

}