#include "GameRecorder.h"
#include "DxLib.h"

GameRecorder::GameRecorder()
{
    m_totalDeath = 0;
    m_totalClearTime = 0;
	m_totalDeathTime = 0;
	m_totalShot = 0;
}

void GameRecorder::AddDeath() 
{
    ++m_totalDeath;
}

void GameRecorder::AddClearTime(int frame) 
{
    m_totalClearTime += frame;
}

int GameRecorder::GetTotalDeath() const 
{
    return m_totalDeath;
}

int GameRecorder::GetTotalClearTime() const 
{
    return m_totalClearTime + m_totalDeathTime;
}

void GameRecorder::Reset() 
{
    m_totalDeath = 0;
    m_totalClearTime = 0;
    m_totalDeathTime = 0;
    m_totalShot = 0;
}

void GameRecorder::Draw() 
{
    // クリアタイム（フレーム→分:秒）と死亡回数を右上に表示
    char sz[128];
    int totalFrame = GetTotalClearTime();
    int sec = totalFrame / 60;
    int min = sec / 60;
    sec = sec % 60;
    sprintf_s(sz, "Time: %02d:%02d  Death: %d  Shot: %d", min, sec, m_totalDeath, m_totalShot);

    // 画面右上に表示（SCREEN_WはDxLibのマクロ、なければ1280等で代用）
    int x = 1500 - 320;
    int y = 8;
    SetFontSize(32);
    DrawFormatString(x + 2, y + 2, GetColor(0, 0, 0), sz); // 影
    DrawFormatString(x, y, GetColor(255, 255, 255), sz);
    SetFontSize(16);
}

void GameRecorder::AddDeathTime(int frameCount) 
{
    m_totalDeathTime += frameCount;
}

// 弾発射回数を加算
void GameRecorder::AddShot() 
{
    ++m_totalShot;
}

// 追加: 弾発射回数を取得
int GameRecorder::GetTotalShot() const 
{
    return m_totalShot;
}