#include "music.h"
#include "DxLib.h"

Music* gMusic;

// コンストラクタ：メンバ初期化
Music::Music()
{
    _bgmHandle = -1;
    for(int i = 0; i < _SE_ALL_; ++i)
    {
        _seHandles[i] = -1;
    }
}

// デストラクタ：リソース解放
Music::~Music() 
{
    StopBGM();
    DeleteBGM();
    for(int i = 0; i < _SE_ALL_; ++i) 
    {
        if(_seHandles[i] != -1 && i != SE_GAME) 
        {
            DeleteSoundMem(_seHandles[i]);
        }
    }
}

// BGMのロード
void Music::LoadBGM(int stageNo)
{
    DeleteBGM();
    // ステージ番号に応じてBGMパスを選択
    const char* bgmPath;
    if (stageNo >= 10 && stageNo <= 11)
    {
        bgmPath = "res/music/world3.mp3"; // ステージ10はworld3
    }
    else if (stageNo >= 7 && stageNo <= 9) 
    {
        bgmPath = "res/music/world2.mp3"; // ステージ7～9はworld2
    }
    else 
    {
        bgmPath = "res/music/world1.mp3"; // その他はworld1
    }
    _bgmHandle = LoadSoundMem(bgmPath);
    // BGMもSE配列で参照したい場合
    _seHandles[SE_GAME] = _bgmHandle;
}

// BGM再生
void Music::PlayBGM()
{
    if(_bgmHandle != -1) 
    {
        // すでに再生中なら再生しない
        if(CheckSoundMem(_bgmHandle) == 0) 
        {
            PlaySoundMem(_bgmHandle, DX_PLAYTYPE_LOOP);
        }
    }
}

// BGM停止
void Music::StopBGM() 
{
    if(_bgmHandle != -1) 
    {
        StopSoundMem(_bgmHandle);
    }
}

// BGM解放
void Music::DeleteBGM() 
{
    if(_bgmHandle != -1) 
    {
        DeleteSoundMem(_bgmHandle);
        _bgmHandle = -1;
    }
}

// 効果音のロード
void Music::LoadSE() 
{
    for(int i = 0; i < _SE_ALL_; ++i)
    {
        _seHandles[i] = -1;
    }
    // _seHandles[SE_GAME] はBGMロード時にセット
  
    _seHandles[SE_ATTACK_MISS] = LoadSoundMem("res/music/attack_miss.mp3");
    _seHandles[SE_PLAYERMOVE] = LoadSoundMem("res/music/playerMove.mp3");
    _seHandles[SE_PLAYERSTICKMODE] = LoadSoundMem("res/music/playerStickmode.mp3");
    _seHandles[SE_STAND] = LoadSoundMem("res/music/stand.mp3");
    _seHandles[SE_VIGILANCE] = LoadSoundMem("res/music/vigilance.mp3");
    _seHandles[SE_RESPWAN] = LoadSoundMem("res/music/respawn.mp3");
    _seHandles[SE_DOOR] = LoadSoundMem("res/music/player_move_door.wav");

	//敵1関連
    _seHandles[SE_PLAYER_FOUND] = LoadSoundMem("res/music/player_found.mp3");
    _seHandles[SE_ENEMY_ATTACK] = LoadSoundMem("res/music/enemy_attack.mp3");
    _seHandles[SE_ENEMY_BREAK] = LoadSoundMem("res/music/enemy_break.wav");

    //敵2関連
    _seHandles[SE_ENEMY2_CHARGE] = LoadSoundMem("res/music/enemy2_charge.mp3");
    _seHandles[SE_FAINTING_CLEAR] = LoadSoundMem("res/music/fainting_clear.mp3");
    _seHandles[SE_ENEMY2_ATTACK] = LoadSoundMem("res/music/enemy2_attack.mp3");
  
	//プレイヤーボイス
    _seHandles[SE_CHARGE_VOICE] = LoadSoundMem("res/music/charge_voice.wav");
    _seHandles[SE_ATTACK_VOICE] = LoadSoundMem("res/music/attack_voice.wav");
    _seHandles[SE_BREAK_VOICE] = LoadSoundMem("res/music/break_voice.wav");
    _seHandles[SE_SENSOR_VOICE] = LoadSoundMem("res/music/sensor_voice.wav");
    _seHandles[SE_DAMAGE_DOWN_VOICE] = LoadSoundMem("res/music/damege_down_voice.wav");
    _seHandles[SE_VIGILANCE_VOICE] = LoadSoundMem("res/music/vigilance_down_voice.wav");

    //反射時SE
    _seHandles[SE_REFLECT] = LoadSoundMem("res/music/reflect.mp3");
    _seHandles[SE_WARP] = LoadSoundMem("res/music/warp.mp3");
    _seHandles[SE_SIGNAL_NORMAL] = LoadSoundMem("res/music/signal_normal.mp3");
    _seHandles[SE_SIGNAL_DEATH] = LoadSoundMem("res/music/signal_death.mp3");
    _seHandles[SE_INSTANT_DEATH] = LoadSoundMem("res/music/instant_death.mp3");
    _seHandles[SE_FORCED_MOVEMENT] = LoadSoundMem("res/music/forced_movement.mp3");
    _seHandles[SE_GLASS_BREAK] = LoadSoundMem("res/music/glass_break.mp3");
    _seHandles[SE_SWITCH] = LoadSoundMem("res/music/switch.mp3");
	_seHandles[SE_BOSS_CORE] = LoadSoundMem("res/music/bosscore.mp3");
}

// 効果音再生
void Music::PlaySE(int seId, int playType, bool async) 
{
    if(_seHandles[seId] != -1) 
    {
        PlaySoundMem(_seHandles[seId], playType, async);
    }
}

// 効果音停止
void Music::StopSE(int seId) 
{
    if(_seHandles[seId] != -1)
    {
        StopSoundMem(_seHandles[seId]);
    }
}

// ボイスSE一括停止
void Music::StopAllVoiceSE() 
{
	// 停止するボイスSEのIDリスト
    const int voiceSEs[] =
    {
        SE_CHARGE_VOICE, 
        SE_ATTACK_VOICE, 
        SE_BREAK_VOICE,
        SE_SENSOR_VOICE,
        SE_DAMAGE_DOWN_VOICE, 
        SE_VIGILANCE_VOICE
    };

	// ボイス関連SEをすべて停止
    for(int i = 0; i < sizeof(voiceSEs) / sizeof(voiceSEs[0]); ++i) 
    {
        if(_seHandles[voiceSEs[i]] != -1) 
        {
            StopSoundMem(_seHandles[voiceSEs[i]]);
        }
    }
}

// SEハンドル取得
int Music::GetSEHandle(int seId) const 
{
    return _seHandles[seId];
}

// 反射時のSE一括停止
void Music::StopAllReflectSE()
{
	// 停止する反射関連SEのIDリスト
    const int ReflectSEs[] =
    {
        SE_REFLECT,
        SE_WARP,
        SE_SIGNAL_NORMAL,
        SE_SIGNAL_DEATH,
        SE_INSTANT_DEATH,
        SE_FORCED_MOVEMENT,
        SE_GLASS_BREAK,
        SE_SWITCH,
    };

	// 反射関連SEをすべて停止
    for(int i = 0; i < sizeof(ReflectSEs) / sizeof(ReflectSEs[0]); ++i)
    {
        if(_seHandles[ReflectSEs[i]] != -1)
        {
            StopSoundMem(_seHandles[ReflectSEs[i]]);
        }
    }
}