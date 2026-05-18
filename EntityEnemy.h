//实体

#ifndef ENTITYENEMY_H
#define ENTITYENEMY_H

#include "GameStructs.h"
#include "Entity.h"

namespace gameModule{

using namespace BasicStructs;

class Enemy: public Entity{
public:
    Enemy(Pos pos, double speed, double hurt, const image *imgptr);
    const double get_speed() const;
    void set_small_step(double step);
    const double get_small_step() const;
    void clear_path();
    void set_path(const std::vector<std::array<int, 2>> &new_path);
    const int get_path_lenth();
    const std::array<int, 2> &get_path_end();
    const std::array<int, 2> &step_path();
    void set_target(Pos target);
    void set_target(double world_x, double world_y);
    const Pos &get_target() const;
    void clear_target();
    const bool is_targeted() const;
    const double get_z() const override;
    const double get_hurt() const;
    void set_hurt(double hurt);
private:
    unsigned int state;
    double small_step = 5;
    double speed = 10;
    double hurt = 0.3;
    std::vector<std::array<int, 2>> path{};
    Pos target{-1, -1};
};

}

#endif