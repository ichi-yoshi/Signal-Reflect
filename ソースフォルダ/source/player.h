#pragma once
#include "character.h" 
#include "mapdata.h"
#include "DxLib.h"

class player : public CHARACTER
{
public:
	player();
	virtual ~player();

	void Init() override;	 // 初期化
	void Process() override; // 入力処理
	void Draw(MATRIX mView); // 描画

	int	AddChara(int type, int x, int y, int arrow);//	 キャラを追加する。typeはCHARA_TYPE_xxxx、arrowは-1:左, 1:右
	void UpdateControl(); // プレイヤー操作処理

private:
	int mx;
};
