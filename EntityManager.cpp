#include "EntityManager.h"

namespace gameModule{

using std::min;
using std::max;
using std::array;
using std::vector;
using std::ostringstream;

Node_for_Astar::Node_for_Astar(int h, int g, int nodex, int nodey): h(h), g(g), nodex(nodex), nodey(nodey) {}

bool Node_for_Astar::operator<(const Node_for_Astar &other) const{
    int f = h+g;
    int otherf = other.g + other.h;
    if (f<otherf){
        return false;
    }else if (f==otherf){
        return g>other.g;
    }else{
        return true;
    }
}

EntityManager::EntityManager(GameWorld &gameWorld, std::mt19937 &random): gameWorld(gameWorld), world_size((gameWorld.get_world().size()-1)/2), random(random){
    collect_circle_radius_clock.set_current_time(999);
}

void EntityManager::bind_opinfo_error(std::function<void(std::string)> func){
    update_opinfo_error = std::move(func);
}

void EntityManager::bind_opinfo_ok(std::function<void(std::string)> func){
    update_opinfo_ok = std::move(func);
}

void EntityManager::bind_update_collection_bar(std::function<void(const double&)> func){
    update_collection_bar = std::move(func);
}

void EntityManager::bind_attack_effect(std::function<void()> func){
    attack_effect = std::move(func);
}

void EntityManager::enemy_move_to_target(Enemy &enemy, const double &target_x, const double &target_y, const double &dt_time){
    const auto &ho_wall = gameWorld.get_howall();
    const auto &ve_wall = gameWorld.get_vewall();
    const auto &world = gameWorld.get_world();
    enemy.set_ang(degrees(atan2(target_y-enemy.get_pos().y, target_x-enemy.get_pos().x)));
    double dtx = cos(radians(enemy.get_ang()))/enemy.get_small_step();
    double dty = sin(radians(enemy.get_ang()))/enemy.get_small_step();
    double tempx = enemy.get_pos().x;
    double tempy = enemy.get_pos().y;
    double steps = min(10.0, enemy.get_small_step()*enemy.get_speed()*dt_time);
    int pointmax = 2*world_size-1;
    double collide_distance = BLOCK_SIZE/10.0;
    for (int i=0; i<steps; ++i){
        double newx = tempx + dtx;
        double newy = tempy + dty;
        for (Enemy &other: enemys){
            if (&other != &enemy){
                double dt_rad = atan2(newy-other.get_pos().y, other.get_pos().x-newx);
                double othx = cos(dt_rad);
                double othy = sin(dt_rad);
                double distance = pow(other.get_pos().x-newx,2) + pow(other.get_pos().y-newy,2);
                if (othx*dtx+othy*dty>0 && distance<9){
                    Pos opos = other.get_pos();
                    other.set_pos({opos.x+dty, opos.y+dtx});
                    newx -= dty;
                    newy -= dtx;
                }
            }
        }
        int blockx = newx/BLOCK_SIZE;
        int blocky = newy/BLOCK_SIZE;
        bool corner_dx = newx>(blockx*BLOCK_SIZE+BLOCK_SIZE/2);
        bool corner_dy = newy>(blocky*BLOCK_SIZE+BLOCK_SIZE/2);
        int cornerx = blockx+corner_dx;
        int cornery = blocky+corner_dy;
        if (0<cornerx && cornerx<pointmax && 0<cornery && cornery<pointmax){
            if (corner_dx==0){
                if (corner_dy==0){
                    if (ho_wall[cornery][cornerx-1]!=WALL_NULL && ve_wall[cornerx][cornery-1]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<BLOCK_SIZE/5.0){
                            if (dx<dy)
                                newy = BLOCK_SIZE*blocky+BLOCK_SIZE/5.0;
                            else
                                newx = BLOCK_SIZE*blockx+BLOCK_SIZE/5.0;
                        }
                    }
                }else{
                    if (ho_wall[cornery][cornerx-1]!=WALL_NULL && ve_wall[cornerx][cornery]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<BLOCK_SIZE/5.0){
                            if (dx<dy)
                                newy = BLOCK_SIZE*(blocky+1)-BLOCK_SIZE/5.0;
                            else
                                newx = BLOCK_SIZE*blockx+BLOCK_SIZE/5.0;
                        }
                    }
                }
            }else{
                if (corner_dy==0){
                    if (ho_wall[cornery][cornerx]!=WALL_NULL && ve_wall[cornerx][cornery-1]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<BLOCK_SIZE/5.0){
                            if (dx<dy)
                                newy = BLOCK_SIZE*blocky+BLOCK_SIZE/5.0;
                            else
                                newx = BLOCK_SIZE*(blockx+1)-BLOCK_SIZE/5.0;
                        }
                    }
                }else{
                    if (ho_wall[cornery][cornerx]!=WALL_NULL && ve_wall[cornerx][cornery]!=WALL_NULL){
                        double dx = abs(newx-cornerx*BLOCK_SIZE);
                        double dy = abs(newy-cornery*BLOCK_SIZE);
                        if (dx+dy<BLOCK_SIZE/5.0){
                            if (dx<dy)
                                newy = BLOCK_SIZE*(blocky+1)-BLOCK_SIZE/5.0;
                            else
                                newx = BLOCK_SIZE*(blockx+1)-BLOCK_SIZE/5.0;
                        }
                    }
                }
            }
        }
        if (blockx<0 || blockx>2*world_size-2 || blocky<0 || blocky>2*world_size-2){break;}
        if (ho_wall[blocky][blockx]!=WALL_NULL && (newy-BLOCK_SIZE*blocky<BLOCK_SIZE/5.0))
            newy = BLOCK_SIZE*blocky+BLOCK_SIZE/5.0;
        else if (ho_wall[blocky+1][blockx]!=WALL_NULL && (BLOCK_SIZE*(blocky+1)-newy<BLOCK_SIZE/5.0))
            newy = BLOCK_SIZE*(blocky+1)-BLOCK_SIZE/5.0;
        if (ve_wall[blockx][blocky]!=WALL_NULL && (newx-BLOCK_SIZE*blockx<BLOCK_SIZE/5.0))
            newx = BLOCK_SIZE*blockx+BLOCK_SIZE/5.0;
        else if (ve_wall[blockx+1][blocky]!=WALL_NULL && (BLOCK_SIZE*(blockx+1)-newx<BLOCK_SIZE/5.0))
            newx = BLOCK_SIZE*(blockx+1)-BLOCK_SIZE/5.0;
        if (world[blocky+1][blockx+1] == BLOCK_BARRIER_HO){
            double py = BLOCK_SIZE*(blocky)+BLOCK_SIZE/2.0;
            double now_distancey = newy-py;
            if (abs(now_distancey)<collide_distance*4)
                newy = py + copysign(collide_distance*4, now_distancey);
        }else if (world[blocky+1][blockx+1] == BLOCK_BARRIER_VE){
            double px = BLOCK_SIZE*(blockx)+BLOCK_SIZE/2.0;
            double now_distancex = newx-px;
            if (abs(now_distancex)<collide_distance*4)
                newx = px + copysign(collide_distance*4, now_distancex);
        }
        tempx = newx;
        tempy = newy;
    }
    enemy.set_pos({tempx, tempy});
}

bool EntityManager::enemy_search_path(Enemy &enemy, int targetx, int targety){
    int worldx = enemy.get_pos().x/BLOCK_SIZE+1;
    int worldy = enemy.get_pos().y/BLOCK_SIZE+1;
    if (worldx == targetx && worldy == targety){
        enemy.set_path({array<int, 2>{targetx, targety}});
        return true;
    }
    int real_world_size = 2*world_size+1;
    std::priority_queue<Node_for_Astar> points_to_explore;
    points_to_explore.emplace(abs(worldx-targetx)+abs(worldy-targety),
                                0,
                                worldx, worldy);
    vector<array<int, 2>> points_explored;
    std::unordered_map<int, int> come_from;
    std::unordered_map<int, int> gs;
    gs[worldy*real_world_size+worldx] = 0;
    const array<array<int, 2>, 4> dirs = {{{0, -1}, {0, 1}, {1, 0}, {-1, 0}}};
    const auto &world = gameWorld.get_world();
    while (!points_to_explore.empty()){
        const Node_for_Astar current_point = points_to_explore.top();
        points_to_explore.pop();
        int current_id = current_point.nodey*real_world_size+current_point.nodex;
        if (std::count(points_explored.begin(), points_explored.end(), {current_point.nodex, current_point.nodey})
            || current_point.g != gs[current_id]){
            continue;
        }
        if (current_point.nodex == targetx && current_point.nodey == targety){
            vector<array<int, 2>> path;
            int nextx = current_point.nodex;
            int nexty = current_point.nodey;
            int next_id = nexty*real_world_size+nextx;
            while (come_from.count(next_id)){
                path.push_back({nextx, nexty});
                next_id = come_from[next_id];
                nextx = next_id % real_world_size;
                nexty = next_id / real_world_size;
            }
            //path.emplace_back(nextx, nexty);
            std::reverse(path.begin(), path.end());
            enemy.set_path(path);
            return true;
        }
        points_explored.push_back({current_point.nodex, current_point.nodey});
        for (const array<int, 2> &dir: dirs){
            int newx = current_point.nodex + dir[0];
            int newy = current_point.nodey + dir[1];
            if (newx<0 || newx>=real_world_size || newy<0 || newy>=real_world_size) continue;
            if (world[newy][newx] != BLOCK_ROAD) continue;
            if (std::count(points_explored.begin(), points_explored.end(), {newx, newy})) continue;
            int new_id = newy*real_world_size+newx;
            int nextg = current_point.g +1;
            auto g1 = gs.find(new_id);
            if (g1 == gs.end() || nextg < g1->second){
                come_from[new_id] = current_id;
                gs[new_id] = nextg;
                points_to_explore.emplace(abs(newx-targetx)+abs(newy-targety),
                                            nextg,
                                            newx, newy);
            }
        }
    }
    enemy.clear_path();
    return false;
}

void EntityManager::enemy_wander(Enemy &enemy, const double &dt_time){
    int worldx = enemy.get_pos().x/BLOCK_SIZE+1;
    int worldy = enemy.get_pos().y/BLOCK_SIZE+1;
    vector<array<int, 2>> possible{};
    const auto &world = gameWorld.get_world();
    for (array<int, 2> dir: array<array<int, 2>, 4>{{{0,1},{0,-1},{1,0},{-1,0}}}){
        int tempx = worldx+dir[0];
        int tempy = worldy+dir[1];
        if (tempx<0 || tempx>world_size*2 || tempy<0 || tempy>world_size*2){
            continue;
        }
        if (world[tempy][tempx] == BLOCK_ROAD){
            possible.push_back({tempx, tempy});
        }
    }
    if (possible.size()==0){
        enemy.set_target((worldx-1)*BLOCK_SIZE+BLOCK_SIZE/2.0, (worldy-1)*BLOCK_SIZE+BLOCK_SIZE/2.0);
        enemy_move_to_target(enemy, enemy.get_target().x, enemy.get_target().y, dt_time);
    }else{
        auto filter = std::uniform_int_distribution<int>(0, possible.size()-1);
        std::array<int, 2> target = possible[filter(random)];
        enemy.set_target((target[0]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0, (target[1]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0);
        enemy_move_to_target(enemy, enemy.get_target().x, enemy.get_target().y, dt_time);
    }
}

void EntityManager::enemy_update(Player &player, const double &dt_time){
    for (Enemy &enemy: enemys){
        Pos now = enemy.get_pos();
        const double &player_x = player.get_x();
        const double &player_y = player.get_y();
        double distance_to_player_pow_2 = pow(now.x-player_x,2)+pow(now.y-player_y,2);
        if (distance_to_player_pow_2 < pow(BLOCK_SIZE,2)){
            enemy.clear_path();
            enemy.set_target(player_x, player_y);
            enemy_move_to_target(enemy, player_x, player_y, dt_time);
            if (distance_to_player_pow_2 < BLOCK_SIZE/2){
                player.attacked(enemy.get_hurt());
                if (enemy_hit_timer.update_once()){
                    enemy_hit_timer.reset();
                    ostringstream ostr{};
                    ostr << "[ERROR]受到攻击!(" << player.get_life() << "/100)";
                    update_opinfo_error(ostr.str());
                    attack_effect();
                }
            }
        }else if (enemy.is_targeted()){
            Pos target = enemy.get_target();
            if (pow(target.x-now.x,2)+pow(target.y-now.y,2)<9){
                enemy.clear_target();
            }else{
                enemy_move_to_target(enemy, target.x, target.y, dt_time);
            }
        }else if (enemy.get_path_lenth()==0){
            if (distance_to_player_pow_2 < 25*pow(BLOCK_SIZE,2) && enemy_search_path(enemy, player_x/BLOCK_SIZE+1, player_y/BLOCK_SIZE+1)){
                const array<int, 2> next = enemy.step_path();
                double targetx = (next[0]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0;
                double targety = (next[1]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0;
                enemy.set_target(targetx, targety);
                enemy_move_to_target(enemy, targetx, targety, dt_time);
            }else{
                enemy_wander(enemy, dt_time);
            }
        }else if (enemy.get_path_end() != array<int, 2>{static_cast<int>(player_x/BLOCK_SIZE+1), static_cast<int>(player_y/BLOCK_SIZE+1)}){
            if (distance_to_player_pow_2 > pow(3*BLOCK_SIZE, 2)){
                enemy.clear_path();
                enemy_wander(enemy, dt_time);
            }else if (enemy_search_path(enemy, player_x/BLOCK_SIZE+1, player_y/BLOCK_SIZE+1)){
                const array<int, 2> next = enemy.step_path();
                double targetx = (next[0]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0;
                double targety = (next[1]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0;
                enemy.set_target(targetx, targety);
                enemy_move_to_target(enemy, targetx, targety, dt_time);
            }else{
                enemy_wander(enemy, dt_time);
            }
        }else{
            const array<int, 2> next = enemy.step_path();
            double targetx = (next[0]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0;
            double targety = (next[1]-1)*BLOCK_SIZE+BLOCK_SIZE/2.0;
            enemy.set_target(targetx, targety);
            enemy_move_to_target(enemy, targetx, targety, dt_time);
        }
    }
}

void EntityManager::update_collect_info(const int &current_coin_num, const int &total_coin_num){
    ostringstream ostr{};
    if (current_coin_num == total_coin_num){
        ostr << "[ OK ]数据收集完成,尽快逃离!(" << current_coin_num << "/" << total_coin_num << ")";
        minimap_show_exit(true);
    }else{
        ostr << "[ OK ]已收集数据!(" << current_coin_num << "/" << total_coin_num << ")";
    }
    update_opinfo_ok(ostr.str());
}

void EntityManager::coin_update(const Pos &player_pos){
    const auto &[player_x, player_y] = player_pos;
    //update coins
    vector<Coin> temp_coins{};
    for (Coin &coin: coins){
        if (coin.check_collect(player_x, player_y)){
            ++collect_coin_counter;
            update_collect_info(collect_coin_counter, total_coin_num);
            collect_effect();
            continue;
        }
        coin.floating();
        coin.rotate();
        temp_coins.push_back(coin);
    }
    coins = temp_coins;
    if (collect_circle_radius_clock.update_once(1)){return;}
    temp_coins.clear();
    double currentradius_pow2 = pow(collect_circle_radius_clock.get_time()/static_cast<double>(collect_circle_radius_clock.get_settime())*CIRCLE_MAXRADIUS, 2);//pow((collect_circle_animation_clock.get_time()+1)/static_cast<double>(collect_circle_animation_clock.get_settime())*circle_maxradius*BLOCK_SIZE/(2.0*minimap_scale),2);
    for (Coin &coin: coins){
        auto &[cx, cy] = coin.get_pos();
        double dist_pow2 = pow(cx-player_x,2)+pow(cy-player_y,2);
        if (dist_pow2>currentradius_pow2){
            temp_coins.push_back(coin);
            continue;
        }
        ++collect_coin_counter;
        update_collect_info(collect_coin_counter, total_coin_num);
        update_collection_bar(collect_coin_counter/static_cast<double>(total_coin_num));
    }
    coins = temp_coins;
}

void EntityManager::find_available_points(const Pos &start, const Pos &end){
    //find available points
    unsigned int pos_max = 2*world_size;
    const auto &world = gameWorld.get_world();
    for (int y=1; y<pos_max; ++y){
        for (int x=1; x<pos_max; ++x){
            if ((x==start.x*2+1 && y==start.y*2+1) || (x==end.x*2+1 && y==end.y*2+1)){continue;}
            if (world[y][x] == BLOCK_ROAD){
                available_points.emplace_back(x,y);
            }
        }
    }
}

void EntityManager::gen_coins(std::mt19937 &random_world, int n){
    if (n==0){
        total_coin_num = 0;
        collect_coin_counter = 0;
        return;
    }else if (n==-1){
        auto filter = std::uniform_int_distribution<int>(0, available_points.size()-1);
        n = filter(random_world);
    }else if (n>available_points.size()){
        //ostringstream s;
        //s << "Not enough available points to place coins. " << available_points.size() << ";" << n;
        //throw std::runtime_error(s.str());
        n = available_points.size();
    }
    if (n>0){
        total_coin_num = n;
        collect_coin_counter = 0;
        vector<Pos> coin_pos{};
        std::sample(available_points.begin(), available_points.end(), std::back_inserter(coin_pos), n, random_world);
        auto filter = std::uniform_int_distribution<int>(0,TEXTURE_COIN_NUM-1);
        auto filter_ang = std::uniform_real_distribution<double>(0.0,360.0);
        for (const Pos &pos: coin_pos){
            Coin temp = Coin({(pos.x-1)*BLOCK_SIZE+BLOCK_SIZE/2, (pos.y-1)*BLOCK_SIZE+BLOCK_SIZE/2}, 1, &texture_coins[filter(random_world)]);
            temp.set_ang(filter_ang(random_world));
            coins.emplace_back(temp);
            available_points.erase(std::remove(available_points.begin(), available_points.end(), pos), available_points.end());
        }
    }else{
        total_coin_num = 0;
        collect_coin_counter = 0;
    }
};

void EntityManager::gen_enemys(std::mt19937 &random_world, int n){
    /**
     * @brief gen some enemy 
     * @param n num of enemys
     */
    if (n==0){
        return;
    }else if (n==-1){
        auto filter = std::uniform_int_distribution<int>(0, (available_points.size()-1)/2);
        n = filter(random_world);
    }else if (n>available_points.size()/2){
        //ostringstream s;
        //s << "Not enough available points to place coins. " << available_points.size() << ";" << n;
        //throw std::runtime_error(s.str());
        n = available_points.size()/2;
    }
    //if (n>available_points.size()){
    //    throw std::runtime_error("Not enough available points to place enemys");
    //}
    vector<Pos> enemy_pos{};
    std::sample(available_points.begin(), available_points.end(), std::back_inserter(enemy_pos), n, random_world);
    for (const Pos &pos: enemy_pos){
        enemys.emplace_back(Enemy(Pos{(pos.x-1)*BLOCK_SIZE+BLOCK_SIZE/2, (pos.y-1)*BLOCK_SIZE+BLOCK_SIZE/2}, ENEMY_SPEED, ENEMY_HURT, &texture_enemy));
        available_points.erase(std::remove(available_points.begin(), available_points.end(), pos), available_points.end());
    }
}

void EntityManager::gen_barriers(std::mt19937 &random_world, int n){
    if (n==0){return;}
    auto &world = gameWorld.get_world_editable();
    vector<Pos> horizontal_points{};
    vector<Pos> vertical_points{};
    for (const Pos &pos: available_points){//find two type of available pos
        int blockx = pos.x;
        int blocky = pos.y;
        if (world[blocky][blockx-1] == BLOCK_WALL && world[blocky][blockx+1] == BLOCK_WALL){
            horizontal_points.push_back(pos);
        }else if (world[blocky-1][blockx] == BLOCK_WALL && world[blocky+1][blockx] == BLOCK_WALL){
            vertical_points.push_back(pos);
        }
    }
    unsigned int n_ho;
    unsigned int n_ve;
    if (n==-1){
        if (horizontal_points.size()>0){
            auto filter = std::uniform_int_distribution<int>(0, horizontal_points.size()-1);
            n_ho = filter(random_world);
        }else{
            n_ho = 0;
        }
        if (vertical_points.size()>0){
            auto filter = std::uniform_int_distribution<int>(0, vertical_points.size()-1);
            n_ve = filter(random_world);
        }else{
            n_ve = 0;
        }
    }else if (n>horizontal_points.size()+vertical_points.size()){
        n_ho = horizontal_points.size();
        n_ve = vertical_points.size();
    }else{
        auto filter = std::uniform_int_distribution<int>(max(0, static_cast<int>(n-vertical_points.size())), min(n, static_cast<int>(horizontal_points.size())));
        n_ho = filter(random_world);
        n_ve = n-n_ho;
    }
    vector<Pos> barrier_pos{};
    std::sample(horizontal_points.begin(), horizontal_points.end(), std::back_inserter(barrier_pos), n_ho, random_world);
    for (const Pos &pos: barrier_pos){
        world[static_cast<int>(pos.y)][static_cast<int>(pos.x)] = BLOCK_BARRIER_HO;
        barriers.emplace_back(Barrier({(pos.x-1)*BLOCK_SIZE+BLOCK_SIZE/2.0, (pos.y-1)*BLOCK_SIZE+BLOCK_SIZE/2.0}, pos.x, pos.y, BLOCK_SIZE-2, 90, &texture_barrier));
    }
    barrier_pos.clear();
    std::sample(vertical_points.begin(), vertical_points.end(), std::back_inserter(barrier_pos), n_ve, random_world);
    for (const Pos &pos: barrier_pos){
        world[static_cast<int>(pos.y)][static_cast<int>(pos.x)] = BLOCK_BARRIER_VE;
        barriers.emplace_back(Barrier({(pos.x-1)*BLOCK_SIZE+BLOCK_SIZE/2.0, (pos.y-1)*BLOCK_SIZE+BLOCK_SIZE/2.0}, pos.x, pos.y, BLOCK_SIZE-2, 0, &texture_barrier));
    }
    
}

void EntityManager::gen_entities(const Pos &start, const Pos &end, const int coin_num, const int enemy_num, const int barrier_num){
    find_available_points(start, end);
    gen_enemys(random, enemy_num);//this will change available_points
    gen_coins(random, coin_num);//this will change available_points
    gen_barriers(random, barrier_num);
}

const std::vector<Coin> &EntityManager::get_coins() const {
    return coins;
}
const std::vector<Enemy> &EntityManager::get_enemys() const {
    return enemys;
}
const std::vector<Barrier> &EntityManager::get_barriers() const {
    return barriers;
}

/**
 * @brief find a entity-barrier at {worldx, worldy} and delete it.
 * 
 * @param worldx 世界坐标x
 * @param worldy 世界坐标y
 * @return bool: if found
 */
bool EntityManager::delete_barrier(int worldx, int worldy){
    auto &world = gameWorld.get_world_editable();
    for (int i=0; i<barriers.size(); ++i){
        if (barriers[i].if_at_world_pos(worldx, worldy)){
            barriers.erase(barriers.begin()+i);
            world[worldy][worldx] = BLOCK_ROAD;
            update_opinfo_ok("[ OK ]通道已打通");
            //update_opinfo(str2Pixel(split_str(),info_ok,info_background));
            return true;
        }
    }
    return false;
}

void EntityManager::start_range_collect(){
    collect_circle_radius_clock.reset();
}

const int &EntityManager::get_collect_coin_num(){
    return collect_coin_counter;
}

const int &EntityManager::get_total_coin_num(){
    return total_coin_num;
}

void EntityManager::bind_minimap_show_exit(std::function<void(const bool&)> func){
    minimap_show_exit = std::move(func);
}

void EntityManager::bind_collect_effect(std::function<void()> func){
    collect_effect = std::move(func);
}

} // namespace gameModule