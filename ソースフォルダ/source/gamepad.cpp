#include "DxLib.h"
#include "winmain.h"
#include "gamemain.h"
#include "GamePad.h"

GamePad gPad; // グローバルインスタンス定義

GamePad::GamePad()
{
	_key = 0;
	_trg = 0;
	_rel = 0;
	_dirX = 0.0f;	// スティックのX軸入力値
	_dirY = 0.0f;	// スティックのY軸入力値
	
	// 複数ゲームパッド用
	for (int i = 0; i < MUTIPAD_MAX; i++)
	{
		_m[i]._key = 0;
		_m[i]._trg = 0;
		_m[i]._rel = 0;
	}
}

GamePad::~GamePad() 
{

}

void GamePad::Input()
{
	// キー入力、トリガ入力、リリース入力を得る
	int keyold = _key;
	_key = GetJoypadInputState(DX_INPUT_KEY_PAD1); // 既存のキー入力
	// XInput状態取得
	XINPUT_STATE xinputState;
	GetJoypadXInputState(DX_INPUT_PAD1, &xinputState);
	// LT（左トリガー）判定
	if(xinputState.LeftTrigger > 30) 
	{
		_key |= PAD_INPUT_20;
	}
	// RT（右トリガー）判定
	if(xinputState.RightTrigger > 30)
	{
		_key |= PAD_INPUT_21;
	}
	// トリガ・リリース入力の更新
	_trg = (_key ^ keyold) & _key;
	_rel = (_key ^ keyold) & ~_key;
	// 複数ゲームパッド用
	int padTbl[] = 
	{
		DX_INPUT_KEY,	// 0:キー入力
		DX_INPUT_PAD1,	// 1:パッド1
		DX_INPUT_PAD2,	// 2:パッド2
		DX_INPUT_PAD3,	// 3:パッド3
		DX_INPUT_PAD4,	// 4:パッド4
		DX_INPUT_PAD5,	// 5:パッド5
		DX_INPUT_PAD6,	// 6:パッド6
		DX_INPUT_PAD7,	// 7:パッド7
		DX_INPUT_PAD8,	// 8:パッド8
		DX_INPUT_PAD9,	// 9:パッド9
		DX_INPUT_PAD10,	// 10:パッド10
		DX_INPUT_PAD11,	// 11:パッド11
		DX_INPUT_PAD12,	// 12:パッド12
		DX_INPUT_PAD13,	// 13:パッド13
		DX_INPUT_PAD14,	// 14:パッド14
		DX_INPUT_PAD15,	// 15:パッド15
		DX_INPUT_PAD16,	// 16:パッド16
	};
	for(int i = 0; i < MUTIPAD_MAX; i++) 
	{
		int keyold = _m[i]._key;
		_m[i]._key = GetJoypadInputState(padTbl[i]);
		_m[i]._trg = (_m[i]._key ^ keyold) & _m[i]._key;
		_m[i]._rel = (_m[i]._key ^ keyold) & ~_m[i]._key;
	}
	// 例: 1Pのスティック値を毎フレーム取得
	int x = 0, y = 0;
	GetJoypadAnalogInput(&x, &y, DX_INPUT_PAD1);
	_m[0]._dirX = (float)x;
	_m[0]._dirY = (float)y;
}


//GamePad* gPad = nullptr; // または new GamePad();

