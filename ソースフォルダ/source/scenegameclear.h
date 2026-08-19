#pragma once
#include "scenebase.h"

class SceneGameClear : public SceneBase
{
public:
    SceneGameClear();
    virtual ~SceneGameClear();

    virtual void Input() override;
    virtual void Process() override;
    virtual void Draw() override;

protected:
    // 画像/音
    int _cgBg;
    int _gameclear;
    int _cgDefeat;
    int _seDefeat;
    int _SHandle;
    int _seRescueVoice;
    int _rescueVoiceTimer;

    // 進行管理
    int  _step;
    int  _stopcnt;

    // フロー制御（入力駆動）
    enum FlowState 
    {
        Flow_None = 0,
        Flow_DefeatFadeIn,
        Flow_DefeatWaitInput,
        Flow_DefeatFadeOut,
        Flow_EndrollFadeIn,
        Flow_EndrollScroll,
        Flow_EndrollFadeOut,
        Flow_EpiFadeIn,
        Flow_EpiWaitInput,
        Flow_ExitFadeOut
    };
    FlowState  _flowState;

	// エピローグ表示フラグ
    bool _showEpilogue;

    // 再生フラグ
    bool _epilogueBgmPlayed;
    bool _defeatSePlayed;

    // 旧互換（未使用でも保持）
	int _frameCount;          // フレームカウント
	int _fadeAlpha;           // フェードアルファ値
	int _fadeState;           // フェード状態
	bool _bosskillProcessed;  // ボス撃破処理済みフラグ

    // エンドロール関連
	int _cgEndrollBG;       // エンドロール背景画像
	int _cgEndroll;         // エンドロール画像
	int _endrollScrollY;    // エンドロールスクロールY位置
	bool _endrollActive;    // エンドロールアクティブフラグ

	// 敵救出ボイス再生フラグ
    bool _rescueVoicePlayed;

	// 音声管理
	int _seAngryVoice;          // 怒りボイスSEハンドル
	int _seGameClearVoice;      // ゲームクリアボイスSEハンドル
	bool _angryVoicePlayed;     // 怒りボイス再生フラグ
	bool _gameClearVoicePlayed; // ゲームクリアボイス再生フラグ
};