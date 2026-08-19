#pragma once
#include "DxLib.h"

// 効果音用定義
// 配列の番号は0～
#define	SE_ENEMY_BREAK				0	// 攻撃
#define SE_PLAYERMOVE			1	// プレイヤー移動
#define SE_PLAYERSTICKMODE		2	// プレイヤースティックモード
#define SE_REFLECT				3	// 反射
#define SE_ATTACK_MISS			4	// 攻撃ミス
#define SE_STAND				5	// 着地
#define SE_VIGILANCE			6	// 警戒
#define SE_RESPWAN				7	// リスポーン
#define SE_PLAYER_FOUND			8	// プレイヤー発見
#define SE_ENEMY_ATTACK			9	// 敵1攻撃
#define SE_ENEMY2_CHARGE		10	// 敵2チャージ
#define SE_FAINTING_CLEAR		11	// 気絶回復
#define SE_ENEMY2_ATTACK		12	// 敵2攻撃
#define SE_GAME					13	// ゲームBGM
#define SE_CHARGE_VOICE			14	// チャージボイス
#define SE_ATTACK_VOICE			15	// 攻撃ボイス
#define SE_BREAK_VOICE			16	// やられボイス
#define SE_SENSOR_VOICE			17	// センサーボイス
#define SE_DAMAGE_DOWN_VOICE	18	// ダメージダウンボイス
#define SE_VIGILANCE_VOICE		19	// 警戒ボイス
#define SE_WARP					20	// ワープ
#define SE_SIGNAL_NORMAL		21	// 信号音（通常）
#define SE_SIGNAL_DEATH			22	// 信号音（危険）
#define SE_INSTANT_DEATH		23	// 即死
#define SE_FORCED_MOVEMENT		24	// 強制移動
#define SE_GLASS_BREAK			25	// ガラス破壊
#define SE_SWITCH               26 // スイッチ
#define SE_RESPAWN_VOICE		27	// リスポーンボイス
#define SE_DOOR					28	// ドア開く
#define SE_BOSS_CORE            29 // ボスコア
#define	_SE_ALL_				40	// 全SE数

class Music 
{
public:
    Music();
    ~Music();

    void LoadBGM(int stageNo);
    void PlayBGM();
    void StopBGM();
    void DeleteBGM();

    void LoadSE();
    void PlaySE(int seId, int playType = DX_PLAYTYPE_BACK, bool async = true);
    void StopSE(int seId);
    void StopAllVoiceSE();

    int GetSEHandle(int seId) const;
    void StopAllReflectSE();

private:
    int _bgmHandle;
    int _seHandles[_SE_ALL_];
    bool _bgmLoaded;
};

