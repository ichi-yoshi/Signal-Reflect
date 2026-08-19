#include "Stick.h"
#include "SceneGameMain.h"
#include "Character.h"
#include "gamepad.h"
#include "mydraw.h"

extern SceneGameMain* gSceneGameMain;
extern MapData* gMapData;

Stick::Stick()
{

}

Stick::~Stick()
{

}

// 反射予測線の座標列を計算
void Stick::CalcReflectPredictionLine(std::vector<VECTOR>& outPoints, int maxRefCount)
{
	outPoints.clear();// 出力配列をクリア

	// プレイヤー座標取得
	VECTOR startPos = VGet(0, 0, 0);// 開始位置
	for (int i = 0; i < CHARA_MAX; i++)
	{
		if (gSceneGameMain->Chara[i].type == CHARA_TYPE_PLAYER1 && !gSceneGameMain->_cam._CameraMove)
		{
			int frameId = gSceneGameMain->SearchFrame(tblMotion[gSceneGameMain->Chara[i].motId].item[gSceneGameMain->Chara[i].motcnt].frameId);	// モーションのフレームIDを取得
			int playerW = tblFrame[frameId].w;													// プレイヤー画像の幅
			int playerH = tblFrame[frameId].h;													// プレイヤー画像の高さ
			startPos = VGet(
				gSceneGameMain->Chara[i].x - tblFrame[frameId].cx + playerW / 2,	// プレイヤーのX座標を中心に調整		
				gSceneGameMain->Chara[i].y - tblFrame[frameId].cy + playerH / 2,	// プレイヤーのY座標を中心に調整
				0.0f
			);
			break;
		}
	}

	// スティック方向
	float stickX = gPad._m[0]._dirX;								// スティックのX成分
	float stickY = gPad._m[0]._dirY;								// スティックのY成分
	float threshold = 10.0f;										// スティックの倒れ具合の閾値
	float stickLen = sqrtf(stickX * stickX + stickY * stickY);		// スティックの長さ

	// スティックが閾値以上倒されていない場合は予測線を描画しない
	if (stickLen <= threshold)
	{
		return; // 早期リターンで予測線を描画しない
	}

	VECTOR dirVec = VNorm(VGet(stickX, stickY, 0.0f));			// 逆方向

	VECTOR curPos = startPos;		// 現在位置
	VECTOR curDir = dirVec;			// 現在の進行方向
	int tileSize = 64;				// マップチップのサイズ
	int refCount = 0;				// 反射回数
	float bulletRadius = 10.0f;		// 弾の半径（実際の弾と同じサイズ）
	outPoints.push_back(curPos);	// 開始点を追加

	while (refCount < maxRefCount)
	{
		// 線分を進めて壁に当たるまで
		bool hit = false;		// 壁に当たったかどうか
		VECTOR nextPos;			// 次の位置
		VECTOR hitNormal;		// 衝突時の法線
		int steps = 3500;		// 予測線の長さ
		for (int s = 1; s < steps; ++s)
		{
			nextPos = VAdd(curPos, VScale(curDir, (float)s));			// 次の位置を計算

			// 周辺のタイルをチェック（弾の半径を考慮）
			int leftTile = (int)((nextPos.x - bulletRadius) / tileSize);	// 左側のタイル
			int rightTile = (int)((nextPos.x + bulletRadius) / tileSize);	// 右側のタイル
			int topTile = (int)((nextPos.y - bulletRadius) / tileSize);		// 上側のタイル
			int bottomTile = (int)((nextPos.y + bulletRadius) / tileSize);	// 下側のタイル

			// 範囲制限
			leftTile = max(0, leftTile);											// 左端のタイルを0に制限
			rightTile = min(rightTile, gMapData->GetWorldSizeW() / tileSize - 1);	// 右端のタイルを制限
			topTile = max(0, topTile);												// 上端のタイルを0に制限
			bottomTile = min(bottomTile, gMapData->GetWorldSizeH() / tileSize - 1);	// 下端のタイルを制限

			// タイル検索
			for (int ty = topTile; ty <= bottomTile; ty++)
			{
				for (int tx = leftTile; tx <= rightTile; tx++)
				{
					int chipType = gMapData->CheckHitMapChip(tx, ty);			// チップ番号を取得
					int collisionType = gMapData->GetCollisionType(chipType);	// チップの当たり判定タイプを取得
					if (chipType != 0 && collisionType != 4)
					{
						float tileX = tx * tileSize;// タイルの左上X座標
						float tileY = ty * tileSize;// タイルの左上Y座標

						// 円と矩形の当たり判定（弾の半径を使用）
						if (IsHitRectCircle((int)nextPos.x, (int)nextPos.y, (int)bulletRadius,
							tileX, tileY, tileSize, tileSize))
						{
							hit = true;
							// 法線計算（簡易:上下左右のみ）
							float dx = nextPos.x - tx * tileSize - tileSize / 2;
							float dy = nextPos.y - ty * tileSize - tileSize / 2;
							if (fabs(dx) > fabs(dy))
							{
								hitNormal = VGet((dx > 0) ? 1 : -1, 0, 0);
							}
							else
							{
								hitNormal = VGet(0, (dy > 0) ? 1 : -1, 0);
							}
							goto exit_tile_loop;	// 二重ループを抜ける
						}
					}
				}
			}

			// ギミックとの衝突判定を追加
			bool gimmickHit = false;

			for (int g = 0; g < gimmick::MAX_GIMMICK; g++)
			{
				if (!gSceneGameMain->_gimmick.gimmickInfo[g].active || gSceneGameMain->_gimmick.gimmickInfo[g].type == GIMMICK_TYPE_NONE) continue;

				// ギミックの当たり判定矩形を取得
				MYRECT gimmickRect = gSceneGameMain->_gimmick.GetGimmickRect(g);

				// 円と矩形の当たり判定（弾の半径を使用）
				if (IsHitRectCircle((int)nextPos.x, (int)nextPos.y, (int)bulletRadius,
					gimmickRect.x, gimmickRect.y, gimmickRect.w, gimmickRect.h))
				{
					// ギミックが反射可能な場合のみ衝突とする
					if (gSceneGameMain->_gimmick.gimmickInfo[g].canReflect)
					{
						gimmickHit = true;
						hit = true;

						// ギミックとの衝突時の法線を計算
						hitNormal = gSceneGameMain->_gimmick.CalculateReflectionNormal(g, nextPos);
						break;
					}
				}
			}
			if (gimmickHit) break;  // ギミックに当たったらループを抜ける
		}

		exit_tile_loop:					// 二重ループを抜けるためのもの
		outPoints.push_back(nextPos);	// 次の位置を追加
		if (!hit) break;				// 壁に当たらなかったら終了

		// 反射ベクトル
		float dot = VDot(curDir, hitNormal);							// 入射ベクトルと法線の内積
		curDir = VNorm(VSub(curDir, VScale(hitNormal, 2.0f * dot)));	// 反射ベクトルを計算して正規化
		curPos = nextPos;												// 位置を更新
		refCount++;														// 反射回数をカウント
	}
}

void Stick::DrawStickLine(DxLib::MATRIX mView)
{
	// 処理内容があればここに記述
	// 反射予測線の描画（デバッグ用：：必要におうじて）
	for (int i = 0; i < CHARA_MAX; i++)
	{
		if (gSceneGameMain->Chara[i].controlmode == 1)
		{
			if (gSceneGameMain->_reflect.GetLineInfo()._isActive == false && gSceneGameMain->_warpManager._warpInfo._warpPauseActive == false)
			{
				std::vector<VECTOR> reflectLine;			// 反射予測線の頂点リスト
				CalcReflectPredictionLine(reflectLine, 1);	// デバッグ用最大3回反射　１くらいで十分

				SetDrawBlendMode(DX_BLENDMODE_ADD, 255);	// 半透明
				for (size_t i = 1; i < reflectLine.size(); ++i)
				{
					VECTOR p0 = VTransform(reflectLine[i - 1], mView);								// 画面座標に変換
					VECTOR p1 = VTransform(reflectLine[i], mView);									// 画面座標に変換
					DrawLine((int)p0.x, (int)p0.y, (int)p1.x, (int)p1.y, GetColor(255, 255, 0), 2);	// 緑色
				}
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);// 元に戻す
			}
		}
	}
}