#pragma once	// .hの先頭に記述。#includeでこのファイルを何度読み込みしても、1度しか読み込まない

class GamePad 
{
public:
	GamePad();			// コンストラクタ
	virtual ~GamePad();	// デストラクタ

	virtual void Input();		// 入力更新

public:
	// キーボード＆ゲームパッド1のどちらでも使える場合
	int _key;			// キー入力の情報
	int _trg;			// トリガ入力の情報
	int _rel;			// リリース入力の情報
	float _dirX;		// スティックのX軸入力値
	float _dirY;		// スティックのY軸入力値

	// 複数ゲームパッド用の場合
	struct MULTIPAD 
	{
		int _key;			// キー入力の情報
		int _trg;			// トリガ入力の情報
		int _rel;			// リリース入力の情報
		float _dirX;		// スティックのX軸入力値 ←追加
		float _dirY;		// スティックのY軸入力値 ←追加
	};
#define	MUTIPAD_MAX		(17)	// 最大で、パッド16個＋キーボードの17個
	MULTIPAD	_m[MUTIPAD_MAX];


};


extern GamePad gPad; // グローバルインスタンス宣言


