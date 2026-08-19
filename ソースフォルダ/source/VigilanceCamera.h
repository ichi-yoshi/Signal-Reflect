#pragma once
#include "DxLib.h"
#include "mymath.h"
#include <vector>

// 前方宣言
class MapData;
class SceneGameMain;

// 視野情報構造体
struct VisionInfo
{
    bool isActive;           // 視野がアクティブかどうか
    VECTOR origin;           // 視野の原点
    float angleRad;          // 視野の中心角度（ラジアン）
    float halfAngleRad;      // 視野の半角度
    float range;             // 視野の距離
    int detectFrame;         // プレイヤー検知フレーム数
    bool playerDetected;     // プレイヤー検知フラグ
    int VigilanceFlame;      // 警戒フレーム数
    int Vigilance;           // 警戒度<100

    // スイングパラメータ
    int swingTimer;          // スイングのタイマー
    int swingDirection;      // スイング方向（1 or -1）
    float baseAngleRad;      // 基本角度（スイングの中心）
    float swingAmplitude;    // スイングの振幅

    // クールタイム関連
    int cooldownTime;        // クールタイムの残り時間
    bool isCooldown;         // クールタイム中かどうか
    int cooldownMaxTime;     // クールタイムの最大時間
};

class VigilanceCamera
{
public:
    VigilanceCamera();
    ~VigilanceCamera();

    // 初期化
    void Initialize();

    // 視野の作成
    void CreateVisionFieldsFromTiles(int chip_no, float angleRad, float halfAngleRad, float range);

    // プレイヤー検知処理
    void CheckVisionDetection(int chip_no);

    // 処理更新
    void Process();

    // 描画
    void Draw(MATRIX mView);

    // 警戒度ゲージの描画
    void DrawVigilanceGauge();

    // 監視カメラアイコンの描画
    void DrawCameraIcons(MATRIX mView);

    // 警戒度の取得・設定
    int GetGlobalVigilance() const { return _globalVigilance; }
    void SetGlobalVigilance(int vigilance) { _globalVigilance = vigilance; }
    void AddGlobalVigilance(int amount);

    // MapDataとSceneGameMainの参照を設定
    void SetMapData(MapData* mapData) { _mapData = mapData; }
    void SetSceneGameMain(SceneGameMain* sceneGameMain) { _sceneGameMain = sceneGameMain; }

    // 点滅パラメータの設定
    void SetBlinkParameters(int timer, float cycle, float minAlpha, float maxAlpha, bool isBlinking);
    void DrawVigilanceScreenEdge();
    //void DrawEnemyFOV(int centerX, int centerY, int arrow, float fovAngle, float fovLength, int color);
    bool IsInEnemyFOV(int centerX, int centerY, int arrow, float fovAngle, float fovLength, int targetX, int targetY);
    bool CheckLineOfSight(int startX, int startY, int endX, int endY);

    void Reset();  // ステージ更新時のリセット関数
public:
    // 視野情報配列
    std::vector<VisionInfo> _visions;

    // 画像ハンドル
    int _cgVigilanceGauge[11];      // 警戒度ゲージ画像
    int _cgVigilanceNum[10];        // 警戒度数字画像
    int _cgVigilancecg[4];          // 監視カメラ画像（左、右、上、下）

    // 警戒度関連
    int _globalVigilance;           // 全体の警戒度
    int _globalVigilanceMax;        // 全体の警戒度の最大値
    int _VigilanceTimer;            // 警戒度増加タイマー

    // 点滅パラメータ
	int _blinkTimer;        // 点滅タイマー
	float _blinkCycle;      // 点滅サイクル
	float _minAlpha;        // 最小透明度
	float _maxAlpha;        // 最大透明度
	bool _isBlinking;       // 点滅中かどうか

    // 外部参照
    MapData* _mapData;
    SceneGameMain* _sceneGameMain;
};
