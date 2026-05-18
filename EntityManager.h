// 处理实体更新

#ifndef ENTITYMANAGER_H
#define ENTITYMANAGER_H

#include <cmath>
#include "file_reader.h"
#include "GameConfig.h"
#include "GameUtil.h"
#include "GameWorld.h"
#include "EntityCoin.h"
#include "EntityEnemy.h"
#include "EntityBarrier.h"
#include "Player.h"

namespace gameModule{

struct Node_for_Astar{
    int h;
    int g;
    int nodex;
    int nodey;
    Node_for_Astar(int h, int g, int nodex, int nodey);
    bool operator<(const Node_for_Astar &other) const;
};

class Player;

class EntityManager{
public:
    EntityManager(GameWorld &gameWorld, std::mt19937 &random);

    void enemy_move_to_target(Enemy &enemy, const double &target_x, const double &target_y, const double &dt_time);
    bool enemy_search_path(Enemy &enemy, int targetx, int targety);
    void enemy_wander(Enemy &enemy, const double &dt_time);
    void enemy_update(Player &player, const double &dt_time);
    void coin_update(const Pos &player_pos);

    void find_available_points(const Pos &start, const Pos &end);
 
    void gen_coins(std::mt19937 &random_world, int n=-1);
    
    void gen_enemys(std::mt19937 &random_world, int n=-1);

    void gen_barriers(std::mt19937 &random_world, int n=-1);

    void gen_entities(const Pos &start, const Pos &end, const int coin_num, const int enemy_num, const int barrier_num);

    /**
     * @brief find a entity-barrier at {worldx, worldy} and delete it.
     * 
     * @param worldx 世界坐标x
     * @param worldy 世界坐标y
     * @return bool: if found
     */
    bool delete_barrier(int worldx, int worldy);

    const std::vector<Coin> &get_coins() const;
    const std::vector<Enemy> &get_enemys() const;
    const std::vector<Barrier> &get_barriers() const;

    void start_range_collect();

    const int &get_collect_coin_num();
    const int &get_total_coin_num();
    void update_collect_info(const int &current_coin_num, const int &total_coin_num);

    void bind_opinfo_ok(std::function<void(std::string)> func);
    void bind_opinfo_error(std::function<void(std::string)> func);
    void bind_update_collection_bar(std::function<void(const double&)> func);
    void bind_minimap_show_exit(std::function<void(const bool&)> func);
    void bind_attack_effect(std::function<void()> func);
    void bind_collect_effect(std::function<void()> func);
private:
    const image texture_enemy = filereader::BMPreader("bmps/e2.bmp");
    const std::array<image, TEXTURE_COIN_NUM> texture_coins = {filereader::BMPreader("bmps/coin0.bmp"),
                                                               filereader::BMPreader("bmps/coin1.bmp"),
                                                               filereader::BMPreader("bmps/coin2.bmp"),
                                                               filereader::BMPreader("bmps/coin3.bmp"),
                                                               filereader::BMPreader("bmps/coin4.bmp")};
    const image texture_barrier = filereader::BMPreader("bmps/barrier1.bmp");

    GameWorld& gameWorld;
    const int world_size;
    std::mt19937 &random;

    std::vector<Pos> available_points{};

    std::vector<Coin> coins{};
    int collect_coin_counter = 0;
    int total_coin_num = 0;
    std::vector<Enemy> enemys{};
    std::vector<Barrier> barriers{};

    GameClock collect_circle_radius_clock{30};
    GameClock enemy_hit_timer{15};

    std::function<void(std::string)> update_opinfo_ok;
    std::function<void(std::string)> update_opinfo_error;
    std::function<void(const double&)> update_collection_bar;
    std::function<void(const bool&)> minimap_show_exit;
    std::function<void()> attack_effect;
    std::function<void()> collect_effect;
    //std::function<void(const int&, const int&)> update_collect_info;
};

}

#endif