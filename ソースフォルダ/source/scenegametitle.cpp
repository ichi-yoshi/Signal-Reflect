#include "DxLib.h"
#include "winmain.h"
#include "gamemain.h"          // EasingInOutSine, ColorFadeOut/ColorFadeIn/IsColorFade
#include "SceneGameTitle.h"
#include "SceneGameMain.h"
#include "utf8sjis.h"
#include "fps.h"
#include "GameRecorder.h"

extern SceneGameMain* gSceneGameMain;
extern GameRecorder gGameRecorder;
extern Music* gMusic;

SceneGameTitle::SceneGameTitle(int titleCallType)
{
	_cgBg = LoadGraph("res/Title/title_01.png");
	_titleCallType = titleCallType;

	// SE 初期化
	for (int i = 0; i < _SE_TITLE_ALL_; i++) _se[i] = -1;
	_se[SE_TITLE_BGM] = LoadSoundMem("res/music/title_bgm.mp3");
	if (_se[SE_TITLE_BGM] != -1)
	{
		PlaySoundMem(_se[SE_TITLE_BGM], DX_PLAYTYPE_LOOP);
	}

	// ボタン用 SE 読み込み
	_seSelect = LoadSoundMem("res/music/se_title_cursor.mp3");
	_seDecide = LoadSoundMem("res/music/se_title_decide.mp3");

	LoadButtonResources();

	// タイトルコールSEのロードとフラグ初期化
	if (_titleCallType == 1)
	{
		_seTitleCall = LoadSoundMem("res/music/titlecall_sister_voice.wav");
	}
	else
	{
		_seTitleCall = LoadSoundMem("res/music/titlecall_mainC_voice.wav");
	}
	_playedTitleCall = false;

	_step = 0;
	_select = 0;

	_blinkCnt = 0;
	_blinkMax = 30;
	_blinkDir = true;

	// 決定時フラッシュの初期値（調整: 速め）
	_isDeciding = false;
	_decideFlashTimer = 0;
	_decideFlashFrame = 3;   // 1状態あたりのフレーム（小さくすると速い） ← 以前は 6
	_decideFlashCount = 0;
	_decideFlashTotal = 8;   // トグル回数（8なら明/暗を4回繰り返す）
	_decideShowBright = false;
	_decideFadeFrames = 30;  // フェードアウト時間（フレーム数）
	_decideFading = false;   // フェード中も点滅を続けるフラグ

	_btnBaseX = 660;
	_btnBaseY = 700;
	_btnPitchY = 100;

	ColorFadeIn(30);
}

SceneGameTitle::~SceneGameTitle()
{
	if (_cgBg != -1) DeleteGraph(_cgBg);

	for (int i = 0; i < _SE_TITLE_ALL_; i++)
	{
		if (_se[i] != -1)
		{
			StopSoundMem(_se[i]);
			DeleteSoundMem(_se[i]);
		}
	}
	ReleaseButtonResources();

	// 個別 SE 解放
	if (_seSelect != -1) DeleteSoundMem(_seSelect);
	if (_seDecide != -1) DeleteSoundMem(_seDecide);
	// タイトルコールSEの解放
	if (_seTitleCall != -1) DeleteSoundMem(_seTitleCall);
}

void SceneGameTitle::LoadButtonResources()
{
	// 0: START
	_cgBtnNormal[0] = LoadGraph("res/Title_UI/Start/UI_Game Start_01.png");
	_cgBtnSelected[0] = LoadGraph("res/Title_UI/Start/UI_Game Start_02.png");

	// 1: CHALLENGE（新規）
	_cgBtnNormal[1] = LoadGraph("res/Title_UI/Challenge/UI_Challenge_01.png");
	_cgBtnSelected[1] = LoadGraph("res/Title_UI/Challenge/UI_Challenge_02.png");

	// 2: EXIT（従来の画像）
	_cgBtnNormal[2] = LoadGraph("res/Title_UI/Exit/UI_Exit_01.png");
	_cgBtnSelected[2] = LoadGraph("res/Title_UI/Exit/UI_Exit_02.png");
}

void SceneGameTitle::ReleaseButtonResources()
{
	for (int i = 0; i < 3; i++)
	{
		if (_cgBtnNormal[i] != -1) DeleteGraph(_cgBtnNormal[i]);
		if (_cgBtnSelected[i] != -1) DeleteGraph(_cgBtnSelected[i]);
		_cgBtnNormal[i] = _cgBtnSelected[i] = -1;
	}
}

void SceneGameTitle::Input()
{
	// 今回は未使用
}

void SceneGameTitle::UpdateBlink()
{
	if (_step != 2) return;
	_blinkCnt++;
	if (_blinkCnt >= _blinkMax)
	{
		_blinkCnt = 0;
		_blinkDir = !_blinkDir;
	}
}

int SceneGameTitle::GetBlinkAlpha() const
{
	float t = (float)_blinkCnt;
	float dur = (float)_blinkMax;
	float a = EasingInOutSine(t, 0.0f, 255.0f, dur);
	if (!_blinkDir) a = 255.0f - a;
	int alpha = (int)a;
	if (alpha < 0) alpha = 0;
	if (alpha > 255) alpha = 255;
	return alpha;
}

void SceneGameTitle::Process()
{
	fps_wait();

	UpdateBlink();

	switch (_step)
	{
	case 0:        // フェード開始直後 → フェード監視へ
		_step = 1;
		gGameRecorder.Reset();
		break;
	case 1:        // フェード中
		if (IsColorFade() == 0)
		{
			_step = 2; // メニュー選択へ
		}
		break;
	case 2:        // 選択
	{
		if (!_playedTitleCall)
		{
			if (_seTitleCall != -1) PlaySoundMem(_seTitleCall, DX_PLAYTYPE_BACK);
			_playedTitleCall = true;
		}

		bool moved = false;

		if ((gPad._trg & PAD_INPUT_UP) && _select > 0)
		{
			_select--;
			moved = true;
		}

		// 3項目対応（0,1,2）
		if ((gPad._trg & PAD_INPUT_DOWN) && _select < 2)
		{
			_select++;
			moved = true;
		}

		if (moved)
		{
			// 点滅リセット
			_blinkCnt = 0;
			_blinkDir = true;
			// 再生 (ロード失敗時は -1 なので何も起きない)
			if (_seSelect != -1) PlaySoundMem(_seSelect, DX_PLAYTYPE_BACK);
		}

		// 決定入力：フラッシュを開始してフェードアウトへ移行
		if (gPad._trg & PAD_INPUT_2)
		{
			// 決定 SE
			if (_seDecide != -1) PlaySoundMem(_seDecide, DX_PLAYTYPE_BACK);

			// フラッシュ準備
			_isDeciding = true;
			_decideFlashTimer = 0;
			_decideFlashCount = 0;
			_decideShowBright = true; // 最初に明を見せる
			_decideFading = false;
			// ステップを決定フェーズへ移行
			_step = 3;
		}
	}
	break;
	case 3:        // 決定フェーズ: フラッシュ中→フェードアウト（フェード中も点滅継続）→シーン切替待ち
	{
		// フラッシュ／フェード中の点滅制御
		if (_isDeciding || _decideFading)
		{
			_decideFlashTimer++;
			if (_decideFlashTimer >= _decideFlashFrame)
			{
				_decideFlashTimer = 0;
				_decideFlashCount++;
				_decideShowBright = !_decideShowBright;
			}
		}

		// 初期トグル回数に達したらフェード開始（ただ一度）
		if (_isDeciding && _decideFlashCount >= _decideFlashTotal)
		{
			_isDeciding = false;      // 初期トグル終了
			_decideFlashTimer = 0;    // タイマーリセット（フェード中も点滅継続する）
			// フェードアウト（黒）開始。完了したら下のブロックでシーン切替する
			_decideFading = true;
			ColorFadeOut(0, 0, 0, _decideFadeFrames);
		}

		// フェード完了待ち → シーン切替
		if (_decideFading)
		{
			if (IsColorFade() == 0)
			{
				// フェード完了したら決定処理を行う
				if (_select == 0)
				{
					// START
					SceneBase* scene = new SceneGameMain(0, 0, 0, 1);
					ChangeScene(scene);
				}
				else if (_select == 1)
				{
					// CHALLENGE（旧 EXIT の挙動を移設）
					SceneBase* scene = new SceneGameMain(0, 0, 0, 11);
					ChangeScene(scene);
				}
				else // _select == 2
				{
					// EXIT（元のゲーム終了処理）
					// 必要に応じて終了前の後処理を追加
					DxLib_End();
					exit(0);
				}
			}
		}
	}
	break;
	default:
		break;
	}
}

void SceneGameTitle::DrawButton(int index, int x, int y)
{
	const int hN = _cgBtnNormal[index];    // 暗い（通常）画像
	const int hS = _cgBtnSelected[index];  // 明るい（選択）画像

	// 非選択は通常画像のみ（選択中でなければ即return）
	if (index != _select)
	{
		if (hN != -1) DrawGraph(x, y, hN, TRUE);
		return;
	}

	// 選択で、かつ「決定フラッシュ中」または「決定フェード中」は瞬間的に明/暗を完全切替して描画する
	if (_step == 3 && (_isDeciding || _decideFading) && index == _select)
	{
		if (_decideShowBright)
		{
			int handle = (hS != -1) ? hS : hN;
			if (handle != -1) DrawGraph(x, y, handle, TRUE);
		}
		else
		{
			if (hN != -1) DrawGraph(x, y, hN, TRUE);
		}
		return;
	}

	// 通常の選択点滅はイージングでクロスフェード（明 -> 暗）
	int alpha = GetBlinkAlpha();

	// 明画像（選択用）を (255 - alpha) で描画（存在しなければ通常画像を代替）
	int brightHandle = (hS != -1) ? hS : hN;
	if (brightHandle != -1)
	{
		int aBright = 255 - alpha;
		if (aBright >= 255)
		{
			// 完全表示
			DrawGraph(x, y, brightHandle, TRUE);
		}
		else if (aBright > 0)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, aBright);
			DrawGraph(x, y, brightHandle, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}

	// 暗画像（通常）を alpha で上からフェードイン
	if (hN != -1)
	{
		if (alpha >= 255)
		{
			// 完全表示
			DrawGraph(x, y, hN, TRUE);
		}
		else if (alpha > 0)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
			DrawGraph(x, y, hN, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}
}

void SceneGameTitle::Draw()
{
	DrawGraph(0, 0, _cgBg, FALSE);

	for (int i = 0; i < 3; i++)
	{
		DrawButton(i, _btnBaseX, _btnBaseY + i * _btnPitchY);
	}

	//draw_fps(0, 0);
}