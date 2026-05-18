//记录全局常量

#ifndef GAMECONFIG_H
#define GAMECONFIG_H

namespace gameModule{
    constexpr int PROJ_VERSION = 2;
    constexpr int COIN_COLLECT_RADIO_POW_2 = 18;
    constexpr int GAME_WIDTH = 73;
    constexpr int GAME_HEIGHT = 36;
    constexpr int SCREEN_WIDTH = 122;
    constexpr int SCREEN_HEIGHT = 38;
    constexpr int GAME_DX = 1;
    constexpr int GAME_DY = 1;
    constexpr int BLOCK_SIZE = 15;
    
    constexpr int TEXTURE_COIN_NUM = 5;

    constexpr double CIRCLE_MAXRADIUS = 5*BLOCK_SIZE; // ability: range collection

    constexpr double LIGHT_FACTOR = 1.5;
    constexpr double SKYLIGHT_FACTOR = 0.5;

    constexpr double ENEMY_HURT = 0.3;
    constexpr double ENEMY_SPEED = 10;
}

#endif