#include "GameWorld.h"


namespace gameModule{

using std::vector;
using std::array;

GameWorld::GameWorld(int visualsize, double breakwall_rate): visualsize(visualsize), world_size(visualsize){
    //random_world = std::mt19937{genworld_seed};
    world.reserve(2*world_size+1);
    world.emplace_back(2*world_size+1, BLOCK_WALL);
    for (int j=0; j<world_size; ++j){
        vector<int> temp(world_size*2+1);
        for (int i=1; i<world_size*2; i+=2)
            temp[i] = BLOCK_ROAD;//构造01010序列
        world.emplace_back(temp);
        world.emplace_back(2*world_size+1, BLOCK_WALL);
    }
}

void GameWorld::break_random_wall(std::mt19937 &random_world, double breakwallrate){
    if (breakwallrate==0){
        return;
    }
    vector<array<int, 2>> wall_blocks{};
    for (int yi=1; yi<2*world_size; ++yi){
        for (int xi=1; xi<2*world_size; ++xi){
            if (world[yi][xi] == BLOCK_WALL){
                wall_blocks.push_back({xi,yi});
            }
        }
    }
    if (wall_blocks.size()==0){return;}
    int wall_num;
    if (breakwallrate==-1){
        wall_num = wall_blocks.size()*std::uniform_real_distribution<double>(0,1)(random_world);
    }else{
        wall_num = wall_blocks.size()*std::uniform_real_distribution<double>(0,breakwallrate)(random_world);
    }
    vector<array<int, 2>> wall_to_break{};
    sample(wall_blocks.begin(), wall_blocks.end(), std::back_inserter(wall_to_break), wall_num, random_world);
    for (const array<int, 2> &pos: wall_to_break){
        world[pos[1]][pos[0]] = BLOCK_ROAD;
    }
}

void GameWorld::build_wall(std::mt19937 &random_world){
    ho_wall.reserve(2*world_size);
    ve_wall.reserve(2*world_size);
    ho_wall.emplace_back(2*world_size-1, WALL_BASICAL0);
    ve_wall.emplace_back(2*world_size-1, WALL_BASICAL0);
    for (int i=0; i<2*world_size-2; ++i){
        ho_wall.emplace_back(2*world_size-1, WALL_NULL);
        ve_wall.emplace_back(2*world_size-1, WALL_NULL);
    }
    ho_wall.emplace_back(2*world_size-1, WALL_BASICAL0);
    ve_wall.emplace_back(2*world_size-1, WALL_BASICAL0);
    vector<array<int, 2>> ve_walls{};
    vector<array<int, 2>> ho_walls{};
    auto filter = std::uniform_int_distribution<int>(0,1);
    for (int y=0; y<=2*world_size; ++y){
        for (int x=1; x<=2*world_size; ++x){
            if (world[y][x] == BLOCK_ROAD){
                if (world[y-1][x] == BLOCK_WALL){
                    ho_wall[y-1][x-1] = wall_HO;
                    if (filter(random_world) == 1){
                        ho_wall[y-1][x-1] |= WALL_BASICAL1 << 1;
                    }
                    ho_walls.push_back({y-1, x-1});}
                if (world[y+1][x] == BLOCK_WALL){
                    ho_wall[y][x-1] = wall_HO;
                    if (filter(random_world) == 1){
                        ho_wall[y-1][x-1] |= WALL_BASICAL1 << 1;
                    }
                    ho_walls.push_back({y, x-1});}
                if (world[y][x-1] == BLOCK_WALL){
                    ve_wall[x-1][y-1] = wall_VE;
                    if (filter(random_world) == 1){
                        ho_wall[y-1][x-1] |= WALL_BASICAL1 << 1;
                    }
                    ve_walls.push_back({x-1, y-1});}
                if (world[y][x+1] == BLOCK_WALL){
                    ve_wall[x][y-1] = wall_VE;
                    if (filter(random_world) == 1){
                        ho_wall[y-1][x-1] |= WALL_BASICAL1 << 1;
                    }
                    ve_walls.push_back({x, y-1});}
            }
        }
    }
    
    //设置起点终点墙
    int sx = start.x*2;
    int sy = start.y*2;
    int ex = end.x*2;
    int ey = end.y*2;
    if (ho_wall[sy][sx] != WALL_NULL)
        ho_wall[sy][sx] = (ho_wall[sy][sx]&1) | (WALL_GATE_CLOSE<<1);
    else if (ho_wall[sy+1][sx] != WALL_NULL)
        ho_wall[sy+1][sx] = (ho_wall[sy+1][sx]&1) | (WALL_GATE_CLOSE<<1);
    else if (ve_wall[sx][sy] != WALL_NULL)
        ve_wall[sx][sy] = (ve_wall[sx][sy]&1) | (WALL_GATE_CLOSE<<1);
    else if (ve_wall[sx+1][sy] != WALL_NULL)
        ve_wall[sx+1][sy] = (ve_wall[sx+1][sy]&1) | (WALL_GATE_CLOSE<<1);
    if (ho_wall[ey][ex] != WALL_NULL)
        ho_wall[ey][ex] = (ho_wall[ey][ex]&1) | (WALL_GATE_OPEN<<1);
    else if (ho_wall[ey+1][ex] != WALL_NULL)
        ho_wall[ey+1][ex] = (ho_wall[ey+1][ex]&1) | (WALL_GATE_OPEN<<1);
    else if (ve_wall[ex][ey] != WALL_NULL)
        ve_wall[ex][ey] = (ve_wall[ex][ey]&1) | (WALL_GATE_OPEN<<1);
    else if (ve_wall[ex+1][ey] != WALL_NULL)
        ve_wall[ex+1][ey] = (ve_wall[ex+1][ey]&1) | (WALL_GATE_OPEN<<1);
}
  
void GameWorld::prim(std::mt19937 &random_world){
    world[2*start.y+1][2*start.x+1] = 3;
    vector<array<array<int, 2>, 2>> points{};
    unsigned int newx = start.x, newy = start.y;
    //将起始点周围的4个点加入筛选队列
    for (array<int,2> pos: vector<array<int,2>>{{1,0},{0,1},{-1,0},{0,-1}}){
        int tempx = 2*newx+1+pos[0], tempy = 2*newy+1+pos[1];
        if (tempx>0 && tempx<2*world_size && tempy>0 && tempy<2*world_size){
            if (world[tempy][tempx] == 0){
                points.push_back({array<int, 2>{tempx,tempy},array<int, 2>{tempx+pos[0],tempy+pos[1]}});
            }
        }
    }
    
    while (!points.empty()){
        array<int, 2> to_check{};
        auto filter = std::uniform_int_distribution<int>(0,points.size()-1);
        int choice = filter(random_world);
        array<array<int, 2>, 2> get_point = points[choice];
        array<int, 2> get_point0 = get_point[0], get_point1 = get_point[1];
        points.erase(points.begin()+choice);
        if (world[get_point1[1]][get_point1[0]] == 1){
            world[get_point1[1]][get_point1[0]] = 3;
            world[get_point0[1]][get_point0[0]] = 3;
            for (array<int,2> pos: vector<array<int,2>>{{1,0},{0,1},{-1,0},{0,-1}}){
                int tempx = get_point1[0]+pos[0], tempy = get_point1[1]+pos[1];
                if (tempx>0 && tempx<2*world_size && tempy>0 && tempy<2*world_size){
                    if (world[tempy][tempx] == 0){
                        points.push_back({array<int, 2>{tempx,tempy},array<int, 2>{tempx+pos[0],tempy+pos[1]}});
                    }
                }
            }
        }else{
            world[get_point0[1]][get_point0[0]] = 2;
        }
    }
    //0: temp wall
    //1: temp way
    //2: wall
    //3: way
    //↓
    //0: BLOCK_WALL
    //1: BLOCK_ROAD
    for (int y=0; y<=2*world_size; ++y){
        for (int x=0; x<=2*world_size; ++x){
            int value = world[y][x];
            if (value>1){
                world[y][x] = value-2;
            }
        }
    }
}

const bool GameWorld::set_start(int x, int y){
    if (0<=x && x<world_size && 0<=y && y<world_size){
        start.x = x;
        start.y = y;
        //player_x = (start.x*2+0.5)*BLOCK_SIZE;//move to Player
        //player_y = (start.y*2+0.5)*BLOCK_SIZE;
        return true;
    }
    return false;
}

const bool GameWorld::set_end(int x, int y){
    if (0<=x && x<world_size && 0<=y && y<world_size){
        end.x = x;
        end.y = y;
        return true;
    }
    return false;
}

void GameWorld::gen_start_end_pair(std::mt19937 &random_world){
    int temp = std::uniform_int_distribution<int>(0,visualsize-1)(random_world);
    auto filter = std::uniform_int_distribution<int>(0,1);
    unsigned int startx, starty, endx, endy;
    switch (std::uniform_int_distribution<int>(0,3)(random_world)){
    case 0:
        startx = temp, starty = 0;//array<int, 2> start{temp,0};
        endx = filter(random_world)*(visualsize-1), endy = visualsize-1;//array<int, 2> end{filter(random_world)*(world_size-1),world_size-1};
        break;
    case 1:
        startx = 0, starty = temp;//array<int, 2> start{0,temp};
        endx = visualsize-1, endy = filter(random_world)*(visualsize-1);//array<int, 2> end{,};
        break;
    case 2:
        startx = temp, starty = visualsize-1;//array<int, 2> start{temp,};
        endx = filter(random_world)*(visualsize-1), endy = 0;//array<int, 2> end{filter(random_world)*(world_size-1),0};
        break;
    default: // case 3: 
        startx = visualsize-1, starty = temp;//array<int, 2> start{world_size-1,temp};
        endx = 0, endy = filter(random_world)*(visualsize-1);//array<int, 2> end{0,filter(random_world)*(world_size-1)};
        break;
    }
    // start.x = startx;
    // start.y = starty;
    // end.x = endx;
    // end.y = endy;
    set_start(startx, starty);
    set_end(endx, endy);
    // player_x = (start.x*2+0.5)*BLOCK_SIZE;
    // player_y = (start.y*2+0.5)*BLOCK_SIZE;
    //return {startx, starty, endx, endy};
}

void GameWorld::break_barrier(int blockx, int blocky){
    world[blocky+1][blockx+1] = BLOCK_ROAD;
}

const std::vector<std::vector<int>> &GameWorld::get_world() const {
    return world;
}

std::vector<std::vector<int>> &GameWorld::get_world_editable(){
    return world;
}

const std::vector<std::vector<int>> &GameWorld::get_howall() const {
    return ho_wall;
}

const std::vector<std::vector<int>> &GameWorld::get_vewall() const {
    return ve_wall;
}

const Pos &GameWorld::get_start(){
    return start;
}

const Pos &GameWorld::get_end(){
    return end;
}

} // namespace gameModule