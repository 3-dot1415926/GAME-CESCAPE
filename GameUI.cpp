#include <sstream>
#include "GameUI.h"
#include "GameConfig.h"
#include "GameStructs.h"

namespace gameModule{
    
using namespace EasyTUI;
using std::vector;
using std::string;
using std::ostringstream;
using BasicStructs::Pixel;
using BasicStructs::Color;

void sort_worlds(vector<std::pair<string, GameInit>> &worlds, WorldShowOrder order){
    switch (order) {
        case SORT_BY_TIME_U:
            std::sort(worlds.begin(), worlds.end(), [](const auto& a, const auto& b) {
                return a.second.created_time < b.second.created_time; // 后创建在前
            });
            break;
        case SORT_BY_TIME_D:
            std::sort(worlds.begin(), worlds.end(), [](const auto& a, const auto& b) {
                return a.second.created_time > b.second.created_time; // 新创建在前
            });
            break;
        case SORT_BY_ABC_U:
            std::sort(worlds.begin(), worlds.end(), [](const auto& a, const auto& b) {
                //return a.first < b.first; // 按世界名字典序
                int wlen_a = MultiByteToWideChar(CP_UTF8, 0, a.first.c_str(), -1, nullptr, 0);
                int wlen_b = MultiByteToWideChar(CP_UTF8, 0, b.first.c_str(), -1, nullptr, 0);
                std::wstring wa(wlen_a, L'\0');
                std::wstring wb(wlen_b, L'\0');
                MultiByteToWideChar(CP_UTF8, 0, a.first.c_str(), -1, &wa[0], wlen_a);
                MultiByteToWideChar(CP_UTF8, 0, b.first.c_str(), -1, &wb[0], wlen_b);
                int result = CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE, wa.c_str(), -1, wb.c_str(), -1, NULL, NULL, 0);
                return result == CSTR_LESS_THAN;
            });
            break;
        case SORT_BY_ABC_D:
            std::sort(worlds.begin(), worlds.end(), [](const auto& a, const auto& b) {
                //return a.first < b.first; // 按世界名字典序
                int wlen_a = MultiByteToWideChar(CP_UTF8, 0, a.first.c_str(), -1, nullptr, 0);
                int wlen_b = MultiByteToWideChar(CP_UTF8, 0, b.first.c_str(), -1, nullptr, 0);
                std::wstring wa(wlen_a, L'\0');
                std::wstring wb(wlen_b, L'\0');
                MultiByteToWideChar(CP_UTF8, 0, a.first.c_str(), -1, &wa[0], wlen_a);
                MultiByteToWideChar(CP_UTF8, 0, b.first.c_str(), -1, &wb[0], wlen_b);
                int result = CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE, wa.c_str(), -1, wb.c_str(), -1, NULL, NULL, 0);
                return result == CSTR_GREATER_THAN;
            });
            break;
        case SORT_BY_PLAYTIMES_U:
            std::sort(worlds.begin(), worlds.end(), [](const auto& a, const auto& b) {
                return a.second.starttimes < b.second.starttimes; // 游玩次数少在前
            });
            break;
        case SORT_BY_PLAYTIMES_D:
            std::sort(worlds.begin(), worlds.end(), [](const auto& a, const auto& b) {
                return a.second.starttimes > b.second.starttimes; // 游玩次数多在前
            });
            break;
    }
}

GameUI::GameUI(UI &ui, const string &worldname): ui(ui), worldname(worldname){
    //
}

bool GameUI::get_keydown(const int &key_id){
    return ui.get_keydown(key_id);
}

int GameUI::get_mouse_dx(){
    auto [mousex, mousey] = ui.get_mouse_pos_at_monitor();
    auto [monitor_centerx, monitor_centery] = ui.get_monitor_center_info();
    return mousex-monitor_centerx;
}

void GameUI::set_mouse_to_center(){
    ui.set_mouse_to_monitor_center();
}


string format_time(uint64_t timestamp){
    time_t time = static_cast<time_t>(timestamp);
    struct tm time_info;
    localtime_s(&time_info, &time);       // Windows 安全函数
    // 非 Windows 可用 localtime_r(&t, &time_info);
    std::ostringstream output;
    output << std::put_time(&time_info, "%Y-%m-%d %H:%M");
    return output.str();
}

int gen_random_int(std::mt19937 &random, unsigned int lenth){
    if (lenth==0){return 0;}
    auto filter = std::uniform_int_distribution(0,9);
    unsigned long long output = std::uniform_int_distribution(1,9)(random);
    for (int i=1; i<lenth; ++i){
        output = output*10 + filter(random);
    }
    return output;
}

void GameUI::opinfo_info(const string &msg){
    update_opinfo(str2Pixel(split_str(msg),info_info,info_background));
}

void GameUI::opinfo_warn(const string &msg){
    update_opinfo(str2Pixel(split_str(msg),info_warning,info_background));
}

void GameUI::opinfo_error(const string &msg){
    update_opinfo(str2Pixel(split_str(msg),info_error,info_background));
}

void GameUI::opinfo_ok(const string &msg){
    update_opinfo(str2Pixel(split_str(msg),info_ok,info_background));
}

void GameUI::init_coin_info(const int &total_coin_num){
    if (total_coin_num==0){
        task_completion_bar->build_linei(1);
        update_opinfo(str2Pixel(split_str("[ OK ]数据收集完成,尽快逃离!(0/0)"),info_ok,info_background));
        //minimap_show_exit = true;
    }else{
        //minimap_show_exit = false;
        task_completion_bar->build_linei(0);
    }
}

void GameUI::update_energy_bar(const double &energy){
    player_energy_bar->build_linei(energy);
}

void GameUI::bind_controls(unsigned int page_id){
    player_energy_bar = ui.get_control_by_name<HorizontalBar>(page_id, "energy");
    player_life_bar = ui.get_control_by_name<HorizontalBar>(page_id, "life");
    task_completion_bar = ui.get_control_by_name<HorizontalBar>(page_id, "task");
    time_left_bar = ui.get_control_by_name<HorizontalBar>(page_id, "timeleft");
    label_level_name = ui.get_control_by_name<Label>(page_id, "levelname");
    label_mini_map = ui.get_control_by_name<Label>(page_id, "minimap");
    label_operation_info = ui.get_control_by_name<Label>(page_id, "gameopinfo");

    //circle_maxradius = sqrt(pow(label_mini_map->get_height(), 2)+pow(label_mini_map->get_width(), 2))/2;
    player_energy_bar->build_linei(1);
    player_life_bar->build_linei(1);
    time_left_bar->build_linei(1);
    label_level_name->set_data({str2Pixel(split_str(worldname),Color{10,255,10},Color{100,100,100})});
    label_operation_info->set_data({{{" ",info_info,info_background}}});//fillwithgray
    // update_opinfo(str2Pixel(split_str("[INFO]数据保护进程上线"),info_info,info_background));
    // if (total_coin_num==0){
    //     task_completion_bar->build_linei(1);
    //     update_opinfo(str2Pixel(split_str("[ OK ]数据收集完成,尽快逃离!(0/0)"),info_ok,info_background));
    //     minimap_show_exit = true;
    // }else{
    //     minimap_show_exit = false;
    //     task_completion_bar->build_linei(0);
    // }
}

void GameUI::update_opinfo(vector<Pixel> info){
    if (info.size()==0){
        return;
    }
    vector<vector<Pixel>> data = label_operation_info->get_data();
    int datasize = data.size()-1;
    info.resize(data[0].size(), {" ", info[0].foreground, info[0].background});
    if (info_counter>datasize){
        for (int i=0; i<datasize; ++i){
            data[i] = data[i+1];
        }
        data[datasize] = info;
    }else{
        data[info_counter] = info;
        ++info_counter;
    }
    label_operation_info->set_data(data);
}

void GameUI::update_life_bar(const double &life){
    player_life_bar->build_linei(life/100);
}

void GameUI::update_time_bar(const double &rate){
    time_left_bar->build_linei(rate);
}

void GameUI::info_player_be_hit(const double &player_life){
        player_life_bar->build_linei(player_life/100);
        if (enemy_hit_timer.update_once()){
            enemy_hit_timer.reset();
            std::ostringstream ostr{};
            ostr << "[ERROR]受到攻击!(" << player_life << "/100)";
            update_opinfo(EasyTUI::str2Pixel(EasyTUI::split_str(ostr.str()),info_error,info_background));
        }
    }

void GameUI::update_minimap_label(const std::vector<std::vector<BasicStructs::Color>> &minimap_color){
    int w = minimap_color[0].size();//update label
    int h = minimap_color.size();
    for (int y=0; 2*y<h; ++y){
        for (int x=0; x<w; ++x){
            Color c0 = minimap_color[2*y][x];
            Color c1 = minimap_color[2*y+1][x];
            if (c0==c1){
                label_mini_map->set_pixel(x, y, {"█", c0, {0,0,0}});
            }else{
                label_mini_map->set_pixel(x, y, {"▀", c0, c1});
            }
        }
    }
}

void GameUI::update_main_screen(const std::vector<std::vector<BasicStructs::Color>> &color_cache){
    //update screen
    for (int y=0; y<GAME_HEIGHT; ++y){
        int yi = y*2;
        for (int x=0; x<GAME_WIDTH; ++x){
            Color c1 = color_cache[yi][x];
            Color c2 = color_cache[yi+1][x];
            if (c1==c2){
                (*ui.get_screen())[y+GAME_DY][x+GAME_DX] = Pixel{"█", c1, {0,0,0}};
            }else{
                (*ui.get_screen())[y+GAME_DY][x+GAME_DX] = Pixel{"▀", c1, c2};
            }
        }
    }
}

// void GameUI::collect_info(const int &current_coin_num, const int &total_coin_num){
//     task_completion_bar->build_linei(current_coin_num/static_cast<double>(total_coin_num));
//     //update_opinfo(str2Pixel(split_str(ostr.str()),info_ok,info_background));
// }

void GameUI::collect_info(const double &rate){
    task_completion_bar->build_linei(rate);
}

} // namespace gameModule