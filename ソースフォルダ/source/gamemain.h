#pragma once
#include "scenebase.h"
#include "gamepad.h" 
#include <cmath>

extern GamePad gPad;				// ゲームパッドの情報

void ChangeScene(SceneBase* scene);										// シーンを変更する関数
void ColorMask(int colorR, int colorG, int colorB, int colorA);			// カラーマスクを設定する関数

//指定の色にフェードアウト(カラーマスク使用, alph=255にする)
void ColorFadeOut(int colorR, int colorG, int colorB, int frames);		// 指定の色にフェードアウトする関数

//現在のカラーマスクからフェードイン(カラーマスク使用, alph=0にする)
void ColorFadeIn(int frames);											// 現在のカラーマスクからフェードインする関数

//フェードインアウトは終了したか？
//戻り値: 1 = フェード中, 0 = フェード終了(もしくは開始前)
int IsColorFade();														// フェードインアウトが終了したかを確認する関数

//現在の画面からクロスフェードアウト
void CrossFadeOut(int frames);											// クロスフェードアウトを実行する関数

//クロスフェードアウトは終了したか?
//戻り値: 1 = フェード中、 0 = フェード終了(もしくは開始前)
int IsCrossFade();														// クロスフェードアウトが終了したかを確認する関数


void GameMain();														// ゲームのメインループを実行する関数

// 既存宣言群の末尾や ColorFade 系宣言の近くに追記
void StartCircleReveal(int cx, int cy, int frames, float startR = 0.f, float endR = -1.f);
int  IsCircleReveal();              // アクティブなら1
float GetCircleRevealRadius();      // 現在半径（デバッグ等用）

// 円形スポットライトフェード中心更新用
void SetCircleRevealCenter(int sx, int sy);

// 円形フェード（閉じ：縮小）開始
void StartCircleClose(int cx, int cy, int frames, float startR = -1.f);

int GetColorMaskA();   // 追加：アルファ取得