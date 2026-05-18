#include "GameMiniMap.h"
#include "GameConfig.h"
#include "GameUtil.h"

namespace gameModule{

using std::vector;
using BasicStructs::Color;
using std::min;

GameMinimap::GameMinimap(const std::vector<std::vector<int>> &world): world(world){
    const int visual_size = (world.size()-1)/2;
    mini_map.reserve(4*visual_size+1);
    for (int j=0; j<=4*visual_size; ++j){
        vector<int> temp(4*visual_size+1,1);
        mini_map.push_back(temp);
    }
    mini_map_color.reserve(36);//36
    for (int j=0; j<36; ++j){
        vector<Color> temp(42, Color{0,0,0});//42
        mini_map_color.push_back(temp);
    }
    show_enemy_clock.set_current_time(999);
    collect_circle_animation_clock.set_current_time(999);
}

void GameMinimap::set_end(const Pos &end){
    this->end = end;
}

void GameMinimap::draw_circle(vector<vector<Color>> &data, int x0, int y0, double r, Color color){
    int width = data[0].size();
    int height = data.size();
    auto draw = [&](int x, int y) {
        if (x >= 0 && x < width && y >= 0 && y < height){
            data[y][x] = color;
        }
    };
    int x = 0;
    int y = -r;
    double p = 0.25-r;
    while (x<-y){
        if (p>0){
            p += 2*(++y);
        }
        p += 2*x+1;
        int x1 = x0-x;
        int x2 = x0+x;
        int y1 = y0-y;
        int y2 = y0+y;
        int a1 = x0-y;
        int a2 = x0+y;
        int b1 = y0+x;
        int b2 = y0-x;
        draw(x1, y1);
        draw(x1, y2);
        draw(x2, y1);
        draw(x2, y2);
        draw(a1, b1);
        draw(a1, b2);
        draw(a2, b1);
        draw(a2, b2);
        ++x;
    }
}

void GameMinimap::build_minimap(){
    for (int y=1; y<world.size()-1; ++y){
        for (int x=1; x<world.size()-1; ++x){
            if (world[y][x]!=BLOCK_WALL){
                mini_map[2*y-1][2*x] = MINIMAP_ROAD;
                mini_map[2*y][2*x] = MINIMAP_ROAD;
                mini_map[2*y][2*x-1] = MINIMAP_ROAD;
                mini_map[2*y][2*x+1] = MINIMAP_ROAD;
                mini_map[2*y+1][2*x] = MINIMAP_ROAD;
                mini_map[2*y-1][2*x-1] = MINIMAP_ROAD;
                mini_map[2*y+1][2*x-1] = MINIMAP_ROAD;
                mini_map[2*y-1][2*x+1] = MINIMAP_ROAD;
                mini_map[2*y+1][2*x+1] = MINIMAP_ROAD;
            }
        }
    }
    for (int y=2; y<world.size()-1; y+=2){
        for (int x=2; x<world.size()-1; x+=2){
            if (world[y][x] == BLOCK_WALL){continue;}
            bool l = (world[y][x-1]==BLOCK_WALL);
            bool r = (world[y][x+1]==BLOCK_WALL);
            bool u = (world[y-1][x]==BLOCK_WALL);
            bool d = (world[y+1][x]==BLOCK_WALL);
            if (l){
                if (u){
                    mini_map[2*y-1][2*x-1] = MINIMAP_WALL;
                }
                if (d){
                    mini_map[2*y+1][2*x-1] = MINIMAP_WALL;
                }
            }
            if (r){
                if (u){
                    mini_map[2*y-1][2*x+1] = MINIMAP_WALL;
                }
                if (d){
                    mini_map[2*y+1][2*x+1] = MINIMAP_WALL;
                }
            }
        }
    }
}

void GameMinimap::update_minimap(){
    Color color, c0, c1;
    int minimapheight = mini_map_color.size();
    int minimapwidth = mini_map_color[0].size();
    double playerwx = (*player_x)*2/static_cast<double>(BLOCK_SIZE);
    double playerwy = (*player_y)*2/static_cast<double>(BLOCK_SIZE);
    double rad = radians((*player_angle)+90);
    for (int j=0; j<minimapheight; ++j){//draw wall
        for (int i=0; i<minimapwidth; ++i){
            double dx = (i-minimapwidth/2.0+0.5)/scale;
            double dy = (j-minimapheight/2.0+0.5)/scale;
            int worldx = std::floor(playerwx+dx*cos(rad)-dy*sin(rad)+1.5);
            int worldy = std::floor(playerwy+dx*sin(rad)+dy*cos(rad)+1.5);
            if (0<=worldy && worldy<=2*(world.size())-2 && 0<=worldx && worldx<=2*(world.size())-2){
                switch (mini_map[worldy][worldx]){
                    case MINIMAP_WALL:
                        color = {255,255,255};
                        break;
                    default:
                        color = {50,50,50};
                }
            }else{
                color = {50,50,50};
            }
            mini_map_color[j][i] = color;
        }
    }

    const int centerx = minimapwidth/2;
    const int centery = minimapheight/2;
    mini_map_color[centery][centerx]     = {255,255,10};//player point rgb(255,255,10)
    mini_map_color[centery-1][centerx]   = {255,255,10};
    mini_map_color[centery-1][centerx-1] = {255,255,10};
    mini_map_color[centery][centerx-1]   = {255,255,10};

    
    
    if (!collect_circle_animation_clock.update_once(1)){// radius_rate = (collect_circle_animation_clock.get_time()+1)/static_cast<double>(collect_circle_animation_clock.get_settime())
        //for (coin)
        const double radius_rate = collect_circle_animation_clock.get_time()/static_cast<double>(collect_circle_animation_clock.get_settime());
        double currentradius = radius_rate*CIRCLE_MAXRADIUS*2.0/BLOCK_SIZE*scale;
        draw_circle(mini_map_color, centerx, centery, currentradius, {240,200,0});//rgb(240, 200, 0)
        //for (Coin &coin: coins){}
    }

    for (const Coin &coin: (*coins)){//draw coin
        auto &[coinx, coiny] = coin.get_pos();
        double dx = coinx*2/static_cast<double>(BLOCK_SIZE)-playerwx;
        double dy = coiny*2/static_cast<double>(BLOCK_SIZE)-playerwy;
        double screenx0 = (dx*cos(rad)+dy*sin(rad))*scale;
        double screeny0 = (dy*cos(rad)-dx*sin(rad))*scale;
        double tx, ty;
        if (screenx0 == 0){
            tx = 1;
        }else{
            tx = (minimapwidth/2.0-0.5)/abs(screenx0);
        }
        if (screeny0 == 0){
            ty = 1;
        }else{
            ty = (minimapheight/2.0-0.5)/abs(screeny0);
        }
        double scale = min(tx, ty);
        double screenx;
        double screeny;
        Color coin_color;
        if (scale>1.0){
            coin_color = {0,255,0};
            screenx = screenx0+minimapwidth/2.0+0.5;
            screeny = screeny0+minimapheight/2.0+0.5;
        }else{
            coin_color = {0,120,0};
            screenx = screenx0*scale+minimapwidth/2.0-0.5;
            screeny = screeny0*scale+minimapheight/2.0-0.5;
        }
        //+minimapheight/2.0-0.5
        if (0<=screenx && screenx<minimapwidth && 0<=screeny && screeny<minimapheight){
            mini_map_color[screeny][screenx] = coin_color;
        }
    }

    if (!show_enemy_clock.update_once(1)){//minimap_show_enemy
        for (const Enemy &enemy: (*enemys)){
            auto &[enemyx, enemyy] = enemy.get_pos();
            double dx = enemyx*2/static_cast<double>(BLOCK_SIZE)-playerwx;
            double dy = enemyy*2/static_cast<double>(BLOCK_SIZE)-playerwy;
            double screenx = (dx*cos(rad)+dy*sin(rad))*scale+minimapwidth/2.0+0.5;
            double screeny = (dy*cos(rad)-dx*sin(rad))*scale+minimapheight/2.0+0.5;
            if (0<=screenx && screenx<minimapwidth && 0<=screeny && screeny<minimapheight){
                mini_map_color[screeny][screenx] = {200,0,0};//rgb(201, 0, 0)
            }
        }
    }

    if (show_exit){//(!wincondition.get_all_coin || collect_coin_counter == total_coin_num){
        //draw exit
        double dx = (end.x * 4 + 1)-playerwx;
        double dy = (end.y * 4 + 1)-playerwy;
        double screenx0 = (dx*cos(rad)+dy*sin(rad))*scale;
        double screeny0 = (dy*cos(rad)-dx*sin(rad))*scale;
        double tx, ty;
        if (screenx0 == 0){
            tx = 1;
        }else{
            tx = (minimapwidth/2.0-0.5)/abs(screenx0);
        }
        if (screeny0 == 0){
            ty = 1;
        }else{
            ty = (minimapheight/2.0-0.5)/abs(screeny0);
        }
        double scale = min(tx, ty);
        double screenx;
        double screeny;
        Color end_color;
        if (scale>1.0){
            scale = 1.0;
            end_color = {237,136,255};
            screenx = screenx0*scale+minimapwidth/2.0+0.5;
            screeny = screeny0*scale+minimapheight/2.0+0.5;
        }else{
            end_color = {181,0,212};
            screenx = screenx0*scale+minimapwidth/2.0-0.5;
            screeny = screeny0*scale+minimapheight/2.0-0.5;
        }
        //+minimapheight/2.0-0.5
        if (0<=screenx && screenx<minimapwidth && 0<=screeny && screeny<minimapheight){
            mini_map_color[screeny][screenx] = end_color;
        }
    }
}

const std::vector<std::vector<BasicStructs::Color>> &GameMinimap::get_minimap_color(){
    return mini_map_color;
}

void GameMinimap::start_show_enemy(){
    show_enemy_clock.reset();
}

void GameMinimap::start_collecting_circle_animation(){
    collect_circle_animation_clock.reset();
}

void GameMinimap::bind_entity(const EntityManager &entityManager){
    coins = &entityManager.get_coins();
    enemys = &entityManager.get_enemys();
    if ((*coins).size() == 0){
        show_exit = true;
    }
}

void GameMinimap::bind_player(const Player &player){
    player_x = &player.get_x();
    player_y = &player.get_y();
    player_angle = &player.get_angle();
}

void GameMinimap::set_show_exit(const bool &flag){
    show_exit = flag;
}
} // namespace gameModule
