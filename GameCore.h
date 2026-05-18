//核心流程

#ifndef GAMECORE_H
#define GAMECORE_H

#include <string>
#include "ui.h"
#include "GameStructs.h"
#include "GameConfig.h"
#include "GameDataIO.h"
#include "GameWorld.h"
#include "GameDataIO.h"
#include "GameRender.h"
#include "GameMiniMap.h"
#include "GameUI.h"
#include "GameUtil.h"
#include "GameClock.h"
#include "EntityManager.h"
#include "Player.h"

namespace gameModule{
    
class Game{
public:
    Game(EasyTUI::UI &ui, const GlobalConfig &config, const std::string &worldname, const int size, 
         unsigned int worldseed=0, unsigned int runtimeseed=0, double breakwallrate=0.3, 
         WinCondition wincondition={true,true,false}, int gametime=10800,
         int startx=-1, int starty=-1, int endx=-1, int endy=-1, 
         int coin_num=-1, int enemy_num=-1, int barrier_num=-1);
    
    int run();

    int check_win();
    
    void build_settlementdata(GameState state);

    const SettlementData &get_settlementdata();

    void bind_controls(const int &page_id);

private:
    std::mt19937 runtime_random;
    std::mt19937 genworld_random;
    GameUI gameUI;
    GameWorld gameWorld;
    GameMinimap gameMinimap;
    Render render;
    EntityManager entityManager;
    WinCondition wincondition;
    Player player;
    SettlementData settlementdata;

    std::chrono::_V2::steady_clock::time_point last_time = std::chrono::steady_clock::now();
    std::chrono::duration<double> delta;
    double dt_time;

    double energy_usage = 0;

    GameClock gametime_clock;
};

} // namespace gameModule

#endif