#include <cmath>
#include "GameRender.h"
#include "GameUtil.h"
#include "GameConfig.h"

#include <numbers>

#include <iostream>

namespace gameModule{

using std::vector;
using std::array;
using std::max;
using std::min;
using std::clamp;

const array<double, 4> Render::cast_point(const Entity *obj) const {
    const double &player_angle = *this->player_angle;
    double dx = obj->get_pos().x-(*player_x);
    double dy = (*player_y)-obj->get_pos().y;
    double vx = -dx*sin(radians(player_angle))-dy*cos(radians(player_angle));
    double vy = dx*cos(radians(player_angle))-dy*sin(radians(player_angle));
    return {dx, dy, vx, vy};
}

const array<double, 4> Render::cast_point(double x, double y) const {
    const double &player_angle = *this->player_angle;
    double dx = x-(*player_x);
    double dy = (*player_y)-y;
    double vx = -dx*sin(radians(player_angle))-dy*cos(radians(player_angle));
    double vy = dx*cos(radians(player_angle))-dy*sin(radians(player_angle));
    return {dx, dy, vx, vy};
}

const vector<array<double, 3>> Render::cast_entity(const Entity *obj) const {//untested
    vector<array<double, 3>> points{};
    array<double, 2> lenth_vec = {-sin(radians(obj->get_ang())), cos(radians(obj->get_ang()))};
    Pos pos_left = {obj->get_pos().x-lenth_vec[0]*obj->get_size()/2.0, obj->get_pos().y-lenth_vec[1]*obj->get_size()/2.0};
    Pos pos_right = {obj->get_pos().x+lenth_vec[0]*obj->get_size()/2.0, obj->get_pos().y+lenth_vec[1]*obj->get_size()/2.0};
    array<double, 4> res_left = cast_point(pos_left.x, pos_left.y);
    array<double, 4> res_right = cast_point(pos_right.x, pos_right.y);
    if (res_left[3] <= 0 && res_right[3] <= 0){
        return points;
    }
    double screen_leftx = res_left[2]*DV/res_left[3]+GAME_WIDTH/2;
    double screen_rightx = res_right[2]*DV/res_right[3]+GAME_WIDTH/2;
    int point_num = max(0, min(static_cast<int>(abs(screen_leftx-screen_rightx)), GAME_WIDTH));
    if (point_num == 0){
        return points;
    }else if (point_num <= 2){
        double ix = pos_left.x+lenth_vec[0]*obj->get_size()/2.0;
        double iy = pos_left.y+lenth_vec[1]*obj->get_size()/2.0;
        array<double, 4> res = cast_point(ix, iy);
        if (res[3]>0){
            points.push_back({res[2], res[3], 0.5});
        }
    }else{
        double total = static_cast<double>(point_num)-1.0;
        for (double i=0; i<point_num; i+=0.5){
            double u = i/total;
            double ix = pos_left.x+(pos_right.x-pos_left.x)*u;
            double iy = pos_left.y+(pos_right.y-pos_left.y)*u;
            array<double, 4> res = cast_point(ix, iy);
            if (res[3]>0){
                points.push_back({res[2], res[3], u});
            }
        }
    }
    return points;
}

void Render::put_color_cache(int x, int y, Color color){
    if (0<=x && x<GAME_WIDTH && 0<=y && y<GAME_HEIGHT*2)
        color_cache[y][x] = color;
}

Render::Render(const int &size): world_size(size){
    color_cache.reserve(GAME_HEIGHT*2);
    for (int i=0; i<GAME_HEIGHT*2; ++i){
        color_cache.emplace_back(GAME_WIDTH, Color{0,0,0});
    }
    color_cache_background = color_cache;
    attack_effect_clock.set_current_time(999);
    collect_effect_clock.set_current_time(999);
}

RGBA Render::BilinearInterpolation(const image &texture, double x, double y){
    int width = texture[0].size();
    int height = texture.size();
    int xi = x;
    int yi = y;
    xi = clamp(xi, 0, width-1);
    yi = clamp(yi, 0, height-1);
    double xj = fmod(x, 1);
    double yj = fmod(y, 1);
    int alpha = texture[yi][xi].a;
    if (alpha == 0)
        return {0,0,0,0};
    else{
        RGBA pixel0 = texture[yi][xi];
        RGBA pixel1 = texture[min(height-1, yi+1)][xi];
        RGBA pixel2 = texture[yi][min(width-1, xi+1)];
        RGBA pixel3 = texture[min(height-1, yi+1)][min(width-1, xi+1)];
        double k0 = (1-xj)*(1-yj);
        double k1 = (1-xj)*yj;
        double k2 = xj*(1-yj);
        double k3 = xj*yj;
        return {static_cast<uint8_t>(round(k0*pixel0.r+k1*(pixel1.a>0?pixel1.r:pixel0.r)+k2*(pixel2.a>0?pixel2.r:pixel0.r)+k3*(pixel3.a>0?pixel3.r:pixel0.r))),
                static_cast<uint8_t>(round(k0*pixel0.g+k1*(pixel1.a>0?pixel1.g:pixel0.g)+k2*(pixel2.a>0?pixel2.g:pixel0.g)+k3*(pixel3.a>0?pixel3.g:pixel0.g))),
                static_cast<uint8_t>(round(k0*pixel0.b+k1*(pixel1.a>0?pixel1.b:pixel0.b)+k2*(pixel2.a>0?pixel2.b:pixel0.b)+k3*(pixel3.a>0?pixel3.b:pixel0.b))),
                static_cast<uint8_t>(alpha)
        };
    }
}

void Render::entity_piece_draw(const Entity *obj, const double &rate, const double &vx, const double &vy, const double &player_z, const double &light){//for test
    //double width = min(obj->get_size()*DV/vy, static_cast<double>(GAME_WIDTH));
    double centerx = vx*DV/vy+GAME_WIDTH/2;
    double centery = GAME_HEIGHT+obj->get_z()+DV/vy-player_z+3;
    //double width = 1;//min(obj->get_size()*DV/vy, static_cast<double>(GAME_WIDTH));
    double height = obj->get_size()*DV/vy*obj->get_img_height()/static_cast<double>(obj->get_img_width());
    int xi_max = round(centerx+0.5);
    int yi_max = round(centery+height/2.0);
    for (int yi=centery-height/2; yi<=yi_max; ++yi){
        //for (int xi=centerx-width/2; xi<xi_max; ++xi){
        int xi = centerx;
        RGBA color = BilinearInterpolation(*(obj->get_image()), (obj->get_img_width()-1)*rate, (yi-centery+height/2)*(obj->get_img_height()-1)/height);
        //set_color_cache_with_mix(xi-1, yi, RGBA{static_cast<uint8_t>(color.r*light), static_cast<uint8_t>(color.g*light), static_cast<uint8_t>(color.b*light), color.a});
        put_color_cache_with_mix(xi, yi, RGBA{static_cast<uint8_t>(color.r*light), static_cast<uint8_t>(color.g*light), static_cast<uint8_t>(color.b*light), color.a});
        put_color_cache_with_mix(xi+1, yi, RGBA{static_cast<uint8_t>(color.r*light), static_cast<uint8_t>(color.g*light), static_cast<uint8_t>(color.b*light), color.a});
        //}
    }
}

void Render::put_color_cache_with_mix(int x, int y, RGBA color){
    if (0<=x && x<GAME_WIDTH && 0<=y && y<GAME_HEIGHT*2){
        double t = color.a/255.0;
        color_cache[y][x] = {static_cast<int>(color.r*t+color_cache[y][x].r*(1-t)),
                             static_cast<int>(color.g*t+color_cache[y][x].g*(1-t)),
                             static_cast<int>(color.b*t+color_cache[y][x].b*(1-t))};
    }
}

void Render::bind_player(const Player &player){
    player_x = &player.get_x();
    player_y = &player.get_y();
    player_z = &player.get_z();
    this->player_angle = &player.get_angle();
}

void Render::bind_world(const GameWorld &gameWorld){
    world = &gameWorld.get_world();
    ho_wall = &gameWorld.get_howall();
    ve_wall = &gameWorld.get_vewall();
}

void Render::bind_entity(const EntityManager &entityManager){
    coins = &entityManager.get_coins();
    enemys = &entityManager.get_enemys();
    barriers = &entityManager.get_barriers();
}

void Render::render(){
    drawevent = {};
    const double player_x = (*this->player_x);
    const double player_y = (*this->player_y);
    const double player_z = (*this->player_z);
    const std::vector<std::vector<int>> &world = *this->world;
    const std::vector<std::vector<int>> &ho_wall = *this->ho_wall;
    const std::vector<std::vector<int>> &ve_wall = *this->ve_wall;
    int player_blockx = player_x / BLOCK_SIZE;
    int player_blocky = player_y / BLOCK_SIZE;
    for (int j=0; j<GAME_WIDTH; ++j){
        double ang0 = (*player_angle) + degrees(atan((j-GAME_WIDTH/2)/DV));
        double k = tan(radians(ang0));
        double reco_dis = world_size*BLOCK_SIZE*3;
        Pos reco_pos{-1,-1};
        int reco_idt{};
        bool reco_rev = false;
        double dirx = cos(radians(ang0));
        if (dirx>0){
            for (int xi=1+player_blockx; xi<2*world_size; ++xi){
                double cal_x = xi*BLOCK_SIZE;
                double cal_y = k*(xi*BLOCK_SIZE-player_x)+player_y;
                int yi = cal_y/BLOCK_SIZE;
                if (0<=yi && yi<=2*world_size-2){
                    if (ve_wall[xi][yi]!=WALL_NULL){
                        double dis = sqrt(pow(player_x-cal_x,2)+pow(player_y-cal_y,2));
                        if (dis<reco_dis){
                            reco_dis = dis;
                            reco_pos = {cal_x, cal_y};
                            reco_idt = ve_wall[xi][yi];
                            reco_rev = (xi%2==0);
                        }
                    }
                }
            }
        }else if (dirx<0){
            for (int xi=player_blockx; xi>-1; xi--){
                double cal_x = xi*BLOCK_SIZE;
                double cal_y = k*(xi*BLOCK_SIZE-player_x)+player_y;
                int yi = cal_y/BLOCK_SIZE;
                if (0<=yi && yi<=2*world_size-2){
                    if (ve_wall[xi][yi]!=WALL_NULL){
                        double dis = sqrt(pow(player_x-cal_x,2)+pow(player_y-cal_y,2));
                        if (dis<reco_dis){
                            reco_dis = dis;
                            reco_pos = {cal_x, cal_y};
                            reco_idt = ve_wall[xi][yi];
                            reco_rev = (xi%2==0);
                        }
                    }
                }
            }
        }
        double diry = sin(radians(ang0));
        if (diry>0){
            for (int yi=1+player_blocky; yi<2*world_size; ++yi){
                double cal_y = yi*BLOCK_SIZE;
                double cal_x = (yi*BLOCK_SIZE-player_y)/k+player_x;
                int xi = cal_x/BLOCK_SIZE;
                if (0<=xi && xi<=2*world_size-2){
                    if (ho_wall[yi][xi]!=WALL_NULL){
                        double dis = sqrt(pow(player_x-cal_x,2)+pow(player_y-cal_y,2));
                        if (dis<reco_dis){
                            reco_dis = dis;
                            reco_pos = {cal_x, cal_y};
                            reco_idt = ho_wall[yi][xi];
                            reco_rev = (yi%2==1);
                        }
                    }
                }
            }
        }else if (diry<0){
            for (int yi=player_blocky; yi>-1; yi--){
                double cal_y = yi*BLOCK_SIZE;
                double cal_x = (yi*BLOCK_SIZE-player_y)/k+player_x;
                int xi = cal_x/BLOCK_SIZE;
                if (0<=xi && xi<=2*world_size-2){
                    if (ho_wall[yi][xi]!=WALL_NULL){
                        double dis = sqrt(pow(player_x-cal_x,2)+pow(player_y-cal_y,2));
                        if (dis<reco_dis){
                            reco_dis = dis;
                            reco_pos = {cal_x, cal_y};
                            reco_idt = ho_wall[yi][xi];
                            reco_rev = (yi%2==1);
                        }
                    }
                }
            }
        }
        if (reco_pos.x==-1 || reco_pos.y==-1){
            reco_dis = world_size*BLOCK_SIZE*3;          // 远距离
            reco_pos = {player_x+cos(radians(ang0))*reco_dis, player_y+sin(radians(ang0))*reco_dis};
            reco_idt = WALL_BASICAL0;                        // 使用基础墙壁纹理
            reco_rev = false;
        }
        if (drawevent.size()==0){
            /*struct DrawEvent{
                double world_x; 
                double world_y;
                double distance;
                double angle;
                unsigned int screen_x;
                int color_id;
                unsigned int event_type;
            };*/
            drawevent.emplace_back(DrawEvent_wall{reco_pos.x, reco_pos.y, reco_dis, ang0, j, reco_idt, reco_rev});
        }else{
            bool nfound = true;
            for (int it=0; it<drawevent.size(); ++it){
                if (drawevent[it].visit(drawevent_get_distance())<=reco_dis){
                    drawevent.insert(drawevent.begin()+it, DrawEvent_wall(reco_pos.x, reco_pos.y, reco_dis, ang0, j, reco_idt, reco_rev));
                    nfound = false;
                    break;
                }
            }
            if (nfound){
                drawevent.emplace_back(DrawEvent_wall{reco_pos.x, reco_pos.y, reco_dis, ang0, j, reco_idt, reco_rev});
            }
        }
    }

    //coins and enemys
    for (const Coin &coin: (*coins)){
        array<double, 4> res = cast_point(&coin);//dx, dy, vx, vy
        if (res[3]<=0){continue;}
        double dis = sqrt(pow(res[0],2)+pow(res[1],2));
        bool found = false;
        for (int it=0; it<drawevent.size(); ++it){
            if (drawevent[it].visit(drawevent_get_distance())>dis){continue;}
            drawevent.insert(drawevent.begin()+it, DrawEvent_entity(res[2], res[3], dis, &coin));
            found = true;
            break;
        }
        if (found){continue;}
        drawevent.emplace_back(DrawEvent_entity{res[2], res[3], dis, &coin});
    }

    for (const Enemy &enemy: (*enemys)){
        array<double, 4> res = cast_point(&enemy);//dx, dy, vx, vy
        if (res[3]!=0){
            if (res[3]>0){
                double dis = sqrt(pow(res[0],2)+pow(res[1],2));
                if (dis>3){
                    bool nfound = true;
                    for (int it=0; it<drawevent.size(); ++it){
                        if (drawevent[it].visit(drawevent_get_distance())<=dis){
                            drawevent.insert(drawevent.begin()+it, DrawEvent_entity(res[2], res[3], dis, &enemy));
                            nfound = false;
                            break;
                        }
                    }
                    if (nfound){
                        drawevent.emplace_back(DrawEvent_entity{res[2], res[3], dis, &enemy});
                    }
                }
            }
        }
    }

    for (const Barrier &barrier: (*barriers)){
        array<double, 4> res = cast_point(&barrier);//dx, dy, vx, vy
        if (res[3]!=0){
            if (res[3]>0){
                double dis = sqrt(pow(res[0],2)+pow(res[1],2));
                if (dis>3){
                    bool nfound = true;
                    for (int it=0; it<drawevent.size(); ++it){
                        if (drawevent[it].visit(drawevent_get_distance())<=dis){
                            drawevent.insert(drawevent.begin()+it, DrawEvent_entity(res[2], res[3], dis, &barrier));
                            nfound = false;
                            break;
                        }
                    }
                    if (nfound){
                        drawevent.emplace_back(DrawEvent_entity{res[2], res[3], dis, &barrier});
                    }
                }
            }
        }
    }
}

void Render::flash_drawevent(){
    const double &player_z = *this->player_z;
    const double &player_angle = *this->player_angle;
    color_cache = color_cache_background;
    double h0 = GAME_HEIGHT-player_z;
    for (int j=GAME_HEIGHT-player_z; j>-1; --j){
        double dy = h0-j+0.0001;
        double depth = (sky_height+player_z/500)*DV/dy;
        for (int x=0; x<GAME_WIDTH; ++x){
            double dx = x-GAME_WIDTH/2.0;
            double worldx0 = depth*dx/DV;
            double texturex = fmod((sin(radians(player_angle))*worldx0-cos(radians(player_angle))*depth-(*player_x)/3)/100, 1.0)*TEXTURE_SIZE;
            double texturey = fmod((sin(radians(player_angle))*depth+cos(radians(player_angle))*worldx0+(*player_y)/3)/100, 1.0)*TEXTURE_SIZE;
            if (texturex<0){
                texturex+=TEXTURE_SIZE;
            }
            if (texturey<0){
                texturey+=TEXTURE_SIZE;
            }
            double light = std::max(0.0, 100.0-depth*SKYLIGHT_FACTOR)/100.0;
            RGBA color = BilinearInterpolation(texture_sky, texturex, texturey);
            put_color_cache(x, j, Color{static_cast<int>(color.r*light), static_cast<int>(color.g*light), static_cast<int>(color.b*light)});
        }
    }
    
    for (auto &i: drawevent){
        if (auto event_ptr = std::get_if<DrawEvent_wall>(&i)){
            double event_rad = radians(event_ptr->angle);
            double d1 = event_ptr->distance*abs(cos(radians(event_ptr->angle-player_angle)));
            double height = max(0.01, WALL_HEIGHT*DV/d1);
            double texture_x = min((fmod((event_ptr->world_x+event_ptr->world_y)/BLOCK_SIZE, 1.0))*TEXTURE_SIZE,static_cast<double>(TEXTURE_SIZE-1));
            if (event_ptr->reverse){
                texture_x = clamp(TEXTURE_SIZE-texture_x,0.0,static_cast<double>(TEXTURE_SIZE));
            }
            double light = max(0.0,99.9-d1*LIGHT_FACTOR)/99.9;
            double beginy = (GAME_HEIGHT*2-height)/2.0-player_z;
            double endy = (height+GAME_HEIGHT*2)/2.0-player_z;
            // int color_offset;
            // if ((event_ptr->color_id & 1) == wall_HO){
            //     color_offset = 0;
            // }else{
            //     color_offset = 30;
            // }
            const image *texture_ptr;
            switch (event_ptr->color_id>>1){
                case WALL_GATE_OPEN:{
                    texture_ptr = &texture_end;
                    break;
                }
                case WALL_GATE_CLOSE:{
                    texture_ptr = &texture_start;
                    break;
                }
                case WALL_BASICAL1:{
                    texture_ptr = &texture_wall1;
                    break;
                }
                default:{
                    texture_ptr = &texture_wall;
                }
            }
            int rbeginy = round(beginy);
            int rendy = round(endy);
            
            for (int j=rbeginy; j<rendy; ++j){
                if (j<0)
                    continue;
                else if (j>=GAME_HEIGHT*2)
                    break;
                else{
                    double texture_y = clamp((j-beginy)/height*TEXTURE_SIZE, 0.0, static_cast<double>(TEXTURE_SIZE-1));//min(max(0.0, (j-beginy)/height*TEXTURE_SIZE), static_cast<double>(TEXTURE_SIZE-1));
                    RGBA color = BilinearInterpolation(*texture_ptr, texture_x, texture_y);
                    double c = color.a/255.0;
                    Color pixel = color_cache[j][event_ptr->screen_x];
                    // put_color_cache(event_ptr->screen_x, j, Color{static_cast<int>(min((color.r+color_offset)*c+pixel.r*(1-c), 255.0)*light),
                    //                                                 static_cast<int>(min((color.g+color_offset)*c+pixel.g*(1-c), 255.0)*light),
                    //                                                 static_cast<int>(min((color.b+color_offset)*c+pixel.b*(1-c), 255.0)*light),
                    //                                                 });
                    put_color_cache(event_ptr->screen_x, j, Color{static_cast<int>(min(color.r*c+pixel.r*(1-c), 255.0)*light),
                                                                  static_cast<int>(min(color.g*c+pixel.g*(1-c), 255.0)*light),
                                                                  static_cast<int>(min(color.b*c+pixel.b*(1-c), 255.0)*light),
                                                                  });
                };
            }
            
            for (int j = rendy; j < GAME_HEIGHT * 2; ++j) {//draw floor
                double t1 = max(0.0001, j-GAME_HEIGHT+player_z);
                double t_wall = max(0.0001, endy-GAME_HEIGHT+player_z);
                double disfloor = event_ptr->distance*(t_wall/t1);
                double dtlenth = disfloor-event_ptr->distance;
                double light = std::max(0.0, 100.0-disfloor*LIGHT_FACTOR)/100.0;
                double worldx = (event_ptr->world_x+dtlenth*cos(event_rad))/BLOCK_SIZE;
                double worldy = (event_ptr->world_y+dtlenth*sin(event_rad))/BLOCK_SIZE;
                double texturex = fmod(worldx, 1.0)*TEXTURE_SIZE;
                double texturey = fmod(worldy, 1.0)*TEXTURE_SIZE;
                if (texturex < 0) {
                    texturex += TEXTURE_SIZE;
                }
                if (texturey < 0) {
                    texturey += TEXTURE_SIZE;
                }
                RGBA color = BilinearInterpolation(texture_floor, texturex, texturey);
                put_color_cache(event_ptr->screen_x, j, Color{static_cast<int>(color.r*light), static_cast<int>(color.g*light), static_cast<int>(color.b*light)});
            }
                            
        }else if (auto event_ptr = std::get_if<DrawEvent_entity>(&i)){
            for (const array<double, 3> &item: cast_entity(event_ptr->obj)){
                entity_piece_draw(event_ptr->obj, item[2], item[0], item[1], player_z, max(0.0,99.9-sqrt(pow(item[0],2)+pow(item[1],2))*2)/99.9);
            }
        }
    }
}

const std::vector<std::vector<BasicStructs::Color>> &Render::get_color_cache(){
    return color_cache;
}

void Render::start_attact_effect(){
    attack_effect_clock.reset();
}

void Render::start_collect_effect(){
    collect_effect_clock.reset();
}

void Render::update_rush_effect(const bool &flag){
    int tick = -1;
    if (flag){
        tick = 1;
    }
    rush_effect_clock.update_once(tick);
}

void Render::show_effect(){
    //玩家奔跑
    if (rush_effect_clock.get_time()>0){
        std::cout << rush_effect_clock.get_time() << std::endl;
        const double alpha = pow(rush_effect_clock.get_time()/static_cast<double>(rush_clock_settime), 0.25);
        //在屏幕上画四条effect边，根据clock用不同的透明度，透明度与clock值反向关系
        for (int y=0; y<GAME_HEIGHT*2; ++y){
            for (int x=0; x<10; ++x){
                RGBA color0 = rush_effect.left[y][x];
                RGBA color1 = rush_effect.right[y][x];
                color0.a *= alpha;
                color1.a *= alpha;
                put_color_cache_with_mix(x, y, color0);
                put_color_cache_with_mix(x+GAME_WIDTH-10, y, color1);
            }
        }
        for (int y=0; y<10; ++y){
            for (int x=10; x<GAME_WIDTH-10; ++x){
                RGBA color0 = rush_effect.up[y][x-10];
                RGBA color1 = rush_effect.down[y][x-10];
                color0.a *= alpha;
                color1.a *= alpha;
                put_color_cache_with_mix(x, y, color0);
                put_color_cache_with_mix(x, y+GAME_HEIGHT*2-10, color1);
            }
        }
    }
    //收集
    if (!collect_effect_clock.update_once(1)){
        const double alpha = sin(std::numbers::pi*collect_effect_clock.get_time()/collect_clock_settime);
        //在屏幕上画四条effect边，根据clock用不同的透明度
        for (int y=0; y<GAME_HEIGHT*2; ++y){
            for (int x=0; x<10; ++x){
                RGBA color0 = collect_effect.left[y][x];
                RGBA color1 = collect_effect.right[y][x];
                color0.a *= alpha;
                color1.a *= alpha;
                put_color_cache_with_mix(x, y, color0);
                put_color_cache_with_mix(x+GAME_WIDTH-10, y, color1);
            }
        }
        for (int y=0; y<10; ++y){
            for (int x=10; x<GAME_WIDTH-10; ++x){
                RGBA color0 = collect_effect.up[y][x-10];
                RGBA color1 = collect_effect.down[y][x-10];
                color0.a *= alpha;
                color1.a *= alpha;
                put_color_cache_with_mix(x, y, color0);
                put_color_cache_with_mix(x, y+GAME_HEIGHT*2-10, color1);
            }
        }
    }
    //玩家受击
    if (!attack_effect_clock.update_once(1)){
        const double alpha = sin(std::numbers::pi*attack_effect_clock.get_time()/attack_clock_settime);
        //在屏幕上画四条effect边，根据clock用不同的透明度
        for (int y=0; y<GAME_HEIGHT*2; ++y){
            for (int x=0; x<10; ++x){
                RGBA color0 = attack_effect.left[y][x];
                RGBA color1 = attack_effect.right[y][x];
                color0.a *= alpha;
                color1.a *= alpha;
                put_color_cache_with_mix(x, y, color0);
                put_color_cache_with_mix(x+GAME_WIDTH-10, y, color1);
            }
        }
        for (int y=0; y<10; ++y){
            for (int x=10; x<GAME_WIDTH-10; ++x){
                RGBA color0 = attack_effect.up[y][x-10];
                RGBA color1 = attack_effect.down[y][x-10];
                color0.a *= alpha;
                color1.a *= alpha;
                put_color_cache_with_mix(x, y, color0);
                put_color_cache_with_mix(x, y+GAME_HEIGHT*2-10, color1);
            }
        }
    }
}

} // namespace gameModule