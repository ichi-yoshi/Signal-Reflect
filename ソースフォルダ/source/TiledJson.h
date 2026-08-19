#pragma once
#include <string>
#include "TiledMap.h"

namespace tiled {
    TiledMap* CreateMapData(const std::string path, const std::string jsonName);
}
