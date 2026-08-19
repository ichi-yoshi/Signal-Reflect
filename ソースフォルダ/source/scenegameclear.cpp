#include "DxLib.h"
#include "gamepad.h"
#include "gamemain.h"
#include "scenegametitlelogo.h"
#include "scenegameclear.h"
#include "SceneGameMain.h"
#include "GameRecorder.h"

extern GamePad gPad;
extern SceneGameMain* gSceneGameMain;
extern GameRecorder gGameRecorder;

// 旧シーンが生存中（コンストラクタ実行時）にキャッシュ
static bool s_bosskillAtEntry = false;

// エンドロール用定数
const int ENDROLL_IMAGE_HEIGHT = 19500;
const int ENDROLL_VIEW_HEIGHT = 1080;
const int ENDROLL_SCROLL_SPEED = 4; // 1フレームあたりのスクロール量（ピクセル）

SceneGameClear::SceneGameClear()
{
    _cgEndrollBG = LoadGraph("res/end/endroll_BG.png");         // エンドロール背景画像
    _cgEndroll = LoadGraph("res/end/endroll.png");              // エンドロール画像
    _gameclear = -1;                                            // エピローグ画像
    _cgDefeat = -1;                                             // 撃破画像
    _seDefeat = -1;                                             // 撃破SE
    _SHandle = -1;                                              // BGMハンドル
    _seRescueVoice = LoadSoundMem("res/music/save_voice.wav");  // 救出ボイス
    _rescueVoicePlayed = false;                                 // 救出ボイス再生フラグ
    _rescueVoiceTimer = -1;                                     // 救出ボイスタイマー
    _seAngryVoice = -1;                                         // 怒りボイス
    _seGameClearVoice = -1;                                     // ゲームクリアボイス
    _angryVoicePlayed = false;                                  // 怒りボイス再生フラグ
    _gameClearVoicePlayed = false;                              // ゲームクリアボイス再生フラグ
    _epilogueBgmPlayed = false;                                 // エピローグBGM再生フラグ
    _defeatSePlayed = false;                                    // 撃破SE再生フラグ
    _bosskillProcessed = false;                                 // ボス撃破処理済みフラグ
    _endrollScrollY = 0;                                        // エンドロールスクロールY座標
    _endrollActive = false;                                     // エンドロールアクティブフラグ
    _step = 0;                                                  // ステップ
    _stopcnt = 0;                                               // ストップカウント
    _frameCount = 0;                                            // フレームカウント
    _fadeAlpha = 0;                                             // フェードアルファ
    _fadeState = 0;                                             // フェード状態
    _showEpilogue = false;                                      // エピローグ表示フラグ
    _flowState = Flow_None;                                     // フロー状態

    s_bosskillAtEntry = (gSceneGameMain != nullptr && gSceneGameMain->_bosskill);

    if (s_bosskillAtEntry)
    {
        _cgDefeat = LoadGraph("res/end/clear_last.png");
        _seDefeat = LoadSoundMem("res/music/Last.wav");
        _gameclear = LoadGraph("res/end/epilogue.png");
        _seAngryVoice = LoadSoundMem("res/music/angry_voice.wav");
        _seGameClearVoice = LoadSoundMem("res/music/game_clear_voice.wav");

        _angryVoicePlayed = false;
        _gameClearVoicePlayed = false;
        _showEpilogue = false;
        _flowState = Flow_DefeatFadeIn;

        ColorMask(0, 0, 0, 255);
        ColorFadeIn(60);
    }
}

SceneGameClear::~SceneGameClear()
{
    if (_SHandle != -1) { StopSoundMem(_SHandle);  DeleteSoundMem(_SHandle);  _SHandle = -1; } // BGM停止＆解放
    if (_seDefeat != -1) { DeleteSoundMem(_seDefeat); _seDefeat = -1; } // 撃破SE解放
    if (_cgBg != -1) { DeleteGraph(_cgBg); _cgBg = -1; } // 背景画像解放
    if (_gameclear != -1) { DeleteGraph(_gameclear); _gameclear = -1; } // エピローグ画像解放
    if (_cgDefeat != -1) { DeleteGraph(_cgDefeat); _cgDefeat = -1; } // 撃破画像解放
    if (_cgEndrollBG != -1) { DeleteGraph(_cgEndrollBG); _cgEndrollBG = -1; } // エンドロール背景画像解放
    if (_cgEndroll != -1) { DeleteGraph(_cgEndroll); _cgEndroll = -1; } // エンドロール画像解放
    if (_seRescueVoice != -1) { DeleteSoundMem(_seRescueVoice); _seRescueVoice = -1; } // 救出ボイス解放
    if (_seAngryVoice != -1) { DeleteSoundMem(_seAngryVoice); _seAngryVoice = -1; } // 怒りボイス解放
    if (_seGameClearVoice != -1) { DeleteSoundMem(_seGameClearVoice); _seGameClearVoice = -1; } // ゲームクリアボイス解放
}

void SceneGameClear::Input()
{
    // キー処理は Process でフローに応じて行う
}

void SceneGameClear::Process()
{

    switch (_flowState)
    {
    case Flow_DefeatFadeIn:
        if (IsColorFade() == 0)
        {
            // フェードイン完了でSEを一度だけ
            if (!_defeatSePlayed && _seDefeat != -1)
            {
                PlaySoundMem(_seDefeat, DX_PLAYTYPE_BACK);
                _defeatSePlayed = true;
            }
            _flowState = Flow_DefeatWaitInput;
        }
        break;

    case Flow_DefeatWaitInput:
        if (gPad._trg & PAD_INPUT_2)
        {
            // 撃破→黒へ
            ColorFadeOut(0, 0, 0, 60);
            _flowState = Flow_DefeatFadeOut;
        }
        break;

    case Flow_DefeatFadeOut:
        if (IsColorFade() == 0)
        {
            // 撃破SEを停止（重なり防止）
            if (_seDefeat != -1) StopSoundMem(_seDefeat);

            // --- エンドロールへ切り替え ---
            _endrollScrollY = 0;
            _endrollActive = true;
            ColorMask(0, 0, 0, 255);
            ColorFadeIn(60);
            _flowState = Flow_EndrollFadeIn;
        }
        break;

    case Flow_EndrollFadeIn:
        if (IsColorFade() == 0)
        {
            // エンドロールBGM開始（エピローグBGMと同じ）
            if (!_epilogueBgmPlayed)
            {
                _SHandle = LoadSoundMem("res/music/ending.mp3");
                if (_SHandle != -1) PlaySoundMem(_SHandle, DX_PLAYTYPE_LOOP);
                _epilogueBgmPlayed = true;
            }
            _flowState = Flow_EndrollScroll;
        }
        break;

    case Flow_EndrollScroll:
        // スクロール
        //デバック用
        if (gPad._trg & PAD_INPUT_2)
        {
            _flowState = Flow_EndrollFadeOut;
        }

        _endrollScrollY += ENDROLL_SCROLL_SPEED;

        if (_endrollScrollY > ENDROLL_IMAGE_HEIGHT - ENDROLL_VIEW_HEIGHT)
        {
            _endrollScrollY = ENDROLL_IMAGE_HEIGHT - ENDROLL_VIEW_HEIGHT;
            // フェードアウト開始
            ColorFadeOut(0, 0, 0, 60);
            _flowState = Flow_EndrollFadeOut;
        }
        break;

    case Flow_EndrollFadeOut:
        if (IsColorFade() == 0)
        {
            // エピローグ画像へ
            _showEpilogue = true;
            _endrollActive = false;
            ColorMask(0, 0, 0, 255);
            ColorFadeIn(60);
            _flowState = Flow_EpiFadeIn;
        }
        break;
    case Flow_EpiFadeIn:
        if (IsColorFade() == 0)
        {
            // BGMはエンドロールから継続して流しっぱなし
            _bosskillProcessed = true;
            _flowState = Flow_EpiWaitInput;
        }
        break;
    case Flow_EpiWaitInput:
        // A: angry_voice.wav を一度だけ再生
        if (!_angryVoicePlayed && _seAngryVoice != -1)
        {
            PlaySoundMem(_seAngryVoice, DX_PLAYTYPE_BACK);
            _angryVoicePlayed = true;
        }
        if (gPad._trg & PAD_INPUT_2)
        {
            // B: game_clear_voice.wav を一度だけ再生
            if (!_gameClearVoicePlayed && _seGameClearVoice != -1) 
            {
                PlaySoundMem(_seGameClearVoice, DX_PLAYTYPE_BACK);
                _gameClearVoicePlayed = true;
            }
            ColorFadeOut(0, 0, 0, 120);
            _flowState = Flow_ExitFadeOut;
        }
        break;
    case Flow_ExitFadeOut:
        if (IsColorFade() == 0)
        {
            ChangeScene(new SceneGameTitlelogo(1)); // 1: シスターコール
        }
        break;
    default:
        break;
    }
}

void SceneGameClear::Draw()
{
    // 念のため不透明描画に戻す（他シーンのブレンド状態が残る事故を回避）
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);


    // --- エンドロール表示中 ---
    if (_endrollActive && (_flowState == Flow_EndrollFadeIn || _flowState == Flow_EndrollScroll || _flowState == Flow_EndrollFadeOut))
    {
        // 背景
        if (_cgEndrollBG != -1)
            DrawGraph(0, 0, _cgEndrollBG, TRUE);

        // エンドロール画像（スクロール）
        if (_cgEndroll != -1)
            DrawRectGraph(0, 0, 0, _endrollScrollY, 1920, ENDROLL_VIEW_HEIGHT, _cgEndroll, TRUE, FALSE);

        return;
    }

    // --- 通常の撃破・エピローグ ---
    if (!_showEpilogue)
    {
        if (_cgDefeat != -1) DrawGraph(0, 0, _cgDefeat, TRUE);
        else if (_cgBg != -1) DrawGraph(0, 0, _cgBg, TRUE);
    }
    else
    {
        if (_gameclear != -1) DrawGraph(0, 0, _gameclear, TRUE);
        else if (_cgBg != -1) DrawGraph(0, 0, _cgBg, TRUE);

        if (gSceneGameMain && gPad._key & PAD_INPUT_4)
        {
            int totalFrame = gGameRecorder.GetTotalClearTime();
            int totalSec = totalFrame / 60; // 1秒=60フレーム換算
            int sec = totalSec % 60;
            int min = (totalSec / 60) % 60;
            int deathCount = gGameRecorder.GetTotalDeath();
            int shotCount = gGameRecorder.GetTotalShot(); // 追加: 弾発射回数

            // 右上座標（例: 画面幅640, 余白10, フォント幅考慮）
            int x = 1640 - 250; // 適宜調整
            int y = 20;

            DrawFormatString(x, y, GetColor(255, 0, 0),
                "クリアタイム: %02d:%02d  死亡回数: %02d  信号化回数: %02d",
                min, sec, deathCount, shotCount);
        }
    }
}