//负责游戏数据读写

#ifndef GAMEDATAIO_H
#define GAMEDATAIO_H

#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include <windows.h>

#include "GameStructs.h"

namespace gameModule{

#pragma pack(push, 1)

struct GlobalConfig{
    uint32_t magic;             // 标识符号
    uint32_t version;           // 版本号
    uint32_t bgm;               // 背景音乐大小
    uint32_t sound;             // 音效大小
    uint32_t sensitivity;       // 鼠标敏感度
    uint8_t  firstplay;         // bool值, 是否首次启动
};
#pragma pack(pop)

bool verify_worldname(const std::vector<std::string> &name);

bool load_globalconfig(GlobalConfig &config);

bool save_globalconfig(const GlobalConfig &config);

bool load_game_initializer(GameInit &initializer, const std::string &filename);

bool save_game_initializer(const GameInit &initializer, std::string filename);

bool update_game_initializer(const GameInit &initializer, std::string filename);

bool update_worlds_data(std::vector<std::pair<std::string, GameInit>> &worlds_data);

}

#endif