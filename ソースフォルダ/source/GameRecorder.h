#pragma once

class GameRecorder 
{
public:
    GameRecorder();

    void AddDeath();         // 死亡回数を加算
    void AddClearTime(int frame); // クリアタイムを加算（フレーム単位）
    int GetTotalDeath() const;
    int GetTotalClearTime() const;
    void Reset();            // 記録リセット
    void Draw();
    void AddDeathTime(int frameCount);
    // 弾発射回数の記録用
    void AddShot();                // 弾を発射したとき呼ぶ
    int GetTotalShot() const;      // 発射回数を取得
    int m_totalShot;
private:
    int m_totalDeath;
    int m_totalClearTime; // フレーム単位
	int m_totalDeathTime; // フレーム単位
    
};
