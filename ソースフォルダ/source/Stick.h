#pragma once
#include <vector>
#include <cmath> // atan2, cos, sin用
#include <algorithm> 
#include <DxLib.h>
#include "Camera.h"

//// 前方宣言
//class SceneGameMain;

class Stick
{
public:
	Stick();
	~Stick();

	void DrawStickLine(MATRIX mView);	//	 スティックラインの描画
	void CalcReflectPredictionLine(std::vector<VECTOR>& outPoints, int maxRefCount);// 反射予測線の計算
};

