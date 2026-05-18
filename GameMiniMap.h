// 小地图绘图

#ifndef GAMEMINIMAP_H
#define GAMEMINIMAP_H

#include <vector>
#include "GameStructs.h"
#include "GameConfig.h"
#include "GameWorld.h"
#include "GameClock.h"
#include "EntityManager.h"
#include "Player.h"

namespace gameModule{

enum MiniMapBlockType{
    MINIMAP_ROAD,
    MINIMAP_WALL,
    minimap_player,
    minimap_coin,
    minimap_enemy,
    minimap_barrier
};

class GameMinimap{
public:
    GameMinimap(const std::vector<std::vector<int>> &world);

    void set_end(const Pos &end);

    void draw_circle(std::vector<std::vector<BasicStructs::Color>> &data, int x0, int y0, double r, BasicStructs::Color color);

    void build_minimap();

    void update_minimap();

    const std::vector<std::vector<BasicStructs::Color>> &get_minimap_color();

    void start_show_enemy();
    void start_collecting_circle_animation();

    void set_show_exit(const bool &flag);

    void bind_entity(const EntityManager &entityManager);
    void bind_player(const Player &player);
private:
    const std::vector<std::vector<int>> &world;
    const double *player_x;
    const double *player_y;
    const double *player_angle;
    const std::vector<Coin> *coins;
    const std::vector<Enemy> *enemys;
    Pos end;

    std::vector<std::vector<int>> mini_map{};
    std::vector<std::vector<BasicStructs::Color>> mini_map_color{};
    const double scale = 1.5;

    bool show_exit = false;
    GameClock show_enemy_clock{225};
    GameClock collect_circle_animation_clock{30};
};

} // namespace gameModule

#endif