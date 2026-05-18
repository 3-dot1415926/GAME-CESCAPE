//负责对接UI系统

#ifndef GAMEUI_H
#define GAMEUI_H

#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include <windows.h>

#include "GameStructs.h"
#include "GameClock.h"
#include "ui.h"

namespace gameModule{
    
enum WorldShowOrder{
    SORT_BY_TIME_U,         //创建时间(升序)
    SORT_BY_TIME_D,         //创建时间(降序)
    SORT_BY_ABC_U,          //世界名称(升序)
    SORT_BY_ABC_D,          //世界名称(降序)
    SORT_BY_PLAYTIMES_U,    //游玩次数(升序)
    SORT_BY_PLAYTIMES_D     //游玩次数(降序)
};

struct SettlementData{
    GameState result;
    int playerlife;         //玩家剩余生命值
    int gametime;           //剩余时间
    int total_gametime;     //总时间
    int collection;         //实际收集数
    int total_collection;   //待收集总数
    double energy_usage;    //使用能量
};

void sort_worlds(std::vector<std::pair<std::string, GameInit>> &worlds, WorldShowOrder order);    

std::string format_time(uint64_t timestamp);

int gen_random_int(std::mt19937 &random, unsigned int lenth);

class GameUI{
public:
    using image = std::vector<std::vector<BasicStructs::RGBA>>;
    GameUI(EasyTUI::UI &ui, const std::string &worldname);

    bool get_keydown(const int &key_id);
    int get_mouse_dx();
    void set_mouse_to_center();

    void opinfo_info(const std::string &msg);
    void opinfo_warn(const std::string &msg);
    void opinfo_error(const std::string &msg);
    void opinfo_ok(const std::string &msg);
    void init_coin_info(const int &total_coin_num);

    void bind_controls(unsigned int page_id);
    
    void update_opinfo(std::vector<BasicStructs::Pixel> info);

    void info_player_be_hit(const double &player_life);

    void update_minimap_label(const std::vector<std::vector<BasicStructs::Color>> &minimap_color);

    void update_main_screen(const std::vector<std::vector<BasicStructs::Color>> &color_cache);

    void collect_info(const double &rate);
    void update_life_bar(const double &life);
    void update_energy_bar(const double &energy);
    void update_time_bar(const double &rate);
private:
    EasyTUI::UI &ui;

    const std::string worldname;

    static constexpr BasicStructs::Color info_info{255,255,255};    //rgb(255, 255, 255)
    static constexpr BasicStructs::Color info_warning{200,170,0};    //rgb(200,170,0)
    static constexpr BasicStructs::Color info_error{200,0,0};       //rgb(200,0,0)
    static constexpr BasicStructs::Color info_ok{0,255,4};          //rgb(0, 255, 4)
    static constexpr BasicStructs::Color info_background{50,50,50}; //rgb(50,50,50)

    EasyTUI::HorizontalBar *player_energy_bar;
    EasyTUI::HorizontalBar *player_life_bar;
    EasyTUI::HorizontalBar *task_completion_bar;
    EasyTUI::HorizontalBar *time_left_bar;
    EasyTUI::Label *label_level_name;
    EasyTUI::Label *label_mini_map;
    EasyTUI::Label *label_operation_info;

    GameClock enemy_hit_timer{30};

    unsigned int info_counter = 0;
};

}
#endif