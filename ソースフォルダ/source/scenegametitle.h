#pragma once
#include "scenebase.h"
#include <string>

#ifndef _SE_TITLE_ALL_
#define SE_TITLE_BGM 0
#define _SE_TITLE_ALL_ 1
#endif

class SceneGameTitle : public SceneBase
{
public:
	SceneGameTitle(int titleCallType);
	virtual ~SceneGameTitle();

	virtual void Input() override;
	virtual void Process() override;
	virtual void Draw() override;

private:
	// ボタン画像 読み込み/解放
	void LoadButtonResources();
	void ReleaseButtonResources();

	// 点滅
	void UpdateBlink();
	int  GetBlinkAlpha() const;

	// ボタン描画
	void DrawButton(int index, int x, int y);

private:
	int _titleCallType;
	int _cgBg;
	int _se[_SE_TITLE_ALL_];

	// 操作用 SE
	int _seSelect;
	int _seDecide;

	// ボタン画像: 0:Start, 1:Challenge, 2:Exit
	int _cgBtnNormal[3];
	int _cgBtnSelected[3];

	// ステート: 0 フェード開始直後 -> 1 フェード中 -> 2 選択/入力待ち -> 3 決定(フラッシュ+フェード)
	int _step;
	int _select;

	// 通常点滅
	int  _blinkCnt;
	int  _blinkMax;
	bool _blinkDir;

	// 決定時フラッシュ（フェード中も点滅継続）
	bool _isDeciding;
	int  _decideFlashTimer;
	int  _decideFlashFrame;
	int  _decideFlashCount;
	int  _decideFlashTotal;
	bool _decideShowBright;
	int  _decideFadeFrames;
	bool _decideFading;

	// ボタン描画位置
	int _btnBaseX;
	int _btnBaseY;
	int _btnPitchY;

	int _seTitleCall;
	bool _playedTitleCall;
};