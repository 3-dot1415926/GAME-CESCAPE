#include "EntityEnemy.h"
#include <vector>
#include <array>

namespace gameModule{

using std::vector;
using std::array;
        
Enemy::Enemy(Pos pos, double speed, double hurt, const image *imgptr): Entity(pos, imgptr), speed(speed), hurt(hurt){
    set_z(-1);
    set_size(img_width/3.0);
}

const double Enemy::get_speed() const{
    return speed;
}

void Enemy::set_small_step(double step){
    small_step = step;
}

const double Enemy::get_small_step() const{
    return small_step;
}

void Enemy::clear_path(){
    path.clear();
}

void Enemy::set_path(const vector<array<int, 2>> &new_path){
    path = new_path;
}

const int Enemy::get_path_lenth(){
    return path.size();
}

const array<int, 2> &Enemy::get_path_end(){
    return path.back();
}

const array<int, 2> &Enemy::step_path(){
    const array<int, 2> &next = path.front();
    path.erase(path.begin());
    return next;
}

void Enemy::set_target(Pos target){
    this->target = target;
}

void Enemy::set_target(double world_x, double world_y){
    this->target = {world_x, world_y};
}

const Pos &Enemy::get_target() const {
    return target;
}

void Enemy::clear_target(){
    target = {-1, -1};
}

const bool Enemy::is_targeted() const {
    if (target == Pos{-1, -1}){
        return false;
    }
    return true;
}

const double Enemy::get_z() const {
    return z;
}

const double Enemy::get_hurt() const {
    return hurt;
}

void Enemy::set_hurt(double hurt){
    this->hurt = hurt;
}

} // namespace gameModule
