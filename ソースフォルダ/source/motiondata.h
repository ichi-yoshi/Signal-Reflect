#pragma once	// .hの先頭に記述。#includeでこのファイルを何度読み込みしても、1度しか読み込まない


// キャラクタ動作テーブル
struct CHARA_MOTION_ITEM {
	int		frameId;	// 表示したいフレームID
	int		frameCnt;	// 何フレーム表示するか
	int		mx, my;		// 表示中、1フレームあたり移動する値
};

// １モーションあたり、モーションアイテムをいくつまで書けるか
#define	CHARA_MOTION_ITEM_MAX	300

// モーションアイテム用コマンド。frameId に指定して使う。frameIdと重複してはいけない
// コマンドはフレーム終了時に処理されるため、最初のフレームには指定できない仕様
#define	CHARA_MOTION_CMD_LOOP		1	// モーションをループする(frameCntにモーションindex指定)
#define	CHARA_MOTION_CMD_MOTION		2	// 別のモーションへ(frameCntにモーション番号指定)
#define	CHARA_MOTION_CMD_PLAYSE		3	// 効果音再生(frameCntにSE_xxxx)
#define	CHARA_MOTION_CMD_END		4	// モーション終了（エフェクト削除用）

struct CHARA_MOTION {
	int		mirror_lr;	// 左右反転するなら1, しないなら0
	CHARA_MOTION_ITEM	item[CHARA_MOTION_ITEM_MAX];
};

// モーション番号。0番からの通し番号であること
// プレイヤー用
#define	MOTION_R_STAND		0
#define	MOTION_L_STAND		1
#define	MOTION_R_RUN		2
#define	MOTION_L_RUN		3
#define	MOTION_R_CHARGE		4
#define	MOTION_L_CHARGE		5
#define	MOTION_R_DOWN		6
#define	MOTION_L_DOWN		7
#define	MOTION_R_JUMP_DOWN	8
#define	MOTION_L_JUMP_DOWN	9



// 敵移動
#define	MOTION_ENEMY_WALK		10
#define MOTION_ENEMY_WALK_L 	11
#define MOTION_ENEMY2_WALK		12
#define MOTION_ENEMY2_WALK_L    13

//プレイヤーエフェクト
#define MOTION_EFFECT_REFLECT   14
#define MOTION_EFFECT_MOVE      15
#define MOTION_EFFECT_CHARGE    16

//移動床1
#define MOTION_GIMMICK1_MOVE		17
//移動床2
#define MOTION_GIMMICK2_MOVE		18

//ワープホール
#define MOTION_ITEM_WARPHOLE	19
#define MOTION_ITEM_WARPHOLE_OUT 20

//敵1行動
#define MOTION_ENEMY_ATTACK_R     21
#define MOTION_ENEMY_ATTACK_L	  22
#define MOTION_ENEMY_BREAK_R      23
#define MOTION_ENEMY_BREAK_L      24

//敵2行動
#define MOTION_ENEMY2_ATTACK_CHARGE_R    25
#define MOTION_ENEMY2_ATTACK_CHARGE_L    26
#define MOTION_ENEMY2_ATTACK_R    27
#define MOTION_ENEMY2_ATTACK_L    28
#define MOTION_ENEMY2_STAN_R  29
#define MOTION_ENEMY2_STAN_L  30

//敵1エフェクト
#define MOTION_ENEMY_ATTACK_EFFECT_R   31
#define MOTION_ENEMY_ATTACK_EFFECT_L   32
#define MOTION_ENEMY_BREAK_EFFECT_R    33
#define MOTION_ENEMY_BREAK_EFFECT_L    34


//敵2エフェクト
#define MOTION_ENEMY2_ATTACK_CHARGE_EFFECT_R   35
#define MOTION_ENEMY2_ATTACK_CHARGE_EFFECT_L   36
#define MOTION_ENEMY2_ATTACK_BULLET_EFFECT    37
#define MOTION_ENEMY2_STAN_EFFECT_R   38
#define MOTION_ENEMY2_STAN_EFFECT_L   39

#define MOTION_GLASS_BREAK  40

#define MOTION_ENEMY2_CHARGE_EFFECT_R 41
#define MOTION_ENEMY2_CHARGE_EFFECT_L 42

extern struct CHARA_MOTION tblMotion[];
