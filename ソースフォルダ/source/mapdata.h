#pragma once	// .hの先頭に記述。#includeでこのファイルを何度読み込みしても、1度しか読み込まない
#include "DxLib.h"		// VECTORやMATRIXを定義として使うため、.hに入れておく
#include <vector>
#include <string>
#include <unordered_map>
#include "TiledMap.h"

extern class MapData* gMapData; // グローバル変数の宣言

class MapData {
public:
	MapData();			// コンストラクタ
	virtual ~MapData();	// デストラクタ

	void	Process();	// マップデータ処理, 毎フレーム呼ぶ

	void	Draw(MATRIX mView);		// マップ描画
	void	DrawLayer(MATRIX mView, const tiled::TiledLayer layer);		// レイヤー描画
	void    ChangeChipRange(int layerIndex, int fromChipNo, int toChipNoStart, int count);

	// 当たり判定関連
	int		CheckHitMapChip(int x, int y);	// 指定位置のチップが当たり判定ありか？
	int		CheckHitChip(int chip_no);		// 指定のチップIDが当たり判定ありか？
	int		GetCollisionType(int chip_no);	// 指定のチップIDの当たり判定タイプを取得

	struct HITSLIDE {
		int	hit;				// 当たっていれば1、当たっていないければ0
		int	slide_x, slide_y;	// 当たっている場合、ずらすべき値
		int isSlope;
		VECTOR slopeNormal;	// 斜面の法線ベクトル（isSlopeが1のとき有効）
		int isCorner;      // 角チップなら1
		VECTOR cornerNormal; // 角チップの法線
	};
	HITSLIDE IsHitBox(int box_x, int box_y, int box_w, int box_h, int move_x, int move_y);	// 指定のboxがmove_x,move_yに移動していた場合、マップチップに当たるか？

	int HitMapChipInCollision(int l, int t, int r, int b, int chip_no, int x, int y, int& hl, int& ht, int& hr, int& hb);// マップチップ内コリジョンへのヒット位置チェック
	HITSLIDE PushHitMapChip(int box_x, int box_y, int box_w, int box_h, int move_x, int move_y, int chip_no, int x, int y);// マップチップに対しての押し出し処理

	bool	Load(const std::string path);
	void	SetMap(tiled::TiledMap* map) { _tiledMap = map; }
	const tiled::TiledMap* GetTiledMap() const;// TiledMapのポインタを取得

	// worldのサイズを取得(pixel単位)
	int	GetWorldSizeW() { return _tiledMap->tilewidth * _tiledMap->width; }
	int	GetWorldSizeH() { return _tiledMap->tileheight * _tiledMap->height; }

	// 既存のチップアニメ（タイル間差し替え）定義
	void AddChipAnimation(int gId, int drawId, int viewcnt);

	int GetTileSize() const { return _tiledMap ? _tiledMap->tilewidth : 64; }
	int GetTileSizeH() const { return _tiledMap ? _tiledMap->tileheight : 64; }

	// タイル座標から矩形を取得する関数を追加
	struct MYRECT GetTileRect(int tx, int ty) const;

	void SetMapChip(int x, int y, int newChipNo);

	// 汎用：任意のチップを外部スプライトでアニメ描画に差し替え
	// advanceFrames: 何フレームごとに次コマへ進めるか（SceneGameMain等から自由に設定）
	bool RegisterExternalChipAnimation(int targetGid,
		const std::string& filepath,
		int allNum,
		int xDiv, int yDiv,
		int width, int height,
		int advanceFrames);
	bool UnregisterExternalChipAnimation(int targetGid);
	bool SetExternalChipAnimationSpeed(int targetGid, int advanceFrames);

protected:
	std::vector<std::vector<int>> _cgChipList;		// チップ画像
	tiled::TiledMap* _tiledMap;

private:
	struct TilesetInfo {
		const tiled::TiledTileset& tileset;
		const std::vector<int>& cgChip;
	};

	TilesetInfo GetTilesetInfo(const int gid);
	bool LoadTileset(const std::string path, const tiled::TiledTileset& tileset);

	// アニメーション用
	int _frameCnt;

	typedef struct {
		int		drawId;		// 書き換えるチップID
		int		viewcnt;	// 表示するフレーム数
	} CHIPANIMATION_TIMELINE;

	typedef struct {
		int		gId;		// アニメするチップID(Tiledベース)
		std::vector<CHIPANIMATION_TIMELINE> timeline;	// アニメーションのタイムライン
		int		pos;	// 今のタイムライン位置
		int		cnt;	// 今のフレーム数
	} CHIPANIMATION;

	std::vector<CHIPANIMATION> _chipAnimation;

	// 外部アニメ差し替え（任意チップに対して）
	struct ExternalAnim {
		std::vector<int> handles; // 分割ハンドル配列
		int cur = 0;              // 現在コマ
		int wait = 0;             // 待機カウンタ
		int advance = 3;          // 何フレームごとに次コマへ
	};
	std::unordered_map<int, ExternalAnim> _externalAnim;

	int mapWidth;  // マップの幅
	int mapHeight; // マップの高さ
	std::vector<std::vector<int>> mapData; // マップデータを格納する2D配列
};