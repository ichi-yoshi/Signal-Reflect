#include "ControlUI.h"
#include "DxLib.h"
#include "scenegamemain.h"

//コントロールUIの表示関連定数
static const int CONTROL_WAIT_FRAMES = 120; // 2秒@60FPS
static const int CONTROL_FADEIN_FRAMES = 30;  // InはOutQuadで
static const int CONTROL_FADEOUT_FRAMES = 20;  // OutはLinearで

extern SceneGameMain* gSceneGameMain;

ControlUI::ControlUI()
{
	// コントロール説明画像の読み込み
	_cgControl1 = LoadGraph("res/Game_UI/control_UI/control1.png");
	_cgControl2 = LoadGraph("res/Game_UI/control_UI/control2.png");
	_cgControl3 = LoadGraph("res/Game_UI/control_UI/control3.png");
	_cgControl4 = LoadGraph("res/Game_UI/control_UI/control4.png");

	//コントローラーUIの初期化
	// 表示ステート管理（0:Hidden, 1:FadingIn, 2:Shown, 3:FadingOut）
	_controlUIState = 0;
	_controlWaitFrames = 0;   // 待機2秒用
	_controlFadeInCnt = 0;    // フェードインカウンタ
	_controlFadeOutCnt = 0;   // フェードアウトカウンタ
}

ControlUI::~ControlUI()
{
	// コントロールUI画像の削除
	if (_cgControl1 != -1) { DeleteGraph(_cgControl1); _cgControl1 = -1; }
	if (_cgControl2 != -1) { DeleteGraph(_cgControl2); _cgControl2 = -1; }
	if (_cgControl3 != -1) { DeleteGraph(_cgControl3); _cgControl3 = -1; }
	if (_cgControl4 != -1) { DeleteGraph(_cgControl4); _cgControl4 = -1; }
}

//コントロールUI: 更新
void ControlUI::UpdateControlUI()
{
	// 待機モーション かつ カメラ手動移動していない
	bool playerIdle = false;
	for (int i = 0; i < CHARA_MAX; ++i)
	{
		if (gSceneGameMain->Chara[i].type == CHARA_TYPE_PLAYER1)
		{
			playerIdle = (gSceneGameMain->Chara[i].motId == MOTION_L_STAND || gSceneGameMain->Chara[i].motId == MOTION_R_STAND);
			break;
		}
	}
	const bool condIdleAndCamStill = (playerIdle && !gSceneGameMain->_cam._CameraMove);

	// Hidden 中のみ待機フレーム加算
	if (_controlUIState == 0)
	{
		if (condIdleAndCamStill) { _controlWaitFrames++; }
		else { _controlWaitFrames = 0; }
	}

	// 待機2秒達成 → フェードイン開始
	if (_controlUIState == 0 && _controlWaitFrames >= CONTROL_WAIT_FRAMES)
	{
		_controlUIState = 1;
		_controlFadeInCnt = 0;
	}

	// フェードイン（EasingOutQuad）
	if (_controlUIState == 1)
	{
		if (!condIdleAndCamStill)
		{
			_controlUIState = 3; // 中断→フェードアウトへ
			_controlFadeOutCnt = 0;
		}
		else
		{
			_controlFadeInCnt++;
			if (_controlFadeInCnt >= CONTROL_FADEIN_FRAMES)
			{
				_controlUIState = 2; // 表示
			}
		}
	}
	// 表示中に条件崩れ → フェードアウトへ
	else if (_controlUIState == 2 && !condIdleAndCamStill)
	{
		_controlUIState = 3;
		_controlFadeOutCnt = 0;
	}
	// フェードアウト（EasingLinear）
	else if (_controlUIState == 3)
	{
		_controlFadeOutCnt++;
		if (_controlFadeOutCnt >= CONTROL_FADEOUT_FRAMES)
		{
			_controlUIState = 0;
			_controlWaitFrames = 0;
			_controlFadeInCnt = 0;
			_controlFadeOutCnt = 0;
		}
	}
}

//コントロールUI: 描画
void ControlUI::DrawControlUI()
{
	if (_controlUIState == 0) return;

	// VigilanceGauge の直下（SceneGameMain側で固定表示）
	const int endX = 64;
	const int topY = 32 + 196 + 8; // baseY + gaugeSize + margin

	// 左画面外の開始位置（最大幅288 + 余白32）
	const int startX = -(288 + 32);

	// 位置とアルファ
	float curX = (float)endX;
	int alpha = 255;

	if (_controlUIState == 1)
	{
		// 位置: OutQuad
		curX = EasingOutQuad((float)_controlFadeInCnt, (float)startX, (float)endX, (float)CONTROL_FADEIN_FRAMES);

		// α: 前半は0固定、後半のみ OutQuad で 0→255
		if (_controlFadeInCnt <= CONTROL_FADEIN_FRAMES / 2)
		{
			alpha = 0;
		}
		else
		{
			const float tailCnt = (float)(_controlFadeInCnt - CONTROL_FADEIN_FRAMES / 2);
			alpha = (int)EasingOutQuad(tailCnt, 0.0f, 255.0f, (float)(CONTROL_FADEIN_FRAMES / 2));
			if (alpha < 0) alpha = 0; if (alpha > 255) alpha = 255;
		}
	}
	else if (_controlUIState == 2)
	{
		curX = (float)endX;
		alpha = 255;
	}
	else if (_controlUIState == 3)
	{
		curX = (float)endX;
		alpha = (int)EasingLinear((float)_controlFadeOutCnt, 255.0f, 0.0f, (float)CONTROL_FADEOUT_FRAMES);
		if (alpha < 0) alpha = 0; if (alpha > 255) alpha = 255;
	}

	if (alpha <= 0) return;

	// 4画像を縦に個別描画（for なし）
	const int y1 = topY + 64 * 0;
	const int y2 = topY + 64 * 1;
	const int y3 = topY + 64 * 2;
	const int y4 = topY + 64 * 3;

	if (_cgControl1 != -1) { SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha); DrawGraph((int)curX, y1, _cgControl1, TRUE); SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); }
	if (_cgControl2 != -1) { SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha); DrawGraph((int)curX, y2, _cgControl2, TRUE); SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); }
	if (_cgControl3 != -1) { SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha); DrawGraph((int)curX, y3, _cgControl3, TRUE); SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); }
	if (_cgControl4 != -1) { SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha); DrawGraph((int)curX, y4, _cgControl4, TRUE); SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0); }
}
