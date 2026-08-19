#include "scenegameteamlogo.h"
#include "DxLib.h" // DXライブラリのヘッダファイル
#include "winmain.h"
#include "gamemain.h"
#include "scenegametitle.h"

SceneGameTeamlogo::SceneGameTeamlogo(int titleCallType)
{
	_cgBg = LoadGraph("res/logo/teamlogo.png");		// ロゴの背景画像の読み込み
	_step = 0;		// 初期化ステップの初期化
	_titleCallType = titleCallType; // 追加
}

SceneGameTeamlogo::~SceneGameTeamlogo()
{
	DeleteGraph(_cgBg);		// 背景画像の解放
}

void SceneGameTeamlogo::Input()
{
	//何もしない
}

void SceneGameTeamlogo::Process()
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
// 例: シーン遷移部分
			SceneBase* scene = new SceneGameTitle(_titleCallType);
			ChangeScene(scene);			// シーンを変更
		}
	}
	break;
	}
}

// 描画処理
void SceneGameTeamlogo::Draw()
{
	DrawGraph(0, 0, _cgBg, TRUE); // 背景画像を描画
}