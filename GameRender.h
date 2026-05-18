//主画面3D渲染

#ifndef GAMERENDER_H
#define GAMERENDER_H

#include <vector>
#include <array>
//#include "GameStructs.h"
#include "file_reader.h"
#include "Entity.h"
#include "EntityBarrier.h"
#include "EntityCoin.h"
#include "EntityEnemy.h"
#include "Player.h"

namespace gameModule{

struct DrawEvent_wall{
    double world_x; 
    double world_y;
    double distance;
    double angle;
    int screen_x;
    int color_id;
    bool reverse;
};

struct DrawEvent_entity{
    double vx; 
    double vy;
    double distance;
    const Entity *obj;
};

struct drawevent_get_distance{
    double operator()(const DrawEvent_wall &drawevent){
        return drawevent.distance;
    };
    double operator()(const DrawEvent_entity &drawevent){
        return drawevent.distance;
    };
};

struct Effect{
    const image left;
    const image right;
    const image up;
    const image down;
};

class Render{
    //using Color = BasicStructs::Color;
public:
    Render(const int &world_size);

    void render();
    void flash_drawevent();

    const std::vector<std::vector<BasicStructs::Color>> &get_color_cache();

    void show_effect();

    void start_attact_effect();
    void start_collect_effect();
    void update_rush_effect(const bool &flag);

    void bind_player(const Player &player);
    void bind_world(const GameWorld &gameWorld);
    void bind_entity(const EntityManager &entityManager);
private:
    const int world_size;
    const double *player_x = nullptr;
    const double *player_y = nullptr;
    const double *player_z = nullptr;
    const double *player_angle = nullptr;
    const std::vector<std::vector<int>> *world = nullptr;
    const std::vector<std::vector<int>> *ho_wall = nullptr;
    const std::vector<std::vector<int>> *ve_wall = nullptr;
    const std::vector<Coin> *coins;
    const std::vector<Enemy> *enemys;
    const std::vector<Barrier> *barriers;
    const int WALL_HEIGHT = 10;
    const int RENDER_RANGE = 45;
    const double DV = GAME_WIDTH/tan(radians(RENDER_RANGE))/2.0;
    const int TEXTURE_SIZE = 32;

    std::vector<std::vector<BasicStructs::Color>> color_cache{};
    std::vector<std::vector<BasicStructs::Color>> color_cache_background{};
    std::vector<std::variant<DrawEvent_wall, DrawEvent_entity>> drawevent{};

    
    const image texture_floor = filereader::BMPreader("bmps/floor1.bmp");
    const image texture_sky = filereader::BMPreader("bmps/sky.bmp");
    const unsigned int sky_height = 30;

    const image texture_wall = filereader::BMPreader("bmps/walln1.bmp");
    const image texture_end = filereader::BMPreader("bmps/wallend.bmp");
    const image texture_start = filereader::BMPreader("bmps/wallbegin.bmp");
    const image texture_wall1 = filereader::BMPreader("bmps/walln2.bmp");

    Effect attack_effect{
        filereader::BMPreader("bmps/effect_attack_l.bmp"),
        filereader::BMPreader("bmps/effect_attack_r.bmp"),
        filereader::BMPreader("bmps/effect_attack_u.bmp"),
        filereader::BMPreader("bmps/effect_attack_b.bmp"),
    };
    Effect rush_effect{
        filereader::BMPreader("bmps/effect_rush_l.bmp"),
        filereader::BMPreader("bmps/effect_rush_r.bmp"),
        filereader::BMPreader("bmps/effect_rush_u.bmp"),
        filereader::BMPreader("bmps/effect_rush_b.bmp"),
    };
    Effect collect_effect{
        filereader::BMPreader("bmps/effect_collect_l.bmp"),
        filereader::BMPreader("bmps/effect_collect_r.bmp"),
        filereader::BMPreader("bmps/effect_collect_u.bmp"),
        filereader::BMPreader("bmps/effect_collect_b.bmp"),
    };

    const std::array<double, 4> cast_point(const Entity *obj) const;

    const std::array<double, 4> cast_point(double x, double y) const;
  
    const std::vector<std::array<double, 3>> cast_entity(const Entity *obj) const;

    void put_color_cache(int x, int y, Color color);
    
    RGBA BilinearInterpolation(const image &texture, double x, double y);
    void entity_piece_draw(const Entity *obj, const double &rate, const double &vx, const double &vy, const double &player_z, const double &light);
    void put_color_cache_with_mix(int x, int y, RGBA color);

    const int attack_clock_settime = 16;
    const int rush_clock_settime = 16;
    const int collect_clock_settime = 16;
    GameClock attack_effect_clock{attack_clock_settime};
    GameClock rush_effect_clock{rush_clock_settime};
    GameClock collect_effect_clock{collect_clock_settime};
};

} // namespace gameModule

#endif