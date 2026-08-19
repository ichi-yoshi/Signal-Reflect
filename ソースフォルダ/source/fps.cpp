/*********************************************************************/
// * \file   fps.cpp
// * \brief  fps制御
// *
// * \author 倉島 大輔
// * \date   2025/8/22
 /*********************************************************************/

#include <DxLib.h>
#include "fps.h"

// フレームレートを60に固定する
// 参考サイト: 
// https://dixq.net/rp/43.html
// https://dixq.net/forum/viewtopic.php?t=4295 

//fps
constexpr int FRAME = 60;//fps固定を60フレームにする

//fpsのカウンタ、60フレームに1回基準となる時刻を記録する
int fps_count;		//現在のカウント
int count_0;		//カウント0

//平均を計算するため60回の1周時間を記録
int f[FRAME];

//平均fps
double ave;

//FLAME fps になるようにfpsを計算・制御
void fps_wait()
{
	int term, i, gnt;
	static int t = 0;

	if (fps_count == 0)		//60フレームの1回目なら
	{
		if (t == 0) //さらに最初なら待たない
		{
			term = 0;
		}
		else		//前回記録した時間を元に計算
		{
			term = count_0 + 1000 - GetNowCount();		//計算したもの
		}
	}
	else		//待つべき時間＝現在あるべき時刻-現在の時刻
	{
		term = (int)(count_0 + fps_count * (1000.0f / FRAME)) - GetNowCount();		//待つべき時間
	}

	if (term > 0)			//待つべき時間だけ待つ
	{
		Sleep(term);		//待つべき時間
	}

	gnt = GetNowCount();	//現在の時刻

	if (fps_count == 0)		//60フレームに1度基準を作る
	{
		count_0 = gnt;		//現在の時刻を導入
	}

	f[fps_count] = gnt - t;		//1周した時間を記録
	t = gnt;					//現在の時刻

	//平均計算
	if (fps_count == FRAME - 1)
	{
		ave = 0;				//平均fpsを0に

		//60フレーム分の処理時間の合計を求める
		for (i = 0; i < FRAME; i++)
		{
			ave += f[i];				//平均フレーム時間の計算
		}

		ave /= FRAME;					//1フレームあたりの平均処理時間
	}

	fps_count = (++fps_count) % FRAME;	//フレームカウントを0～59の範囲にする
}

//x,yの良い地にfpsを表示(デバック用)
void draw_fps(int x, int y)
{
	if (ave != 0) //平均fpsが0でない場合
	{
		//平均fpsを計算して表示
		DrawFormatString(x, y, GetColor(rand() % 255, rand() % 255, rand() % 255), "FPS: %.2f", 1000.0f / ave);
	}
}