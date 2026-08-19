// 「source/include」 をプロジェクトのプロパティ「追加のインクルードディレクトリ」に追加しておく

#include <string>
#include <fstream>
#include "nlohmann/json.hpp"
#include "TiledMap.h"

namespace tiled {
    void SetTiledLayer(TiledMap& tiledMap, const nlohmann::json layers);
    void SetTiledTileset(TiledMap& tiledMap, const nlohmann::json tilesets, const std::string path);

    TiledMap* CreateMapData(const std::string path, const std::string jsonName) {
        std::ifstream file(path + jsonName); // string は + で合成出来る
        nlohmann::json json;
        file >> json;

        TiledMap* tiledMap = new TiledMap();

        // この記述で取得出来るのは基本型
        json.at("width").get_to(tiledMap->width);
        json.at("height").get_to(tiledMap->height);
        json.at("tilewidth").get_to(tiledMap->tilewidth);
        json.at("tileheight").get_to(tiledMap->tileheight);

        // 基本型以外のプロパティは nlohmann::json にして、基本型になるまで掘り下げていく
        SetTiledLayer(*tiledMap, json.at("layers"));
        SetTiledTileset(*tiledMap, json.at("tilesets"), path);

        return tiledMap;
    }

    void SetTiledLayer(TiledMap& tiledMap, const nlohmann::json layers) {
        // 配列は範囲 For で処理出来る
        for (auto& layer : layers) {

            // layer[] に"data" があるか？
            if (layer.find("data") != layer.end()) {
                // マップ配列があるレイヤー
                TiledLayer* tiledLayer = new TiledLayer();

                layer.at("width").get_to(tiledLayer->width);
                layer.at("height").get_to(tiledLayer->height);

                nlohmann::json data = layer.at("data");

                // 基本型の配列は直接値になる
                for (auto& value : data) {
                    tiledLayer->data.push_back(value);
                }

                // カスタムプロパティ対応
                if (layer.find("properties") != layer.end()) {
                    // カスタムプロパティがあった
                    nlohmann::json properties = layer.at("properties");
                    for (auto& property : properties) {
                        std::string name;
                        property.at("name").get_to(name);

                        if (name == "layerNo") {
                            property.at("value").get_to(tiledLayer->layerNo);
                        }
                    }
                }


                tiledMap.layers.push_back(*tiledLayer);

                delete tiledLayer;
            }


            // layer[] に"objects" があるか？
            if (layer.find("objects") != layer.end()) {
                // オブジェクト配列があるレイヤー
                nlohmann::json objs = layer.at("objects");
                for (auto& obj : objs) {
                    TiledObject* tiledObject = new TiledObject();
                    obj.at("x").get_to(tiledObject->x);
                    obj.at("y").get_to(tiledObject->y);
                    obj.at("width").get_to(tiledObject->width);
                    obj.at("height").get_to(tiledObject->height);
                    obj.at("class").get_to(tiledObject->className);

                    // カスタムプロパティ対応
                    if (obj.find("properties") != obj.end()) {
                        // カスタムプロパティがあった
                        nlohmann::json properties = obj.at("properties");
                        for (auto& property : properties) {
                            std::string name;
                            property.at("name").get_to(name);

                            if (name == "arrow") {
                                property.at("value").get_to(tiledObject->arrow);
                            }
                            else if (name == "move_x") {
                                property.at("value").get_to(tiledObject->move_x);
                            }
                            else if (name == "move_y") {
                                property.at("value").get_to(tiledObject->move_y);
                            }
                            else if (name == "moveframes") {
                                property.at("value").get_to(tiledObject->moveframes);
							}
                        }
                    }

                    tiledMap.objects.push_back(*tiledObject);
                    delete tiledObject;
                }
            }
        }
    }

    void SetTiledTileset(TiledMap& tiledMap, const nlohmann::json tilesets, const std::string path) {
        // 配列は範囲 For で処理出来る
        for (auto& tileset : tilesets) {
            TiledTileset* tiledTileset = new TiledTileset();

            // tilesets[] に "source" があるか？
            if (tileset.find("source") != tileset.end()) {
                // タイルセットファイルが別にあるので、それを読み込む
                tileset.at("firstgid").get_to(tiledTileset->firstgid);
                tileset.at("source").get_to(tiledTileset->source);

                if (!tiledTileset->source.empty()) {
                    // string は + で合成出来る
                    std::ifstream tilesetFile(path + tiledTileset->source);
                    nlohmann::json tilesetJson;
                    tilesetFile >> tilesetJson;

                    tilesetJson.at("image").get_to(tiledTileset->image);
                    tilesetJson.at("imagewidth").get_to(tiledTileset->imagewidth);
                    tilesetJson.at("imageheight").get_to(tiledTileset->imageheight);
                    tilesetJson.at("tilewidth").get_to(tiledTileset->tilewidth);
                    tilesetJson.at("tileheight").get_to(tiledTileset->tileheight);
                    tilesetJson.at("tilecount").get_to(tiledTileset->tilecount);
                    tilesetJson.at("columns").get_to(tiledTileset->columns);
                }
            }

            // tilesets[] に "image" があるか？
            if (tileset.find("image") != tileset.end()) {
                // タイルセット情報が含まれているので、それをセットする
                tileset.at("image").get_to(tiledTileset->image);
                tileset.at("imagewidth").get_to(tiledTileset->imagewidth);
                tileset.at("imageheight").get_to(tiledTileset->imageheight);
                tileset.at("tilewidth").get_to(tiledTileset->tilewidth);
                tileset.at("tileheight").get_to(tiledTileset->tileheight);
                tileset.at("tilecount").get_to(tiledTileset->tilecount);
                tileset.at("columns").get_to(tiledTileset->columns);
            }

            tiledMap.tilesets.push_back(*tiledTileset);

            delete tiledTileset;
        }
    }
}
