#include "DxLib.h" // DXライブラリのヘッダファイル
#include "winmain.h"
#include "gamemain.h"
#include "scenegametitlelogo.h"
#include "scenegameteamlogo.h"

SceneGameTitlelogo::SceneGameTitlelogo(int titleCallType)
{
	_cgBg = LoadGraph("res/title/logo.png");		// ロゴの背景画像の読み込み
	_step = 0;		// 初期化ステップの初期化
	//黒からフェードインする
	ColorMask(0, 0, 0, 255);		// カラーマスクの設定
	_titleCallType = titleCallType; // 追加
}

SceneGameTitlelogo::~SceneGameTitlelogo()
{
	DeleteGraph(_cgBg);		// 背景画像の解放
}

void SceneGameTitlelogo::Input()
{
	//何もしない
}

void SceneGameTitlelogo::Process()
{
	// ステップごとの処理
	switch (_step)
	{
	case 0:
	{
		//フェードイン開始
		ColorFadeIn(30);	// 60フレームでフェードイン
		_step++;			// ステップを進める
	}
	break;
	case 1:
	{
		//フェードイン中
		if (IsColorFade() == 0)
		{
			//フェードイン終了
			_step++;		// ステップを進める
			_stepcnt = 0;	// ステップカウンタを初期化
		}
	}
	break;
	case 2:
	{
		//通常処理
		_stepcnt++;			// ステップカウンタを進める
		if (_stepcnt > 60)	// 60フレーム経過したら
		{
			//フェードアウト開始
			ColorFadeOut(0, 0, 0, 30);		// 60フレームでフェードアウト
			_step++;						// ステップを進める
		}
	}
	break;
	case 3:
	{
		if (IsColorFade() == 0)
		{
			//フェードアウト終了
			SceneBase* scene = new SceneGameTeamlogo(_titleCallType);
			ChangeScene(scene);					// シーンを変更
		}
	}
	break;
	}
}

// 描画処理
void SceneGameTitlelogo::Draw()
{
	DrawGraph(0, 0, _cgBg, FALSE); // 背景画像を描画
}