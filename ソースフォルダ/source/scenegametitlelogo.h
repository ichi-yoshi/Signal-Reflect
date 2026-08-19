#pragma once
#include "scenebase.h"

class SceneGameTitlelogo : public SceneBase
{
public:

	SceneGameTitlelogo(int titleCallType);			// コンストラクタ
	virtual ~SceneGameTitlelogo();	// デストラクタ

	virtual void Input() override;		// 入力処理
	virtual void Process() override;	// 更新処理
	virtual void Draw() override;		// 描画処理

protected:
	int _titleCallType; // 追加
	int _cgBg;		//背景画像
	int _step;		//初期化ステップ
	int _stepcnt;	//初期化ステップカウンタ
};
