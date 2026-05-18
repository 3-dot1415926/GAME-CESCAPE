//定义Game全局结构

#ifndef GAMESTRUCTS_H
#define GAMESTRUCTS_H

#include "basic_structs.h"

namespace gameModule{
    
#pragma pack(push, 1)

struct GameInit{
    uint32_t magic;             // 标识符号
    uint32_t version;           // 版本号
    uint32_t worldsize;         // 世界大小
    uint32_t worldseed;         // 世界种子
    uint32_t runtimeseed;       // 运行种子
    uint32_t gametime;          // 关卡限时
    uint32_t coin_num;          // 生成Coin数
    uint32_t enemy_num;         // 生成Enemy数
    uint32_t barrier_num;       // 生成Barrier数
    uint32_t starttimes;        // 游玩次数
    uint32_t wintimes;          // 胜利次数
    double   breakwall_rate_max;// 最大破墙比例
    uint8_t  wincondition;      // 获胜条件
    uint64_t created_time;      // 创建时间
};

#pragma pack(pop)

struct Pos{
    double x, y;
    const bool operator==(const Pos &other) const{
        return x==other.x && y==other.y;
    }
};

struct WinCondition{
    //true若需要到达终点
    bool arrive_at_end;
    //true若需要收集全部Coin
    bool get_all_coin;
    //true若时间结束自动获胜
    bool timeout;
};

enum GameState{
    GAME_CONTINUE,
    GAME_WIN,
    GAME_LOSE,
    GAME_TIMEOUT
};

enum WallType{
    WALL_NULL = -1,
    WALL_BASICAL0,
    WALL_BASICAL1,
    WALL_GATE_OPEN,
    WALL_GATE_CLOSE
};

}

#endif