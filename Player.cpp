#include "Player.h"
#include "GameUtil.h"
#include "GameWorld.h"
#include <cmath>

namespace gameModule{

using std::function;
using std::vector;
using std::max;

Player::Player(const int &world_size, const double &sensitivity): pointmax(2*world_size-1), sensitivity_var(sensitivity){
    //
}

void Player::bind_delete_barrier(function<void(const int&, const int&)> func){
    delete_barrier = std::move(func);
}

void Player::bind_update_life_bar(function<void(const double&)> func){
    update_life_bar = std::move(func);
}

void Player::bind_world(const std::vector<std::vector<int>> &world, const std::vector<std::vector<int>> &ho_wall, const std::vector<std::vector<int>> &ve_wall){
    this->world = &world;
    this->ho_wall = &ho_wall;
    this->ve_wall = &ve_wall;
}

const double &Player::get_x() const {
    return pos_x;
}

const double &Player::get_y() const {
    return pos_y;
}

const double &Player::get_z() const {
    return pos_z;
}

void Player::set_pos(int worldx, int worldy){
    pos_x = (worldx*2+0.5)*BLOCK_SIZE; // player_x = (start.x*2+0.5)*BLOCK_SIZE;
    pos_y = (worldy*2+0.5)*BLOCK_SIZE; // player_y = (start.y*2+0.5)*BLOCK_SIZE;
}

const double &Player::get_angle() const {
    return angle;
}

void Player::attacked(const double &hurt){
    if (life>hurt){
        life -= hurt;
        //gameUI.info_player_be_hit(life);
    }else{
        life = 0;
    }
    update_life_bar(life);
}

const double &Player::get_life(){
    return life;
}

void Player::rotate(const double &mouse_dx){
    angle += mouse_dx/500.0*sensitivity_var;
    if (angle>360 || angle<0){
        angle = fmod(angle,360);
    }
}

void Player::rotate_angle(const double &ang){
    angle += ang;
    if (angle>360 || angle<0){
        angle = fmod(angle,360);
    }
}

void Player::forward(const double &dt_time){
    double dtx = cos(radians(angle))/small_step;
    double dty = sin(radians(angle))/small_step;
    double tempx = pos_x;
    double tempy = pos_y;
    double im = small_step*dt_time*speed;
    const double collide_distance = BLOCK_SIZE/10.0;
    for (int i=0; i<im; ++i){
        double newx = tempx+dtx;
        double newy = tempy+dty;
        int blockx = newx/BLOCK_SIZE;
        int blocky = newy/BLOCK_SIZE;
        int blockx2 = newx/(BLOCK_SIZE/2);
        int blocky2 = newy/(BLOCK_SIZE/2);
        //角落检测
        bool corner_dx = newx>(blockx*BLOCK_SIZE+BLOCK_SIZE/2);
        bool corner_dy = newy>(blocky*BLOCK_SIZE+BLOCK_SIZE/2);
        int cornerx = blockx+corner_dx;
        int cornery = blocky+corner_dy;
        if (0<cornerx && cornerx<pointmax && 0<cornery && cornery<pointmax){
            if (corner_dx==0){
                if (corner_dy==0){
                    if ((*ho_wall)[cornery][cornerx-1]!=WALL_NULL && (*ve_wall)[cornerx][cornery-1]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<collide_distance){
                            if (dx<dy)
                                newy = BLOCK_SIZE*blocky+collide_distance;
                            else
                                newx = BLOCK_SIZE*blockx+collide_distance;
                        }
                    }
                }else{
                    if ((*ho_wall)[cornery][cornerx-1]!=WALL_NULL && (*ve_wall)[cornerx][cornery]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<collide_distance){
                            if (dx<dy)
                                newy = BLOCK_SIZE*(blocky+1)-collide_distance;
                            else
                                newx = BLOCK_SIZE*blockx+collide_distance;
                        }
                    }
                }
            }else{
                if (corner_dy==0){
                    if ((*ho_wall)[cornery][cornerx]!=WALL_NULL && (*ve_wall)[cornerx][cornery-1]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<collide_distance){
                            if (dx<dy)
                                newy = BLOCK_SIZE*blocky+collide_distance;
                            else
                                newx = BLOCK_SIZE*(blockx+1)-collide_distance;
                        }
                    }
                }else{
                    if ((*ho_wall)[cornery][cornerx]!=WALL_NULL && (*ve_wall)[cornerx][cornery]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<collide_distance){
                            if (dx<dy)
                                newy = BLOCK_SIZE*(blocky+1)-collide_distance;
                            else
                                newx = BLOCK_SIZE*(blockx+1)-collide_distance;
                        }
                    }
                }
            }
        }
        if (blockx<0 || blockx>=pointmax || blocky<0 || blocky>=pointmax){break;}
        if ((*ho_wall)[blocky][blockx]!=WALL_NULL && newy-BLOCK_SIZE*blocky<collide_distance){
            newy = collide_distance+BLOCK_SIZE*blocky;
        }else if ((*ho_wall)[blocky+1][blockx]!=WALL_NULL && BLOCK_SIZE*(blocky+1)-newy<collide_distance){
            newy = BLOCK_SIZE*(blocky+1)-collide_distance;
        }
        if ((*ve_wall)[blockx][blocky]!=WALL_NULL && newx-BLOCK_SIZE*blockx<collide_distance){
            newx = collide_distance+BLOCK_SIZE*blockx;
        }else if ((*ve_wall)[blockx+1][blocky]!=WALL_NULL && BLOCK_SIZE*(blockx+1)-newx<collide_distance){
            newx = BLOCK_SIZE*(blockx+1)-collide_distance;
        }
        if ((*world)[blocky+1][blockx+1] == BLOCK_BARRIER_HO){
            double py = BLOCK_SIZE*(blocky)+BLOCK_SIZE/2.0;
            double now_distancey = newy-py;
            if (abs(now_distancey)<collide_distance*4){
                if (is_rushing){
                    delete_barrier(blockx+1, blocky+1);
                }else{
                    newy = py + copysign(collide_distance*4, now_distancey);
                }
            }
        }else if ((*world)[blocky+1][blockx+1] == BLOCK_BARRIER_VE){
            double px = BLOCK_SIZE*(blockx)+BLOCK_SIZE/2.0;
            double now_distancex = newx-px;
            if (abs(now_distancex)<collide_distance*4){
                if (is_rushing){
                    delete_barrier(blockx+1, blocky+1);
                    //update_opinfo(str2Pixel(split_str("[ OK ]通道已打通"),info_ok,info_background));
                }else{
                    newx = px + copysign(collide_distance*4, now_distancex);
                }
            }
        }
        tempx = newx;
        tempy = newy;
    }
    pos_x = tempx;
    pos_y = tempy;
}

void Player::walk_animation(){
    if (is_rushing){
        pos_z = 3+2*sin(radians(8*rush_timer.update_and_get_time()));
        speed = 30;
    }else{
        pos_z = 3+sin(radians(8*rush_timer.update_and_get_time()));
        speed = 15;
    }
}

void Player::bind_update_energy_bar(function<void(const double&)> func){
    update_energy_bar = std::move(func);
}

void Player::bind_opinfo_warn(std::function<void(std::string)> func){
    update_info_warn = std::move(func);
}

void Player::bind_opinfo_info(std::function<void(std::string)> func){
    update_info_info = std::move(func);
}

void Player::bind_opinfo_ok(std::function<void(std::string)> func){
    update_info_ok = std::move(func);
}

int Player::rush(const bool &on){
    int energy_usage = 0;
    if (on){
        if (energy>0){
            is_rushing = true;
            energy -= 0.03;
            energy_usage = 0.03;
            if (energy<0){
                update_info_warn("[WARN]能量耗尽!");
            }
            update_energy_bar(max(0.0, energy));
        }else{
            is_rushing = false;
        }
    }else{
        is_rushing = false;
        if (energy<1){
            energy += 0.0166;
            if (energy>1){
                energy = 1;
            }
            update_energy_bar(max(0.0, energy));
        }
    }
    rush_effect(is_rushing);
    return energy_usage;
}

void Player::stop(){
    rush_timer.reset();
    pos_z = 3;
}

int Player::ability_scan(){
    int energy_usage = 0;
    if (energy == 1){
        energy = -2;
        energy_usage += 3;
        update_info_info("$> scan");
        update_info_ok("[ OK ]扫描器启动");
        // update_opinfo(str2Pixel(split_str(),info_info,info_background));
        // update_opinfo(str2Pixel(split_str(),info_ok,info_background));
    }
    return energy_usage;
}

int Player::ability_collect(){
    int energy_usage = 0;
    if (energy == 1){
        energy = -9;
        energy_usage += 10;
        update_info_info("$> fetch");
        update_info_ok("[ OK ]开始范围捕获");
        // update_opinfo(str2Pixel(split_str("$> fetch"),info_info,info_background));
        // update_opinfo(str2Pixel(split_str("[ OK ]开始范围捕获"),info_ok,info_background));
    }
    return energy_usage;
}

void Player::bind_rush_effect(std::function<void(const bool&)> func){
    rush_effect = std::move(func);
}

} // namespace gameModule