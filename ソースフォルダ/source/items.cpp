#include "items.h"
#include "SceneGameMain.h"
#include "Character.h"
#include "player.h"
#include "DxLib.h"
#include "mymath.h"
#include "mapdata.h"
#include "mydraw.h"
#include "effect.h"
#include "Music.h"

extern SceneGameMain* gSceneGameMain;
extern Music* gMusic;
extern Enemy gEnemy;
extern Enemy2 gEnemy2;

items::items()
{
    // 敵の初期化
    for (int i = 0; i < MAX_ITEM; i++)
    {
        item[i].isActive = false;
    }

    // 画像の読み込み
    LoadDivGraph("res/gimmick/warp/warp_01.png", 201, 201, 1, 128, 128, &_cgItem[PT_ITEM_WARPHOLE]);    //ワープホール（入口)
	LoadDivGraph("res/gimmick/warp/warp_02.png", 201, 201, 1, 128, 128, &_cgItem[PT_ITEM_WARPHOLE_OUT]);//ワープホール（出口)
   
    // アイテム接触状態の初期化
    _isContactingItem = false;
    _contactingItemIndex = -1;
    _contactingItemType = -1;
    _itemProcessed = false;

}

items::~items()
{
    DeleteGraph(item[0].imageHandle);
}

// 敵の削除
void items::DeleteItem(int index)
{
    if(index >= 0 && index < MAX_ITEM)
    {
        item[index].type = CHARA_TYPE_ITEM_NONE;
        item[index].isActive = false;
        item[index].x = 0;
        item[index].y = 0;
        item[index].w = 0;
        item[index].h = 0;
        item[index].hx = 0;
        item[index].hy = 0;
        item[index].hw = 0;
        item[index].hh = 0;
       
    }
}

// 敵の数を返す
int items::GetItemCount() const
{
    int count = 0;
    for (int i = 0; i < MAX_ITEM; ++i)
    {
        if (item[i].type != CHARA_TYPE_ITEM_NONE&& item[i].isActive)
        {
            ++count;
        }
    }
    return count;
}

// 指定インデックスの当たり判定矩形を返す
MYRECT items::GetItemRect(int index) const
{
    MYRECT rc = { 0, 0, 0, 0 };
    if (index >= 0 && index < MAX_ITEM && item[index].type != CHARA_TYPE_ITEM_NONE&& item[index].isActive)
    {
        rc.x = item[index].x + item[index].hx;
        rc.y = item[index].y + item[index].hy;
        rc.w = item[index].w;
        rc.h = item[index].h;
    }
    return rc;
}

// 全アイテム無効化（アイテムが無いステージへ更新する際に使用）
void items::Clear()
{
    for(int i=0; i<MAX_ITEM; i++)
    {
        item[i].isActive = false;
        item[i].type = CHARA_TYPE_ITEM_NONE;
	}
}

// 敵を追加する関数（タイプ、X座標、Y座標、向き）
int items::AddItem(int type, int x, int y, int arrow)
{
    
    for(int i = 0; i < MAX_ITEM; i++)
    {
        if(!item[i].isActive)
        {
            item[i].x = x;
            item[i].y = y;
            item[i].type = type; 
			item[i].arrow = arrow;  // 向き(-1:左, 1:右)
            item[i].animcnt = 0;    // アニメーションカウンタ初期化
            item[i].motcnt = 0;     // モーションカウンタ初期化
            item[i].motId = 0;      // デフォルト値で初期化
            // タイプに応じたサイズ設定
            switch (item[i].type)
            {
                case CHARA_TYPE_ITEM_POINT_0://チェックポイント
                {
                    item[i].w = 128;  
                    item[i].h = 192;
                    break;
			    }
				case CHARA_TYPE_ITEM_POINT_1://とげ(縦)
                {
                    item[i].w = 32;  
                    item[i].h = 70;
			    	break;
                }
				case CHARA_TYPE_ITEM_POINT_12://とげ（横）
                {
                    item[i].w = 70;
                    item[i].h = 32;
                    break;
                }
                case CHARA_TYPE_ITEM_POINT_2://スイッチ
                {
                    item[i].w = 70;  
                    item[i].h = 70;
                    break;
                }
                case CHARA_TYPE_ITEM_POINT_3://扉
                {
                    item[i].w = 64;  
                    item[i].h = 64;
                    break;
                }
				case CHARA_TYPE_ITEM_POINT_4://ワープホール入口
                {
                    item[i].w = 128;  
                    item[i].h = 128;
					item[i].motId = MOTION_ITEM_WARPHOLE;
                    break;
				}
				case CHARA_TYPE_ITEM_POINT_5://ワープホール出口
                {
					item[i].w = 128;  
					item[i].h = 128;
                    item[i].motId = MOTION_ITEM_WARPHOLE_OUT;
					break;
                }
                case CHARA_TYPE_ITEM_POINT_8:   //ベクトルウォール
                case CHARA_TYPE_ITEM_POINT_9:   //ベクトルウォール
				case CHARA_TYPE_ITEM_POINT_10:  //ベクトルウォール
				case CHARA_TYPE_ITEM_POINT_11:  //ベクトルウォール
                {
                    item[i].w = 32;  // アイテム画像サイズに合わせる
                    item[i].h = 32;
                    break;
                }
            }
            item[i].isActive = true;
            item[i].imageHandle = _cgItem[type];  // タイプに応じた画像設定

            return i;  // 作成した敵のインデックスを返す
        }
    }
    return -1;  // 敵を作成できなかった場合
}

// キャラのモーションを変更
void items::ItemChangeMotion(int index, int motion)
{
    if(item[index].motId != motion)
    {
        item[index].motId = motion;
        item[index].motcnt = 0;
        item[index].animcnt = 0;
    }
}

// キャラのモーション計算
void items::CheckItemMotion()
{
    int i;
    for(i = 0; i < MAX_ITEM; i++)
    {
        if(item[i].type != CHARA_TYPE_ITEM_NONE)
        {
            int motChg = -1;// モーションを変更する場合、ここに指定する
            // モーションは変更されないか？
            if(motChg == -1 || motChg == item[i].motId)
            {
                // モーション分移動
                // mx,myに移動値を得る
                int mx, my;
                mx = tblMotion[item[i].motId].item[item[i].motcnt].mx;
                my = tblMotion[item[i].motId].item[item[i].motcnt].my;

                // 移動してみる
                item[i].x += mx;
                item[i].y += my;

                // 今のモーションのままなので、カウンタを進める
               item[i].animcnt++;

                // モーションの今のフレームは終了したか？
                if(tblMotion[item[i].motId].item[item[i].motcnt].frameCnt <= item[i].animcnt)
                {
                    // 次のフレームへ
                    item[i].motcnt++;		// モーションの次のフレームへ進める
                    item[i].animcnt = 0;	// アニメーションカウンタをリセット

                    // 次のフレームはコマンドか？
                    // コマンドが複数連続で処理できるように、ループをさせておく
                    int loop = 1;			// コマンドがある限りループする
                    while(loop == 1)
                    {
                        // コマンド分岐
                        switch(tblMotion[item[i].motId].item[item[i].motcnt].frameId)
                        {
                        case CHARA_MOTION_CMD_LOOP:
                        {	// モーションをループする(frameCntにモーションindex指定)
                            int motionIndex = tblMotion[item[i].motId].item[item[i].motcnt].frameCnt;		// モーションの先頭に戻す
                            item[i].motcnt = motionIndex;													// モーションの先頭に戻す
                            break;
                        }
                        case CHARA_MOTION_CMD_MOTION:
                        {	// 別のモーションへ(frameCntはモーションID)
                            int motionId = tblMotion[item[i].motId].item[item[i].motcnt].frameCnt;		// モーションID
                            ItemChangeMotion(i, motionId);													// モーションを変更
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
            if(motChg != -1 && motChg != item[i].motId)
            {
                // 今と別のモーションに変更
                ItemChangeMotion(i, motChg);
            }
        }
    }
}

void items::Input()
{
    // 入力処理は特に必要ない
}

void items::Process()
{
    CheckItemMotion();
}

// 弾とItemの当たり判定（CheckCharaRefrect内などで使用）
void items::CheckBulletItemHit()
{
    // クールダウン中なら何もしない
    if(bulletItemHitCooldownFrame > 0) 
    {
        --bulletItemHitCooldownFrame;
        return;
    }

    // 配列を直接ループして、アクティブなアイテムのみチェック
    for(int i = 0; i < MAX_ITEM; ++i)
    {
        // アクティブでないアイテムはスキップ
        if(!item[i].isActive || item[i].type == CHARA_TYPE_ITEM_NONE) 
        {
            continue;
        }
       
        MYRECT itemRect = GetItemRect(i);
        VECTOR bulletPos = gSceneGameMain->_reflect.GetLineInfo().startPos;

        if(gSceneGameMain->_reflect.GetLineInfo()._isActive)
        {

            VECTOR itemPos = VGet(itemRect.x + itemRect.w / 2, itemRect.y + itemRect.h / 2, 0);// アイテムの中心座標

            float dist = VSize(VSub(itemPos, bulletPos));// 弾とEnemyの距離
            float hitRadius = 60.0f;// 当たり判定の半径
            if(dist < hitRadius)
            {
                // Enemyの向き
                int enemyArrow = item[i].arrow; // -1:左, 1:右

                // 弾の進行方向
                VECTOR dir = gSceneGameMain->_reflect.GetLineInfo().dirVec;

                // 弾がEnemyの後ろ側から当たったか判定
                bool isFrontHit = false;
                if(enemyArrow == 1)         // 右向き
                {
                    if(bulletPos.x < itemPos.x && dir.x > 0)
                        isFrontHit = true;
                }
                else if(enemyArrow == -1)   // 左向き
                {
                    if(bulletPos.x > itemPos.x && dir.x < 0)
                        isFrontHit = true;
                }

                if(isFrontHit || !isFrontHit)
                {
                    switch(item[i].type)
                    {
					//ベクトル変更壁
                    case CHARA_TYPE_ITEM_POINT_8://右
                    {
                        gSceneGameMain->_reflect.GetLineInfo().dirVec = VGet(1, 0, 0);
                        gSceneGameMain->_reflect.GetLineInfo().reflectDrawDir = gSceneGameMain->_reflect.GetLineInfo().dirVec;
                        gMusic->PlaySE(SE_FORCED_MOVEMENT);//強制移動BGM再生
                    }
                    break;
                    case CHARA_TYPE_ITEM_POINT_9://上
                    {
                        gSceneGameMain->_reflect.GetLineInfo().dirVec = VGet(0, 1, 0);
                        gSceneGameMain->_reflect.GetLineInfo().reflectDrawDir = gSceneGameMain->_reflect.GetLineInfo().dirVec;
                        gMusic->PlaySE(SE_FORCED_MOVEMENT);//強制移動BGM再生
                    }
                    break;
                    case CHARA_TYPE_ITEM_POINT_10://左
                    {
                        gSceneGameMain->_reflect.GetLineInfo().dirVec = VGet(-1, 0, 0);
                        gSceneGameMain->_reflect.GetLineInfo().reflectDrawDir = gSceneGameMain->_reflect.GetLineInfo().dirVec;
                        gMusic->PlaySE(SE_FORCED_MOVEMENT);//強制移動BGM再生
                    }
                    break;
                    case CHARA_TYPE_ITEM_POINT_11://下
                    {
                        gSceneGameMain->_reflect.GetLineInfo().dirVec = VGet(0, -1, 0);
                        gSceneGameMain->_reflect.GetLineInfo().reflectDrawDir = gSceneGameMain->_reflect.GetLineInfo().dirVec;
						gMusic->PlaySE(SE_FORCED_MOVEMENT);//強制移動BGM再生
                    }
                    break;
                    }
                }
				bulletItemHitCooldownFrame = 30;// クールダウンフレームを設定
                break;
            }
        }      
    } 
}

// 敵1とアイテムの当たり判定
void items::CheckItemEnemyHit()
{
    //アイテムの数を取得
    int itemCount = GetItemCount();
    for(int i = 0; i < itemCount; ++i)
    {
        MYRECT itemRect = GetItemRect(i);

        //敵1の当たり判定 
        int enemyCount = gEnemy.GetEnemyCount();
        for(int e = 0; e < enemyCount; ++e)
        {
            MYRECT enemyRect = gEnemy.GetEnemyRect(e);

            // 当たり判定
            if(IsHitBox(itemRect.x, itemRect.y, itemRect.w, itemRect.h,
                enemyRect.x, enemyRect.y, enemyRect.w, enemyRect.h) == 1)
            {
                // 接触状態のチェック - 既に処理済みなら何もしない
                if(_isContactingItem && _contactingItemIndex == i && _contactingItemType == item[i].type)
                {
                    continue; // 既に処理済みなのでスキップ
                }

                // 新しい接触状態を設定
                _isContactingItem = true;
                _contactingItemIndex = i;
                _contactingItemType = item[i].type;
                _itemProcessed = false;

                // 当たったときの処理（一度だけ実行される）
                if(!_itemProcessed)
                {
                    // 当たったときの処理
                    switch(item[i].type)
                    {
                    case CHARA_TYPE_ITEM_POINT_2://リスポーン更新地点
                    {
                        // チップ番号56～67を22～33に置き換え
                        int tileSize = gMapData->GetTileSize();
                        int mapWidth = gMapData->GetWorldSizeW() / tileSize;
                        int mapHeight = gMapData->GetWorldSizeH() / tileSize;

                        for(int y = 0; y < mapHeight; ++y)
                        {
                            for(int x = 0; x < mapWidth; ++x)
                            {
                                int chipNo = gMapData->CheckHitMapChip(x, y);
                                if(chipNo == 42)
                                {
                                    gMapData->SetMapChip(x, y, 43);
                                }
                                if(chipNo == 43)
                                {
                                    gMapData->SetMapChip(x, y, 42);
                                }
                            }
                        }
                        // チップ番号56～67を22～33に置き換え
                        mapWidth = gMapData->GetWorldSizeW() / tileSize;	// マップの幅（チップ数）
                        mapHeight = gMapData->GetWorldSizeH() / tileSize;	// マップの高さ（チップ数）
                        for(int y = 0; y < mapHeight; ++y)
                        {
                            for(int x = 0; x < mapWidth; ++x)
                            {
                                int chipNo = gMapData->CheckHitMapChip(x, y);	// チップ番号を取得
                                if(chipNo == 38)
                                {
                                    int newChipNo = 40;
                                    gMapData->SetMapChip(x, y, newChipNo);		// チップを置き換え

                                }
                                else if(chipNo == 40)
                                {
                                    int newChipNo = 38;
                                    gMapData->SetMapChip(x, y, newChipNo);		// チップを置き換え
                                }
                                else if(chipNo == 39)
                                {
                                    int newChipNo = 41;
                                    gMapData->SetMapChip(x, y, newChipNo);		// チップを置き換え
                                }
                                else if(chipNo == 41)
                                {
                                    int newChipNo = 39;
                                    gMapData->SetMapChip(x, y, newChipNo);		// チップを置き換え
                                }
                            }
                        }
                        _itemProcessed = true; // 処理完了フラグを設定
                        break;
                    }
                    }
                }
            }
            else
            {
                // 接触していない場合、この敵とアイテムの組み合わせの接触状態をリセット
                if(_contactingItemIndex == i)
                {
                    _isContactingItem = false;
                    _contactingItemIndex = -1;
                    _contactingItemType = -1;
                    _itemProcessed = false;
                }
            }
        }
    }
}

//アイテムの配置処理を関数化
void items::PlaceItemsFromMap()
{
    int tileSize = gMapData->GetTileSize();					// マップチップのサイズ
    int mapWidth = gMapData->GetWorldSizeW() / tileSize;	// マップの幅（チップ数）
    int mapHeight = gMapData->GetWorldSizeH() / tileSize;	// マップの高さ（チップ数）

    // チップ番号と対応するアイテムの情報
    ChipItemInfo chipitems[]
    {
        {42, CHARA_TYPE_ITEM_POINT_2},
        {43, CHARA_TYPE_ITEM_POINT_2},
        {50, CHARA_TYPE_ITEM_POINT_0},
        {63, CHARA_TYPE_ITEM_POINT_3},
        {68, CHARA_TYPE_ITEM_POINT_1},
        {68, CHARA_TYPE_ITEM_POINT_12},
        {71, CHARA_TYPE_ITEM_POINT_4},
        {72, CHARA_TYPE_ITEM_POINT_4},
        {73, CHARA_TYPE_ITEM_POINT_4},
        {74, CHARA_TYPE_ITEM_POINT_4},
        {75, CHARA_TYPE_ITEM_POINT_5},
		{76, CHARA_TYPE_ITEM_POINT_5},
        {77, CHARA_TYPE_ITEM_POINT_5},
        {78, CHARA_TYPE_ITEM_POINT_5},
        {80, CHARA_TYPE_ITEM_POINT_8},
        {81, CHARA_TYPE_ITEM_POINT_9},
        {82, CHARA_TYPE_ITEM_POINT_10},
		{83, CHARA_TYPE_ITEM_POINT_11},
        {111,CHARA_TYPE_ITEM_POINT_4},
        {109,CHARA_TYPE_ITEM_POINT_4},
        {113,CHARA_TYPE_ITEM_POINT_5},
        {114,CHARA_TYPE_ITEM_POINT_5},
        // 必要ならここに追加
    };

    Clear();

    // マップ全体を走査してアイテムチップを探す
    for(int y = 0; y <= mapHeight; ++y)
    {
        for(int x = 0; x < mapWidth; ++x)
        {
            int chipNo = gMapData->CheckHitMapChip(x, y);	// チップ番号を取得
            if(chipNo == 0) continue;						// 空白チップはスキップ

            for(const auto& info : chipitems)
            {
				// チップ番号が一致したら対応するアイテムを配置
                if(chipNo == info.chipNo)
                {
                    int px = x * tileSize;
                    int py = y * tileSize;
                    
                    //スイッチ
                    if(chipNo == 42 || chipNo == 43)
                    {
                        px += tileSize / 2 - 70 / 2;
                        py += tileSize / 2 - 70 / 2;
                    }
                    //とげ
                    if(chipNo == 68)
                    {
                        if(info.charaType == CHARA_TYPE_ITEM_POINT_1)
                        {
                            px += tileSize / 2 - 32 / 2;
                            py += tileSize / 2 - 70 / 2;
                        }
                        else if(info.charaType == CHARA_TYPE_ITEM_POINT_12)
                        {
                            px += tileSize / 2 - 70 / 2;
                            py += tileSize / 2 - 32 / 2;
                        }
                    }
                    //ワープ出口
                    if(chipNo == 75||chipNo == 76||chipNo == 77 || chipNo ==78|| chipNo == 113|| chipNo == 114)
                    {
                        px += tileSize / 2 - 128 / 2;
                        py += tileSize / 2 - 128 / 2;
                    }
                    if(chipNo == 80 || chipNo == 81 || chipNo == 82 || chipNo == 83)
                    {
                        px += tileSize / 2 - 32 / 2;
                        py += tileSize / 2 - 32 / 2;
					} 
                    AddItem(info.charaType, px, py, -1);// アイテムを追加
                }
            }
        }
    }
}



void items::Draw(const MATRIX& mView)
{
	int x = 0, y = 0;
    // 各敵の描画
    for (int i = 0; i < MAX_ITEM; i++)
    {
        if (item[i].isActive)
        {
            // ワールド座標→画面座標に変換
            VECTOR screenPos = VTransform(VGet(item[i].x, item[i].y, 0), mView);
            int imageIndex = 0;

            if(item[i].type != CHARA_TYPE_ITEM_NONE)
            {
                int frameId = gSceneGameMain->SearchFrame(tblMotion[item[i].motId].item[item[i].motcnt].frameId);
                int cgId = tblFrame[frameId].cgId;
              
                VECTOR world = VGet(item[i].x, item[i].y, 0);

                if(tblMotion[item[i].motId].mirror_lr == 0)
                {
                    // しない
                    // 描画位置は、基点分ずらした場所
                    x = item[i].x - tblFrame[frameId].cx;
                    y = item[i].y - tblFrame[frameId].cy;
                    // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない
                    // 
                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgItem[cgId]);
                }
                else
                {
                    // する
                    // 描画位置は、左右反転してから基点分ずらした場所
                    x = item[i].x - (tblFrame[frameId].w - tblFrame[frameId].cx);
                    y = item[i].y - tblFrame[frameId].cy;
                    // ※このx,yはDrawGraph()用に画像の左上になるので、MyDrawModiGraph()の中心位置には合わない

                    // 画像の中心をworld座標とするので、サイズ/2だけずらす
                    world.x += tblFrame[frameId].w / 2;
                    world.y += tblFrame[frameId].h / 2;
                    MyDrawTurnModiGraph(mView, world, 1.f, 0.f, tblFrame[frameId].w, tblFrame[frameId].h, _cgItem[cgId]);
                }
            }
           
            //// 当たり判定（コリジョン）の可視化
            //// 半透明の赤い矩形で表示
            //SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);  // 半透明設定
            //DrawBox(
            //    (int)screenPos.x, (int)screenPos.y,
            //    (int)screenPos.x + item[i].w, (int)screenPos.y + item[i].h,
            //    GetColor(255, 0, 0), FALSE);            // 赤い枠線
            //SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);  // ブレンドモードをリセット
        }
    }
}