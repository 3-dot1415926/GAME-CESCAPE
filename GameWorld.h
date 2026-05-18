//负责处理世界

#ifndef GAMEWORLD_H
#define GAMEWORLD_H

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

enum WALLDIRC{
    wall_HO,
    wall_VE
};

enum WorldBlockType{
    BLOCK_WALL,
    BLOCK_ROAD,
    BLOCK_BARRIER_HO,
    BLOCK_BARRIER_VE
};



class GameWorld{
public:
    GameWorld(int visualsize, double breakwall_rate);
    
    void break_random_wall(std::mt19937 &random_world, double breakwallrate);

    void build_wall(std::mt19937 &random_world);
        
    void prim(std::mt19937 &random_world);
    
    const bool set_start(int x, int y);

    const bool set_end(int x, int y);

    void gen_start_end_pair(std::mt19937 &random_world);

    // call by player, caller should verify the pos
    void break_barrier(int blockx, int blocky);

    const std::vector<std::vector<int>> &get_world() const;
    std::vector<std::vector<int>> &get_world_editable();
    const std::vector<std::vector<int>> &get_howall() const;
    const std::vector<std::vector<int>> &get_vewall() const;
    const Pos &get_start();
    const Pos &get_end();
private:
    const int world_size;
    const int visualsize;
    std::vector<std::vector<int>> world{};
    std::vector<std::vector<int>> ho_wall{};//水平墙
    std::vector<std::vector<int>> ve_wall{};//竖直墙

    Pos start{0,0};
    Pos end{0,0};
};

} // namespace gameModule

#endif