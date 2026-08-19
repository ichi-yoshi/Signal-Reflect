#pragma once
#include "DxLib.h"
#include "mymath.h"
#include "mydraw.h"
#include "MapData.h"
#include "Music.h"
#include "gamepad.h"
#include "Character.h"
#include "effect.h"
#include "Enemy.h"
#include "Enemy2.h"
#include "items.h"
#include "gimmick.h"
#include "WarpManager.h"
#include "GameRecorder.h"
#include "Camera.h"

// 前方宣言
class SceneGameMain;

class Reflect
{
public:
    // ライン情報をまとめた構造体
    struct LineInfo
    {
        bool _isActive;             // ラインがアクティブかどうか
        bool bulletHitActive;       // 弾が当たったかどうか
        bool bulletHitEffectActive; // 弾が当たったときのエフェクトがアクティブかどうか
        bool bottan;                // ボタンが押されたかどうか
        bool gimmickHit;            // ギミックに当たったかどうか
        VECTOR startPos;            // 始点
        VECTOR endPos;              // 終点
        VECTOR dirVec;              // 進行方向（正規化ベクトル）
        VECTOR bulletHitPos;        // 弾が当たった位置
        VECTOR reflectDrawPos;      // 反射座標
        VECTOR reflectDrawDir;      // 反射方向ベクトル
        VECTOR originalDirVec;      // 初期値をゼロベクトルに設定
        int bulletHitEffectFrame;   // 弾が当たったときのエフェクトのフレーム数
        int reflectDrawFrame;       // 何フレーム描画するか（例: 8フレーム）
        int hitGimmickIndex;        // 当たったギミックのインデックス
        int _refcount;              // 反射回数
        int _noHitFrame;            // 0なら通常判定、1以上なら当たり判定無効
        int _lastHitChipX;          // 最後に当たったチップのX座標
        int _lastHitChipY;          // 最後に当たったチップのY座標
        int hitChipType;            // 衝突したチップの種類
        float _speed;               // 速度（1フレームの進み幅）
    };

    // スティック情報をまとめた構造体
    struct StickInfo
    {
        float _angleDeg;       // 角度（度数）
        float _lastAngleRad;   // 最後に倒していたときの角度（ラジアン）
        VECTOR _lastVec;       // 最後に倒していたときのベクトル（正規化）
        bool _wasActive;       // 前フレームでスティックが倒れていたか
        int _endX, _endY;      // 終了座標
        float _x;              // X成分
        float _y;              // Y成分
    };

public:
    Reflect();
    ~Reflect();

    // 初期化
    void Initialize(SceneGameMain* sceneGameMain);

    // メイン処理（旧CheckCharaRefrect）
    void Process();

    LineInfo& GetLineInfo() { return _lineInfo; }               
    StickInfo& GetStickInfo() { return _stickInfo; }
    const LineInfo& GetLineInfo() const { return _lineInfo; }
    const StickInfo& GetStickInfo() const { return _stickInfo; }

protected:
    LineInfo _lineInfo;
    StickInfo _stickInfo;
    SceneGameMain* _sceneGameMain;

    void StickInput();           // スティック入力処理
    void BulletMovement();       // 弾の移動処理
    void CollisionDetection();   // 衝突判定処理
    void Reflection(bool hit, VECTOR hitNormal, int hitChipX, int hitChipY);            // 反射処理
    void PlayerTeleport(int playerIndex);                                               // プレイヤーテレポート処理
    void SpecialChips(int hitChipX, int hitChipY, int tileSize, int playerIndex);       // 特殊チップ処理
    VECTOR CalculateHitNormal(VECTOR nextPos, float tileX, float tileY, int tileSize);  // 法線計算
    bool CheckTileCollision(VECTOR nextPos, float circleRadius, int tileSize,   
        VECTOR& hitNormal, int& hitChipX, int& hitChipY);                               // タイル衝突判定
};
