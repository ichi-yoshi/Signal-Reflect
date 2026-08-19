#include "WarpManager.h"
#include "SceneGameMain.h"
#include "mapdata.h"

extern SceneGameMain* gSceneGameMain;
extern MapData* gMapData;

WarpManager::WarpManager()
{
    Initialize();
}

WarpManager::~WarpManager()
{

}

// ワープ情報の初期化
void WarpManager::Initialize()
{
	// ワープ情報の初期化
	_warpInfo._warpPauseActive = false;		// ワープ一時停止フラグを初期化
	_warpInfo._warpPauseFrame = 0;			// 一時停止フレーム数を初期化
	_warpInfo._warpTargetX = -1;			// ワープ先X座標を初期化
	_warpInfo._warpTargetY = -1;			// ワープ先Y座標を初期化
	_warpInfo._warpTileSize = 0;			// タイルサイズを初期化
	_warpInfo._warpExitPauseNeeded = false;	// 出口での停止が必要かどうかを初期化

	// カメラワープ移動の初期化
	_warpInfo._warpCameraMoving = false;     // カメラ移動フラグを初期化
	_warpInfo._warpCameraMoveFrame = 0;      // カメラ移動フレーム数を初期化
	_warpInfo._warpCameraMoveMaxFrame = 90;  // カメラ移動時間（1.5秒）
	_warpInfo._warpCameraStartPos = VGet(0, 0, 0);   // 開始位置を初期化
	_warpInfo._warpCameraEndPos = VGet(0, 0, 0);     // 終了位置を初期化
	_warpInfo._warpCameraCurrentPos = VGet(0, 0, 0); // 現在位置を初期化

	// ワープ点線の初期化
	_warpBlinkTimer = 0;	  // 点滅タイマー
	_warpBlinkCycle = 60.0f;  // 1秒周期（60FPS）
	_warpLines.clear();		  // ワープ点線リストをクリア
}

// ワープ処理の共通関数
void WarpManager::WarpToOtherPoint(int srcChipX, int srcChipY, int searchChipType, int dstChipType, int tileSize)
{
	int warpMapWidth = gMapData->GetWorldSizeW() / tileSize;	// マップの幅（チップ数）
	int warpMapHeight = gMapData->GetWorldSizeH() / tileSize;	// マップの幅と高さ（チップ数）
	float warpMinDistance = FLT_MAX;							// 最小距離の初期値
	int warpTargetX = -1, warpTargetY = -1;						// ワープ先のチップ座標

	// 現在位置と異なるワープポイントを検索
	for(int y = 0; y < warpMapHeight; y++)
	{
		for(int x = 0; x < warpMapWidth; x++)
		{
			if((x != srcChipX || y != srcChipY) &&
				gMapData->CheckHitMapChip(x, y) == dstChipType)
			{
				float dx = (float)(x - srcChipX);			// チップ単位の距離
				float dy = (float)(y - srcChipY);			// チップ単位の距離
				float distance = sqrtf(dx * dx + dy * dy);	// ユークリッド距離を計算

				if(distance < warpMinDistance)
				{
					warpMinDistance = distance;		// 最小距離を更新
					warpTargetX = x;				// ワープ先のX座標を保存
					warpTargetY = y;				// ワープ先のY座標を保存
				}
			}
		}
	}

	// ワープ先が見つかった場合
	if (warpTargetX >= 0 && warpTargetY >= 0)
	{
		// ステージ7以降のみカメラワープ移動を実行
		if (gSceneGameMain->_StageNo >= 7)
		{
			// カメラのワープ移動を開始
			float entranceCenterX = srcChipX * tileSize + tileSize / 2.0f;
			float entranceCenterY = srcChipY * tileSize + tileSize / 2.0f;
			float exitCenterX = warpTargetX * tileSize + tileSize / 2.0f;
			float exitCenterY = warpTargetY * tileSize + tileSize / 2.0f;

			// カメラ移動の設定
			_warpInfo._warpCameraMoving = true;	// カメラ移動フラグを設定
			_warpInfo._warpCameraMoveFrame = 0;	// カメラ移動フレーム数をリセット
			_warpInfo._warpCameraStartPos = VGet(entranceCenterX, entranceCenterY, 0.0f);	// 開始位置を設定
			_warpInfo._warpCameraEndPos = VGet(exitCenterX, exitCenterY, 0.0f);				// 終了位置を設定
			_warpInfo._warpCameraCurrentPos = _warpInfo._warpCameraStartPos;				// 現在位置を初期化

			// ワープ前の一時停止を開始（入口で停止）
			gSceneGameMain->_reflect.GetLineInfo()._isActive = false;	// 線を一時的に停止
			_warpInfo._warpPauseActive = true;			// ワープ一時停止フラグを設定
			_warpInfo._warpPauseFrame = 5;				// 5フレーム停止
			_warpInfo._warpTargetX = warpTargetX;		// ワープ先を保存
			_warpInfo._warpTargetY = warpTargetY;		// ワープ先を保存
			_warpInfo._warpTileSize = tileSize;			// タイルサイズを保存
			_warpInfo._warpExitPauseNeeded = true;		// 出口での停止が必要

			// 入口位置でのエフェクト（少し長めに表示）
			gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectActive = true;		// エフェクトをアクティブにする	
			gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectFrame = 20;			// エフェクトの表示フレーム数を長めに設定
			gSceneGameMain->_reflect.GetLineInfo().bulletHitPos = gSceneGameMain->_reflect.GetLineInfo().startPos;	// エフェクト位置を更新
		}
		else
		{
			// ステージ6以下では即座にワープ（カメラ移動なし）
			float targetCenterX = warpTargetX * tileSize + tileSize / 2.0f;
			float targetCenterY = warpTargetY * tileSize + tileSize / 2.0f;

			// 線の位置をワープ
			gSceneGameMain->_reflect.GetLineInfo().startPos = VGet(targetCenterX, targetCenterY, 0.0f);

			// 短い一時停止のみ
			gSceneGameMain->_reflect.GetLineInfo()._isActive = false;	// 線を一時的に停止
			_warpInfo._warpPauseActive = true;			// ワープ一時停止フラグを設定
			_warpInfo._warpPauseFrame = 10;				// 10フレーム停止
			_warpInfo._warpTargetX = warpTargetX;		// ワープ先を保存
			_warpInfo._warpTargetY = warpTargetY;		// ワープ先を保存
			_warpInfo._warpTileSize = tileSize;			// タイルサイズを保存
			_warpInfo._warpExitPauseNeeded = false;		// 出口での停止は不要

			// エフェクト表示
			gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectActive = true;
			gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectFrame = 20;
			gSceneGameMain->_reflect.GetLineInfo().bulletHitPos = gSceneGameMain->_reflect.GetLineInfo().startPos;

			// 多段ヒット防止
			gSceneGameMain->_reflect.GetLineInfo()._noHitFrame = 30;
			gSceneGameMain->_reflect.GetLineInfo()._lastHitChipX = warpTargetX;
			gSceneGameMain->_reflect.GetLineInfo()._lastHitChipY = warpTargetY;
		}
	}
}

// ワープ処理の更新
void WarpManager::IsWarpActive()
{
	// ワープ処理
	if (_warpInfo._warpPauseActive)
	{
		_warpInfo._warpPauseFrame--;
		if (_warpInfo._warpPauseFrame <= 0)
		{
			if (_warpInfo._warpExitPauseNeeded)
			{
				// 入口での停止が終了、実際のワープを実行
				float targetCenterX = _warpInfo._warpTargetX * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;
				float targetCenterY = _warpInfo._warpTargetY * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;

				// 線の位置をワープ
				gSceneGameMain->_reflect.GetLineInfo().startPos = VGet(targetCenterX, targetCenterY, 0.0f);

				// カメラ移動が開始されるまで待機
				_warpInfo._warpPauseFrame = 1; // Process()でカメラ移動が処理されるまで待機
				_warpInfo._warpExitPauseNeeded = false;

				// ワープ到着エフェクト（出口表示用）
				gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectActive = true;
				gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectFrame = 45;
				gSceneGameMain->_reflect.GetLineInfo().bulletHitPos = gSceneGameMain->_reflect.GetLineInfo().startPos;

				// 多段ヒット防止
				gSceneGameMain->_reflect.GetLineInfo()._noHitFrame = 30;
				gSceneGameMain->_reflect.GetLineInfo()._lastHitChipX = _warpInfo._warpTargetX;
				gSceneGameMain->_reflect.GetLineInfo()._lastHitChipY = _warpInfo._warpTargetY;

				// Process()でカメラ移動が開始されるのを待つ
			}
			else
			{
				// ステージ7以降はカメラ移動完了を待つ、6以下は即座に再開
				if (gSceneGameMain->_StageNo >= 7)
				{
					// カメラ移動が完了していれば弾を再開
					if (!_warpInfo._warpCameraMoving)
					{
						// 出口での停止も終了、線を再開
						_warpInfo._warpPauseActive = false;
						gSceneGameMain->_reflect.GetLineInfo()._isActive = true;

						// 出口エフェクトを少し残す
						gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectFrame = 15;
						gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectActive = true;
					}
					else
					{
						// まだカメラ移動中なので延長
						_warpInfo._warpPauseFrame = 1;
					}
				}
				else
				{
					// ステージ6以下では即座に線を再開
					_warpInfo._warpPauseActive = false;
					gSceneGameMain->_reflect.GetLineInfo()._isActive = true;

					// 出口エフェクトを表示
					gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectFrame = 15;
					gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectActive = true;
				}
			}
		}
		else
		{
			// ワープ一時停止中のカメラ制御（ステージ7以降のみ）
			if (gSceneGameMain->_StageNo >= 7)
			{
				if (_warpInfo._warpExitPauseNeeded)
				{
					// 入口での停止中はカメラを入口位置に固定
					// Process()でカメラ移動が開始される
				}
				else if (!_warpInfo._warpCameraMoving)
				{
					// カメラ移動が完了した後の出口での停止中
					float targetCenterX = _warpInfo._warpTargetX * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;
					float targetCenterY = _warpInfo._warpTargetY * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;
					gSceneGameMain->_cam._pos = VGet(targetCenterX, targetCenterY, 0.0f);
				}
			}
		}
		return; // ワープ処理中は他の処理をスキップ
	}
}

// カメラのワープ移動処理
void WarpManager::WarpCamMove()
{
	// ステージ7未満ではカメラ移動処理をスキップ
	if (gSceneGameMain->_StageNo < 7)
	{
		// ステージ6以下では通常のカメラ制御のみ
		if (!gSceneGameMain->_cam._CameraMove)
		{
			if (gSceneGameMain->_reflect.GetLineInfo()._isActive)
			{
				gSceneGameMain->_cam._pos = gSceneGameMain->_reflect.GetLineInfo().startPos;
			}
			else
			{
				// 通常時はプレイヤーに追従
				for (int i = 0; i < CHARA_MAX; i++)
				{
					if (gSceneGameMain->Chara[i].type == CHARA_TYPE_PLAYER1)
					{
						gSceneGameMain->_cam._pos = VGet(gSceneGameMain->Chara[i].x, gSceneGameMain->Chara[i].y, 0);
						break;
					}
				}
			}
		}
		return;
	}

	// ワープ一時停止処理を修正
	if (_warpInfo._warpPauseActive)
	{
		_warpInfo._warpPauseFrame--;
		if (_warpInfo._warpPauseFrame <= 0)
		{
			if (_warpInfo._warpExitPauseNeeded)
			{
				// 入口での停止が終了、カメラ移動を開始
				_warpInfo._warpCameraMoving = true;
				_warpInfo._warpCameraMoveFrame = 0;

				// 実際のワープを実行（弾の位置のみ移動、まだ発射はしない）
				float targetCenterX = _warpInfo._warpTargetX * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;
				float targetCenterY = _warpInfo._warpTargetY * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;

				// 線の位置をワープ
				gSceneGameMain->_reflect.GetLineInfo().startPos = VGet(targetCenterX, targetCenterY, 0.0f);

				// 入口での停止が終了したのでフラグをクリア
				_warpInfo._warpExitPauseNeeded = false;

				// カメラ移動が完了するまで弾を停止状態に保つ
				gSceneGameMain->_reflect.GetLineInfo()._isActive = false;

				// カメラ移動完了まで待機するための時間を設定
				_warpInfo._warpPauseFrame = _warpInfo._warpCameraMoveMaxFrame;

				// ワープ到着エフェクト
				gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectActive = true;			// エフェクトをアクティブにする
				gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectFrame = 45;				// エフェクトの表示フレーム数を長めに設定
				gSceneGameMain->_reflect.GetLineInfo().bulletHitPos = gSceneGameMain->_reflect.GetLineInfo().startPos;	// エフェクト位置を更新
				gSceneGameMain->_reflect.GetLineInfo()._noHitFrame = 30;						// 無敵時間を少し長めに設定
				gSceneGameMain->_reflect.GetLineInfo()._lastHitChipX = _warpInfo._warpTargetX;	// 最後に当たったチップ位置を更新
				gSceneGameMain->_reflect.GetLineInfo()._lastHitChipY = _warpInfo._warpTargetY;	// 最後に当たったチップ位置を更新
			}
			else
			{
				// カメラ移動が完了してから弾を再開
				if (!_warpInfo._warpCameraMoving)
				{
					// 出口での停止も終了、線を再開
					_warpInfo._warpPauseActive = false;						// ワープ一時停止フラグを解除
					gSceneGameMain->_reflect.GetLineInfo()._isActive = true;				// カメラ移動完了後に弾を再開
					gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectActive = true;	// エフェクトをアクティブにする
					gSceneGameMain->_reflect.GetLineInfo().bulletHitEffectFrame = 15;		// エフェクトの表示フレーム数
				}
				else
				{
					// まだカメラ移動中なので、もう少し待機
					_warpInfo._warpPauseFrame = 1; // 1フレーム延長して再チェック
				}
			}
		}
	}

	// カメラのワープ移動処理
	if (_warpInfo._warpCameraMoving)
	{
		_warpInfo._warpCameraMoveFrame++;

		// 移動の進行度を計算（0.0～1.0）
		float progress = (float)_warpInfo._warpCameraMoveFrame / (float)_warpInfo._warpCameraMoveMaxFrame;

		// イージング関数を適用（スムーズな加減速）
		float easedProgress = progress * progress * (3.0f - 2.0f * progress); // スムースステップ

		// 線形補間でカメラ位置を計算
		_warpInfo._warpCameraCurrentPos = VGet(
			_warpInfo._warpCameraStartPos.x + (_warpInfo._warpCameraEndPos.x - _warpInfo._warpCameraStartPos.x) * easedProgress,
			_warpInfo._warpCameraStartPos.y + (_warpInfo._warpCameraEndPos.y - _warpInfo._warpCameraStartPos.y) * easedProgress,
			0.0f
		);

		// 移動完了チェック
		if (_warpInfo._warpCameraMoveFrame >= _warpInfo._warpCameraMoveMaxFrame)
		{
			_warpInfo._warpCameraMoving = false;
			_warpInfo._warpCameraCurrentPos = _warpInfo._warpCameraEndPos;

			// カメラ移動完了後、出口で少し停止してから弾を再開
			if (_warpInfo._warpPauseActive)
			{
				_warpInfo._warpPauseFrame = 5; // 出口で5フレーム停止
			}
		}
	}

	// カメラ位置制御を修正
	if (!gSceneGameMain->_cam._CameraMove)
	{
		if (gSceneGameMain->_reflect.GetLineInfo()._isActive)
		{
			gSceneGameMain->_cam._pos = gSceneGameMain->_reflect.GetLineInfo().startPos;
		}
		else if (_warpInfo._warpCameraMoving)
		{
			// カメラがワープ移動中は、移動中の位置を使用
			gSceneGameMain->_cam._pos = _warpInfo._warpCameraCurrentPos;
		}
		else if (_warpInfo._warpPauseActive)
		{
			// ワープ中のカメラ制御
			if (_warpInfo._warpExitPauseNeeded)
			{
				// 入口での停止中はカメラを入口位置に固定
				gSceneGameMain->_cam._pos = _warpInfo._warpCameraStartPos;
			}
			else
			{
				// 出口での停止中はカメラを出口位置に固定
				float targetCenterX = _warpInfo._warpTargetX * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;
				float targetCenterY = _warpInfo._warpTargetY * _warpInfo._warpTileSize + _warpInfo._warpTileSize / 2.0f;
				gSceneGameMain->_cam._pos = VGet(targetCenterX, targetCenterY, 0.0f);
			}
		}
		else
		{
			// 通常時はプレイヤーに追従
			for (int i = 0; i < CHARA_MAX; i++)
			{
				if (gSceneGameMain->Chara[i].type == CHARA_TYPE_PLAYER1)
				{
					gSceneGameMain->_cam._pos = VGet(gSceneGameMain->Chara[i].x, gSceneGameMain->Chara[i].y, 0);
					break;
				}
			}
		}
	}
}

// ワープ線情報の更新
void WarpManager::UpdateWarpLines()
{
	_warpLines.clear();

	int tileSize = gMapData->GetTileSize();
	int mapWidth = gMapData->GetWorldSizeW() / tileSize;
	int mapHeight = gMapData->GetWorldSizeH() / tileSize;

	// ワープポイントのペアリスト
	struct WarpPair
	{
		int entrance;  // 入口チップタイプ
		int exit;      // 出口チップタイプ
	};

	WarpPair warpPairs[] =
	{
		{71, 75}, {105, 75},  // 71と105は75につながる
		{72, 76}, {106, 76},  // 72と106は76につながる
		{73, 77}, {107, 77},  // 73と107は77につながる
		{74, 78}, {108, 78},  // 74と108は78につながる
		{109, 113}, {110, 113}, // 109と110は113につながる
		{111, 114}, {112, 114}  // 111と112は114につながる
	};

	// 出口ごとに入口をグループ化
	std::map<int, std::vector<VECTOR>> exitToEntrances;
	std::map<int, std::vector<VECTOR>> exitToExitPositions;

	// マップ全体を走査して入口と出口を探す
	for(int y = 0; y < mapHeight; y++)
	{
		for(int x = 0; x < mapWidth; x++)
		{
			int chipType = gMapData->CheckHitMapChip(x, y);

			VECTOR pos = VGet(
				x * tileSize + tileSize / 2.0f,
				y * tileSize + tileSize / 2.0f,
				0.0f
			);

			// 各ワープペアをチェック
			for(const auto& pair : warpPairs)
			{
				if(chipType == pair.entrance)
				{
					// 入口を発見 - 対応する出口のキーで保存
					exitToEntrances[pair.exit].push_back(pos);
				}
				else if(chipType == pair.exit)
				{
					// 出口を発見
					exitToExitPositions[pair.exit].push_back(pos);
				}
			}
		}
	}

	// 各出口グループについて線を作成
	for(const auto& exitGroup : exitToEntrances)
	{
		int exitChipType = exitGroup.first;
		const std::vector<VECTOR>& entrances = exitGroup.second;

		if(entrances.size() < 2) continue; // 2つ以上の入口がないとペアにならない

		// 対応する出口位置を取得
		auto exitIter = exitToExitPositions.find(exitChipType);
		if(exitIter == exitToExitPositions.end() || exitIter->second.empty()) continue;

		const std::vector<VECTOR>& exits = exitIter->second;

		// 入口の中心を計算
		VECTOR centerPos = VGet(0, 0, 0);
		for(const auto& entrance : entrances)
		{
			centerPos = VAdd(centerPos, entrance);
		}
		centerPos = VScale(centerPos, 1.0f / entrances.size());

		// 各出口に対して中心から線を引く
		for(const auto& exitPos : exits)
		{
			// ワープ線情報を作成
			WarpLineInfo warpLine;                  // ワープ線情報
			warpLine.startPos = centerPos;          // 入口の中心
			warpLine.endPos = exitPos;              // 中心から出口へ
			warpLine.isActive = true;               // ワープ線は常にアクティブ
			warpLine.chipType1 = 0;                 // 複数の入口の中心なので特定のチップタイプはなし
			warpLine.chipType2 = exitChipType;      // 出口チップタイプ
			warpLine.blinkTimer = _warpBlinkTimer;  // 現在の点滅タイマーを引き継ぐ
			warpLine.dashLength = 20.0f;            // 破線の長さ
			warpLine.dashGap = 10.0f;               // 破線の間隔

			_warpLines.push_back(warpLine);         // リストに追加
		}
	}
}

// ワープ線の描画
void WarpManager::DrawWarpLines(MATRIX mView)
{
	// 点滅タイマーを更新
	_warpBlinkTimer++;
	if(_warpBlinkTimer >= _warpBlinkCycle)
	{
		_warpBlinkTimer = 0;
	}

	// 点滅の透明度を計算
	float progress = (float)_warpBlinkTimer / _warpBlinkCycle;
	float sinValue = sinf(progress * 2.0f * PI);
	float alpha = 0.3f + 0.7f * (sinValue * 0.5f + 0.5f);  // 0.3～1.0の透明度

	int alphaValue = (int)(alpha * 255.0f);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alphaValue);

	// ワープ線を描画
	for(const auto& warpLine : _warpLines)
	{
		if(!warpLine.isActive) continue;

		// ワールド座標を画面座標に変換
		VECTOR startScreen = VTransform(warpLine.startPos, mView);
		VECTOR endScreen = VTransform(warpLine.endPos, mView);

		// 線の方向ベクトルと長さを計算
		VECTOR lineVec = VSub(warpLine.endPos, warpLine.startPos);
		float totalLength = VSize(lineVec);
		VECTOR unitVec = VNorm(lineVec);

		// 破線を描画
		float currentLength = 0.0f;
		bool isDash = true;  // true: 線を描画, false: 空白

		while(currentLength < totalLength)
		{
			if(isDash)
			{
				// 線の部分を描画
				float dashEnd = min(currentLength + warpLine.dashLength, totalLength);

				VECTOR dashStart = VAdd(warpLine.startPos, VScale(unitVec, currentLength));
				VECTOR dashEndPos = VAdd(warpLine.startPos, VScale(unitVec, dashEnd));

				VECTOR dashStartScreen = VTransform(dashStart, mView);
				VECTOR dashEndScreen = VTransform(dashEndPos, mView);

				// 線の色を設定（紫や青など目立つ色）
				unsigned int lineColor = GetColor(255, 0, 255);  // マゼンタ

				DrawLine(
					(int)dashStartScreen.x, (int)dashStartScreen.y,
					(int)dashEndScreen.x, (int)dashEndScreen.y,
					lineColor, 3
				);

				currentLength = dashEnd;
			}
			else
			{
				// 空白部分をスキップ
				currentLength += warpLine.dashGap;
			}
			isDash = !isDash;  // 線と空白を切り替え
		}
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void WarpManager::Process()
{
    
}




