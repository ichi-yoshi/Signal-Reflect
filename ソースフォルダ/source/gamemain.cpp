#include "DxLib.h"
#include "winmain.h"
#include "gamemain.h"
#include "scenebase.h"
#include "SceneGameTitle.h"
#include "SceneGameMain.h"
#include "SceneGameTitlelogo.h"
#include "SceneGameTeamLogo.h"
#include "SceneGameClear.h"
#include "fps.h"          // FPSのヘッダファイル

// Sceneポインタ
SceneBase* gScene;					// ポインタなのでnewするまで実体は無い

// Sceneの切り替え用
SceneBase* gNewScene;				// NULL以外がセットされていたら、シーンを切り替える

// Sceneを変更する
void ChangeScene(SceneBase* scene)
{
	gNewScene = scene;		// 次のシーンをセット
}

// カラーマスク用
int gColorMaskR = 0;	// カラーマスクの赤成分
int gColorMaskG = 0;	// カラーマスクの緑成分
int gColorMaskB = 0;	// カラーマスクの青成分
int gColorMaskA = 0;	// カラーマスクのアルファ成分

// 指定の色をカラーマスク
void ColorMask(int colorR, int colorG, int colorB, int colorA)
{
	gColorMaskR = colorR;	// 赤成分をセット
	gColorMaskG = colorG;	// 緑成分をセット
	gColorMaskB = colorB;	// 青成分をセット
	gColorMaskA = colorA;	// アルファ成分をセット
}

//フェードイン用
int gColorFadeStR;	// フェードインの開始赤
int gColorFadeStG;	// フェードインの開始緑
int gColorFadeStB;	// フェードインの開始青
int gColorFadeStA;	// フェードインの開始アルファ

// フェードアウト用
int gColorFadeEdR;	// フェードアウトの終了赤
int gColorFadeEdG;	// フェードアウトの終了緑
int gColorFadeEdB;	// フェードアウトの終了青
int gColorFadeEdA;	// フェードアウトの終了アルファ

// フェードのフレームカウント数
int gFadeFrames = 0;	// フェードのフレーム数
int gFadeCnt = 0;		// フェードのカウンタ


//指定の色にフェードアウト(カラーマスク使用, alph=255にする)
void ColorFadeOut(int colorR, int colorG, int colorB, int frames)
{
	//フェード開始値
	gColorFadeStR = gColorMaskR;	// 現在のカラーマスクの赤をセット
	gColorFadeStG = gColorMaskG;	// 現在のカラーマスクの緑をセット
	gColorFadeStB = gColorMaskB;	// 現在のカラーマスクの青をセット
	gColorFadeStA = gColorMaskA;	// 現在のカラーマスクのアルファをセット

	//フェード終了値
	gColorFadeEdR = colorR;			// フェードアウトの赤をセット
	gColorFadeEdG = colorG;			// フェードアウトの緑をセット
	gColorFadeEdB = colorB;			// フェードアウトの青をセット
	gColorFadeEdA = 255;			// フェードアウトのアルファをセット

	//フェードカウンタ
	gFadeFrames = frames;			// フェードのフレーム数をセット
	gFadeCnt = 0;					// フェードのカウンタを初期化
}

//現在のカラーマスクからフェードイン(カラーマスク使用, alph=0にする)
void ColorFadeIn(int frames)
{
	//フェード開始値
	gColorFadeStR = gColorMaskR;	// 現在のカラーマスクの赤をセット
	gColorFadeStG = gColorMaskG;	// 現在のカラーマスクの緑をセット
	gColorFadeStB = gColorMaskB;	// 現在のカラーマスクの青をセット
	gColorFadeStA = gColorMaskA;	// 現在のカラーマスクのアルファをセット

	//フェード終了値
	gColorFadeEdR = gColorMaskR;	// フェードインの赤をセット
	gColorFadeEdG = gColorMaskG;	// フェードインの緑をセット
	gColorFadeEdB = gColorMaskB;	// フェードインの青をセット
	gColorFadeEdA = 0;				// フェードインのアルファをセット

	//フェードカウンタ
	gFadeFrames = frames;			// フェードのフレーム数をセット
	gFadeCnt = 0;					// フェードのカウンタを初期化
}

//フェードインアウトは終了したか？
//戻り値: 1 = フェード中, 0 = フェード終了(もしくは開始前)
int IsColorFade()
{
	if (gFadeCnt < gFadeFrames)
	{
		return 1; // フェード中
	}
	return 0; // フェード終了
}

//クロスフェード用
int gCgCrossFade = -1;			// 画像を取り込んだ画像の初期化
int gCrossFadeA = 0;			// クロスフェードのアルファ値
int gCrossFadeFrames = 0;		// クロスフェードのフレーム数
int gCrossFadeCnt = 0;			// クロスフェードのカウント

//クロスフェード用画像の削除
void DeleteCrossFadeCg()
{
	if (gCgCrossFade != -1)
	{
		//画像を削除
		DeleteGraph(gCgCrossFade);		// 取り込んだ画像を削除
		gCgCrossFade = -1;				// 画像ハンドルを初期化
	}
}

//現在の画面からクロスフェードアウト
void CrossFadeOut(int frames)
{
	DeleteCrossFadeCg();		// クロスフェード用画像の削除

	//画像サイズと同じスクリーンの作成
	gCgCrossFade = MakeGraph(SCREEN_W, SCREEN_H);	// 画面サイズのグラフィックハンドルを作成

	//画面に表示されている画像の取り込み
	GetDrawScreenGraph(0, 0, SCREEN_W, SCREEN_H, gCgCrossFade);		// 画面の内容をグラフィックハンドルに取り込む

	//フェードカウンタ
	gCrossFadeFrames = frames;		// クロスフェードのフレーム数をセット
	gCrossFadeCnt = 0;				// クロスフェードのカウンタを初期化
}

//クロスフェードアウトは終了したか?
//戻り値: 1 = フェード中、 0 = フェード終了(もしくは開始前)
int IsCrossFade()
{
	if (gCrossFadeCnt < gCrossFadeFrames)
	{
		return 1;		// クロスフェード中
	}
	return 0;		// クロスフェード終了
}

// アプリの初期化
// 起動時に1回だけ実行される
void AppInit()
{
	gNewScene = NULL;					// 次のシーンを初期化する
	gScene = new SceneGameTitlelogo(0);		// Sceneの実体を作る
	//gScene = new SceneGameSelect();	// Sceneの実体を作る
	//gScene = new SceneGameMenu();		// Sceneの実体を作る

	ColorMask(0, 0, 0, 255);	// カラーマスクの初期化
}

static int   gCircleFadeActive = 0;
static int   gCircleFadeFrames = 0;
static int   gCircleFadeCnt = 0;
static int   gCircleFadeCenterX = 0;
static int   gCircleFadeCenterY = 0;
static float gCircleFadeStartR = 0.f;
static float gCircleFadeEndR = 0.f; // -1 なら自動最大
static int   gCircleFadeType = 0;   // 0:拡大(開く) 1:縮小(閉じる 将来用)

// StartCircleReveal 内で開き開始時は必ずマスクを透明化（外側はリングで黒を描く）
void StartCircleReveal(int cx, int cy, int frames, float startR, float endR)
{
	ColorMask(0, 0, 0, 0); // 追加：開き開始時は透明に戻す

	gCircleFadeActive = 1;
	gCircleFadeFrames = frames;
	gCircleFadeCnt = 0;
	gCircleFadeCenterX = cx;
	gCircleFadeCenterY = cy;
	gCircleFadeStartR = startR;

	if(endR < 0.f)
	{
		float diag = std::sqrt((float)SCREEN_W * SCREEN_W + (float)SCREEN_H * SCREEN_H);
		gCircleFadeEndR = diag * 1.1f;
	}
	else 
	{
		gCircleFadeEndR = endR;
	}
	gCircleFadeType = 0; // 開き
}

int IsCircleReveal()
{
	return gCircleFadeActive;
}

static float GetBaseSmooth(float t)
{
	// 従来利用していた簡易スムーズステップ
	return t * t * (3.f - 2.f * t);
}

// 円形フェード半径取得（強調版：半径96付近で長く減速）
float GetCircleRevealRadius()
{
	if(!gCircleFadeActive) return gCircleFadeEndR;

	float tNorm = (float)gCircleFadeCnt / (float)gCircleFadeFrames;
	if(tNorm < 0.f) tNorm = 0.f; else if(tNorm > 1.f) tNorm = 1.f;

	const float startR = gCircleFadeStartR;
	const float endR = gCircleFadeEndR;      // 閉じは 0 を想定
	float diff = (endR > startR) ? (endR - startR) : (startR - endR);
	if(diff <= 0.0001f) return endR;

	// 開き(拡大)は従来どおり
	if(gCircleFadeType == 0)
	{
		float ease = tNorm * tNorm * (3.f - 2.f * tNorm);
		return startR + (endR - startR) * ease;
	}

	// ===== ここから閉じ(縮小) =====

	// 区間設定
	const float TARGET_B_HIGH = 250.0f;   // B 区間上端
	const float TARGET_B_LOW = 200.0f;   // B 区間下端
	const int   SLOW_B_FRAMES = 30;       // B 固定フレーム
	const float MIN_C_RATIO = 0.45f;    // C 区間最低比率 (全体に対する) 速すぎ防止

	int totalFrames = gCircleFadeFrames;
	if(totalFrames < SLOW_B_FRAMES + 2)
	{
		// 全体が短すぎる場合は単純スムーズ
		float e = tNorm * tNorm * (3.f - 2.f * tNorm);
		return startR + (endR - startR) * e;
	}

	float curStart = startR;

	// 実効 B 区間上端(開始半径が 200 未満ならそこから)
	float bHigh = (curStart > TARGET_B_HIGH) ? TARGET_B_HIGH : curStart;
	float bLow = TARGET_B_LOW;

	// B 区間が成立しない (開始が 150 未満等) → 全体をスムーズでゆっくり
	if(bHigh <= bLow + 0.5f)
	{
		// さらに「速い」と感じるなら二重スムーズに
		float u = tNorm;
		float s = u * u * (3.f - 2.f * u);
		s = s * s * (3.f - 2.f * s); // 二重
		return startR + (endR - startR) * s;
	}

	// スパン計算
	float spanA = (curStart > bHigh) ? (curStart - bHigh) : 0.f;     // A: start -> 200
	float spanB = (bHigh - bLow);                                    // B: 200 -> 150
	float spanC = (bLow > endR) ? (bLow - endR) : 0.f;              // C: 150 -> 0

	// B フレーム確定
	int framesB = SLOW_B_FRAMES;
	if(framesB > totalFrames - 2) framesB = totalFrames - 2;
	if(framesB < 1) framesB = 1;

	// 残りフレーム( A + C )
	int remain = totalFrames - framesB;

	// C 区間最低フレーム確保
	int minCFrames = (int)(totalFrames * MIN_C_RATIO + 0.5f);
	if(minCFrames > remain) minCFrames = remain; // 安全
	if(minCFrames < 1) minCFrames = 1;

	// A / C 配分（スパン比）ただし C は最低 minCFrames を確保
	int framesA = 0;
	int framesC = 0;

	if(spanA + spanC <= 0.0001f)
	{
		// A/C 実質ゼロ : ほぼ B
		framesA = 0;
		framesC = remain;
	}
	else
	{
		// 一旦スパン比で割り当て
		float ratioA = (spanA > 0.f) ? (spanA / (spanA + spanC)) : 0.f;
		framesA = (int)(remain * ratioA + 0.5f);
		framesC = remain - framesA;

		// C が最低値を下回るなら調整
		if(framesC < minCFrames)
		{
			int deficit = minCFrames - framesC;
			framesC = minCFrames;
			framesA -= deficit;
			if(framesA < 0) framesA = 0;
		}
	}

	// 念のため C が 1 以下なら B 短縮再調整 (極端ケース)
	if(framesC < 1 && totalFrames > 3)
	{
		framesC = 1;
		if(framesB > 5) { framesB--; } // ちょっとだけ削って確保
	}

	// 累積終端
	int endA = framesA;
	int endB = framesA + framesB;

	int cnt = gCircleFadeCnt;
	if(cnt > totalFrames) cnt = totalFrames;

	float radius = curStart;

	if(cnt <= endA && framesA > 0)
	{
		// A 区間 (start -> bHigh) 初期縮小: 緩め (EaseOutQuad)
		float u = (float)cnt / (float)framesA;
		if(u < 0.f) u = 0.f; else if(u > 1.f) u = 1.f;
		float easeOut = 1.f - (1.f - u) * (1.f - u);
		radius = curStart - spanA * easeOut;
	}
	else if(cnt <= endB)
	{
		// B 区間 (bHigh -> bLow) 30F 固定 slow (smoothstep)
		int cB = cnt - endA;
		int fB = (framesB > 0) ? framesB : 1;
		float u = (float)cB / (float)fB;
		if(u < 0.f) u = 0.f; else if(u > 1.f) u = 1.f;
		float s = u * u * (3.f - 2.f * u);
		radius = bHigh - spanB * s;
	}
	else
	{
		// C 区間 (bLow -> endR) 長め：超ねばり → 徐々加速 (複合イージング)
		int cC = cnt - endB;
		int fC = (framesC > 0) ? framesC : 1;
		if(cC > fC) cC = fC;
		float u = (float)cC / (float)fC;
		if(u < 0.f) u = 0.f; else if(u > 1.f) u = 1.f;

		// 複合: まず少し圧縮
		float u1 = u * u;                       // emphasize near-zero
		float smooth = u1 * u1 * (3.f - 2.f * u1);    // smoothstep(u1)
		float slow = smooth * smooth;           // さらに粘る (u^8 相当寄り)
		// slow をそのまま使用 (必要なら (smooth + slow)*0.5 など混合可)
		radius = bLow - spanC * slow;
	}

	if(radius < endR) radius = endR;
	return radius;
}

// 外側マスク描画

static void DrawCircleRevealMask()
{
	if(!gCircleFadeActive) return;

	float radius = GetCircleRevealRadius();
	if(gCircleFadeCnt < gCircleFadeFrames) gCircleFadeCnt++;

	// 完了処理
	if(gCircleFadeCnt >= gCircleFadeFrames)
	{
		if(gCircleFadeType == 1)
		{
			// 縮小(閉じ)完了 → 直ちにこのフレームも真っ黒で上書きして透け防止
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
			DrawBox(0, 0, SCREEN_W, SCREEN_H, GetColor(0, 0, 0), TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

			ColorMask(0, 0, 0, 255); // 次フレーム以降のマスク保持
		}
		gCircleFadeActive = 0;
		return;
	}

	const int SEG = 72;
	float bigR = std::sqrt((float)SCREEN_W * SCREEN_W + (float)SCREEN_H * SCREEN_H) * 1.3f;
	const float PI_F = 3.14159265f;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	for(int i = 0; i < SEG; i++)
	{
		float a0 = (2.0f * PI_F / SEG) * i;
		float a1 = (2.0f * PI_F / SEG) * (i + 1);
		float ix0 = gCircleFadeCenterX + std::cos(a0) * radius;
		float iy0 = gCircleFadeCenterY + std::sin(a0) * radius;
		float ix1 = gCircleFadeCenterX + std::cos(a1) * radius;
		float iy1 = gCircleFadeCenterY + std::sin(a1) * radius;
		float ox0 = gCircleFadeCenterX + std::cos(a0) * bigR;
		float oy0 = gCircleFadeCenterY + std::sin(a0) * bigR;
		float ox1 = gCircleFadeCenterX + std::cos(a1) * bigR;
		float oy1 = gCircleFadeCenterY + std::sin(a1) * bigR;
		DrawTriangle((int)ix0, (int)iy0, (int)ix1, (int)iy1, (int)ox0, (int)oy0, GetColor(0, 0, 0), TRUE);
		DrawTriangle((int)ox0, (int)oy0, (int)ix1, (int)iy1, (int)ox1, (int)oy1, GetColor(0, 0, 0), TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

// 既存の円形フェード用 static 変数群の下あたりに追加
static int gCircleFadeCenterDirty = 0; // 外部から今フレーム更新があったか

void SetCircleRevealCenter(int sx, int sy)
{
	gCircleFadeCenterX = sx;
	gCircleFadeCenterY = sy;
	gCircleFadeCenterDirty = 1;
}

void StartCircleClose(int cx, int cy, int frames, float startR)
{
	if(frames <= 0) frames = 1;
	gCircleFadeActive = 1;
	gCircleFadeFrames = frames;
	gCircleFadeCnt = 0;
	gCircleFadeCenterX = cx;
	gCircleFadeCenterY = cy;

	// 開始半径（未指定なら画面対角で自動）
	float diag = std::sqrt((float)SCREEN_W * SCREEN_W + (float)SCREEN_H * SCREEN_H);
	if(startR < 0.f) gCircleFadeStartR = diag * 1.1f;
	else              gCircleFadeStartR = startR;

	gCircleFadeEndR = 0.0f;      // 最終的に 0 へ（完全に閉じる）
	gCircleFadeType = 1;         // 1 = 縮小
}

// どこでも良いが ColorMask 関連の下あたりに追加
int GetColorMaskA()
{
	return gColorMaskA;
}


// アプリの解放
// 終了時に1回だけ実行される
void AppRelease()
{
	DeleteCrossFadeCg();	// クロスフェード用画像の削除
	delete gScene;	// Sceneを削除する
}

// フレーム処理：入力
void FrameInput()
{
	gPad.Input();	// ゲームパッドの入力を更新

	// Sceneの入力呼び出し
	gScene->Input();	// 現在のSceneの入力を呼び出す
}

// フレーム処理：計算
void FrameProcess()
{
	// Sceneの計算呼び出し
	gScene->Process();		// 現在のSceneの計算を呼び出す

	//クロスフェード画像のフェードアウト
	if (IsCrossFade() != 0)
	{
		gCrossFadeCnt++;																															// クロスフェードのカウンタを進める
		gCrossFadeA = static_cast<int>(EasingLinear(static_cast<float>(gCrossFadeCnt), 255.0f, 0.0f, static_cast<float>(gCrossFadeFrames)));		// アルファの補間
	}

	//カラーマスクのフェードインアウト
	if (IsColorFade() != 0)
	{
		gFadeCnt++; // フェードのカウンタを進める
		gColorMaskR = static_cast<int>(EasingLinear(static_cast<float>(gFadeCnt), static_cast<float>(gColorFadeStR), static_cast<float>(gColorFadeEdR), static_cast<float>(gFadeFrames))); // 赤の補間
		gColorMaskG = static_cast<int>(EasingLinear(static_cast<float>(gFadeCnt), static_cast<float>(gColorFadeStG), static_cast<float>(gColorFadeEdG), static_cast<float>(gFadeFrames))); // 緑の補間
		gColorMaskB = static_cast<int>(EasingLinear(static_cast<float>(gFadeCnt), static_cast<float>(gColorFadeStB), static_cast<float>(gColorFadeEdB), static_cast<float>(gFadeFrames))); // 青の補間
		gColorMaskA = static_cast<int>(EasingLinear(static_cast<float>(gFadeCnt), static_cast<float>(gColorFadeStA), static_cast<float>(gColorFadeEdA), static_cast<float>(gFadeFrames))); // アルファの補間
	}

	// FPSの更新
	fps_wait();	// FPSの待機処理
}

// フレーム処理：描画
void FrameDraw()
{

	ClearDrawScreen();	// 画面を初期化する

	// Sceneの描画呼び出し
	gScene->Draw();

	//クロスフェード画像の上乗せ
	if (gCrossFadeA > 0 && gCgCrossFade != -1)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, gCrossFadeA);		// 半透明モードに設定
		DrawGraph(0, 0, gCgCrossFade, FALSE);					// クロスフェード画像を描画
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);				// ブレンドモードを元に戻す
	}

	// カラーマスク
	if (gColorMaskA > 0)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, gColorMaskA);											//半透明モード
		DrawBox(0, 0, SCREEN_W, SCREEN_H, GetColor(gColorMaskR, gColorMaskB, gColorMaskG), TRUE);	// 画面全体にカラーマスクを描画
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, gColorMaskA);										// ブレンドモードを元に戻す
	}

	// 円形フェード（開き）
	if(IsCircleReveal())
	{
		DrawCircleRevealMask();
	}

	ScreenFlip();	// 裏画面の内容を表画面に反映させる
}


void GameMain()
{
	AppInit();	// 初期化

	// 1フレームループを組む ----------------------------------------------------------
	while (ProcessMessage() == 0)		// プログラムが終了するまでループ
	{
		// シーンを切り替えるか？
		if (gNewScene != NULL)
		{
			delete gScene;		// 今のシーンを削除する
			gScene = gNewScene;	// 受け取ったシーンをポインタセット
			gNewScene = NULL;	// 次のシーンを初期化する
		}

		FrameInput();	// 入力
		FrameProcess();	// 計算
		FrameDraw();	// 描画
	}

	AppRelease();	// 解放
}
