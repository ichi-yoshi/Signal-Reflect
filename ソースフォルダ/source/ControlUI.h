#pragma once
class ControlUI
{
public:
	ControlUI();		  // コンストラクタ
	virtual ~ControlUI(); // デストラクタ

	void UpdateControlUI();	// コントロールUI更新
	void DrawControlUI();	// コントロールUI描画

	// 操作方法UI画像ハンドル（初期値 -1）
	int _cgControl1;
	int _cgControl2;
	int _cgControl3;
	int _cgControl4;

	// 表示ステート管理（0:Hidden, 1:FadingIn, 2:Shown, 3:FadingOut）
	int _controlUIState;	  // コントローラーUIの表示ステート
	int _controlWaitFrames;   // 待機2秒用
	int _controlFadeInCnt;    // フェードインカウンタ
	int _controlFadeOutCnt;   // フェードアウトカウンタ
};

