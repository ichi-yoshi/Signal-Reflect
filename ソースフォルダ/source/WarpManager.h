#pragma once
#include "DxLib.h"
#include "MapData.h"
#include "Camera.h"
#include "music.h"
#include "effect.h"
#include <cfloat>

class WarpManager
{
public:
    // ワープ関連の構造体
    struct WarpInfo
    {
        // ワープ一時停止用
        bool _warpPauseActive;      // ワープ一時停止中かどうか
        int _warpPauseFrame;        // 一時停止の残りフレーム数
        int _warpTargetX;           // ワープ先のX座標
        int _warpTargetY;           // ワープ先のY座標
        int _warpTileSize;          // タイルサイズ
		bool _warpExitPauseNeeded;  // ワープ出口での一時停止が必要かどうか

        // カメラワープ移動用
        bool _warpCameraMoving;     // カメラがワープ線上を移動中かのフラグ
        int _warpCameraMoveFrame;   // カメラ移動のフレーム数
        int _warpCameraMoveMaxFrame; // カメラ移動の最大フレーム数
        VECTOR _warpCameraStartPos; // カメラ移動開始位置
        VECTOR _warpCameraEndPos;   // カメラ移動終了位置
        VECTOR _warpCameraCurrentPos; // カメラの現在位置
    };
    WarpInfo _warpInfo;

    WarpManager();
    ~WarpManager();

    // 初期化
    void Initialize();

    // ワープ処理の更新
    void Process();

	// ワープ処理
    void WarpToOtherPoint(int srcChipX, int srcChipY, int searchChipType, int dstChipType, int tileSize);
	void IsWarpActive();// ワープアクティブチェック
	void WarpCamMove(); // カメラワープ移動処理
   
    // ワープポイント点線描画用の構造体を追加
    struct WarpLineInfo
    {
        VECTOR startPos;   // 入口の座標
        VECTOR endPos;     // 出口の座標
        bool isActive;     // 描画するかどうか
        int chipType1;     // 入口のチップタイプ
        int chipType2;     // 出口のチップタイプ
        int blinkTimer;    // 点滅タイマー
        float dashLength;  // 破線の長さ
        float dashGap;     // 破線の間隔
    };


    std::vector<WarpLineInfo> _warpLines;  // ワープポイント間の点線情報
    int _warpBlinkTimer;                   // ワープ点線の点滅タイマー
    float _warpBlinkCycle;                 // ワープ点線の点滅周期

    void UpdateWarpLines();                // ワープポイント間の線を更新
    void DrawWarpLines(MATRIX mView);      // ワープポイント間の点線を描画
    
};
