#pragma once  

#define PT_ITEM 0
#define PT_ITEM_WARPHOLE 100
#define PT_ITEM_WARPHOLE_OUT 310
#define PT_ITEM_ALLNUM 700 // 敵の全パターン枚数
#define CHARA_TYPE_ITEM_NONE	 0	// キャラ無し（use=0的に使用）
#define CHARA_TYPE_ITEM_POINT_0 10 
#define CHARA_TYPE_ITEM_POINT_1 11 
#define CHARA_TYPE_ITEM_POINT_2 12 
#define CHARA_TYPE_ITEM_POINT_3 13 
#define CHARA_TYPE_ITEM_POINT_4 14 
#define CHARA_TYPE_ITEM_POINT_5 15 
#define CHARA_TYPE_ITEM_POINT_6 16
#define CHARA_TYPE_ITEM_POINT_7 17
#define CHARA_TYPE_ITEM_POINT_8 18
#define CHARA_TYPE_ITEM_POINT_9 19
#define CHARA_TYPE_ITEM_POINT_10 20
#define CHARA_TYPE_ITEM_POINT_11 21
#define CHARA_TYPE_ITEM_POINT_12 22

#include "DxLib.h"
#include <vector>
#include "mymath.h"
#include <map>

class items 
{
public:
	items();
	virtual ~items();
	void	Input();// 入力  
	void	Process();	// 処理  
	void	Draw(const DxLib::MATRIX& mView); // DxLib::MATRIX型で宣言
	int _cgItem[PT_ITEM_ALLNUM]; // アイテムの画像ハンドル
	void ItemChangeMotion(int index, int motion);
	void CheckItemMotion();
	void PlaceItemsFromMap();
	int	AddItem(int type, int x, int y, int arrow);
	void DeleteItem(int index);

	// アイテムの構造体  
	struct Item
	{
		int x, y;				// 位置座標  
		int id;					// 敵のID
		int w, h;				// サイズ   
		int hx, hy, hw, hh;		// 当たり判定(配置座標からの差分)
		bool isActive;			// 有効フラグ  
		int imageHandle;		// 画像ハンドル  
		int type;				// アイテムのタイプ
		int arrow;				// 向き(-1:左, 1:右)
		int animcnt;			// アニメーションカウンタ。0～
		int motId;				// モーションID。 MOTION_xxxx_xxxxx
		int motcnt;				// モーションカウンタ。0～
	};

	// アイテムの最大数  
	static const int MAX_ITEM = 1000; // 修正: staticを追加  

	// アイテムの配列  
	Item item[MAX_ITEM];

	// アイテムの数を返す
	int GetItemCount() const;

	// 指定インデックスの当たり判定矩形を返す
	MYRECT GetItemRect(int index) const;

	struct ChipItemInfo 
	{
		int chipNo;
		int charaType;
	};

	void CheckBulletItemHit();	// 弾とItemの当たり判定（CheckCharaRefrect内などで使用）
	void Clear();				// アイテムのクリア
	void CheckItemEnemyHit();

	// アイテム接触処理用
	bool _isContactingItem;    // アイテムと接触中かどうか
	int _contactingItemIndex;  // 接触中のアイテムのインデックス
	int _contactingItemType;   // 接触中のアイテムのタイプ
	bool _itemProcessed;       // アイテムの処理が実行済みかどうか

protected:
	int bulletItemHitCooldownFrame;// 弾とアイテムの当たり判定クールダウンフレーム
};