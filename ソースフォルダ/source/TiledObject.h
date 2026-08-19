#pragma once
#include <vector>
#include <string>

namespace tiled {

    class TiledObject {
    public:
        TiledObject() { width = 0; height = 0; x = 0; y = 0; className = ""; }
        virtual ~TiledObject() {}

        int x, y;
        int width;
        int height;
        std::string className;

        // カスタムプロパティ
        int arrow;

        //ギミック
		int move_x;//移動量X
		int move_y;//移動量Y

		int moveframes;//移動フレーム数
    };
}
