//玩家操作

#ifndef GAMEPLAYER_H
#define GAMEPLAYER_H

#include "GameConfig.h"
#include "GameUI.h"
#include "EntityManager.h"

namespace gameModule{

class Player{
public:
    Player(const int &world_size, const double &sensitivity);

    const double &get_x() const;
    const double &get_y() const;
    const double &get_z() const;
    // 提供世界格点坐标
    void set_pos(int worldx, int worldy);
    const double &get_angle() const;
    const double &get_life();
    
    void attacked(const double &hurt);

    int rush(const bool &on);
    void forward(const double &dt_time);
    void rotate(const double &mouse_dx);
    void rotate_angle(const double &ang);
    void stop();
    //走路晃动动画
    void walk_animation();

    int ability_scan();
    int ability_collect();

    void bind_world(const std::vector<std::vector<int>> &world, const std::vector<std::vector<int>> &ho_wall, const std::vector<std::vector<int>> &ve_wall);
    void bind_delete_barrier(std::function<void(const int&, const int&)> func);
    void bind_update_life_bar(std::function<void(const double&)> func);
    void bind_update_energy_bar(std::function<void(const double&)> func);
    void bind_opinfo_warn(std::function<void(std::string)> func);
    void bind_opinfo_info(std::function<void(std::string)> func);
    void bind_opinfo_ok(std::function<void(std::string)> func);
    void bind_rush_effect(std::function<void(const bool&)> func);
private:
    //GameUI &gameUI;
    std::function<void(const int&, const int&)> delete_barrier;
    std::function<void(const double&)> update_life_bar;
    std::function<void(const double&)> update_energy_bar;
    std::function<void(std::string)> update_info_warn;
    std::function<void(std::string)> update_info_info;
    std::function<void(std::string)> update_info_ok;
    const int pointmax;

    const std::vector<std::vector<int>> *world;
    const std::vector<std::vector<int>> *ho_wall;
    const std::vector<std::vector<int>> *ve_wall;

    double pos_x = BLOCK_SIZE*0.5;
    double pos_y = BLOCK_SIZE*0.5;
    double pos_z = 3; // 这是个相对值
    double angle = 0;
    double speed = 15;
    double life = 100;

    double sensitivity_var; // 视角灵敏度

    double small_step = 5.0;

    bool is_rushing = false;
    double energy = 1;
    GameClock rush_timer{42};

    std::function<void(const bool&)> rush_effect;
};

}

#endif