#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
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

#include "file_reader.h"
#include "get_hwnd.h"
#include "ui.h"

#include "EntityManager.h"
#include "GameCore.h"

using std::cout;
using std::cin;//for test
using std::endl;
using std::vector;
using std::array;
using std::string;
using std::ostringstream;
using std::numbers::pi;
using std::holds_alternative;
using std::min;
using std::max;
using std::clamp;

using namespace BasicStructs;
using namespace EasyTUI;
using namespace gameModule;

int main(int argc, char *argv[]){
    try{
        std::filesystem::current_path(std::filesystem::path(argv[0]).parent_path());

        //检查world文件夹
        std::filesystem::path worldpath = "world";
        if (!std::filesystem::exists(worldpath)){
            std::filesystem::create_directory("world");
        }
        vector<std::pair<string, GameInit>> worlds_data{};
        if (!update_worlds_data(worlds_data)){
            return -1;
        }
        std::filesystem::path bmppath = "bmps";
        if (!std::filesystem::exists(bmppath)){
            return -1;//std::filesystem::create_directory("world");
        }
        std::filesystem::path txtpath = "txts";
        if (!std::filesystem::exists(txtpath)){
            return -1;//std::filesystem::create_directory("world");
        }
        GlobalConfig config{};
        if (!load_globalconfig(config)){
            config.magic = 0x45434647;      //ECFG
            config.version = PROJ_VERSION;
            config.bgm = 100;
            config.sound = 100;
            config.sensitivity = 50;
            save_globalconfig(config);
        }

        const Color color_black{0,0,0};
        const Color color_white{255,255,255};
        const Color color_gray{50,50,50};                 //rgb(50,50,50)
        const Color color_gray_light{100,100,100};        //rgb(100,100,100)
        const Color color_btn_normal{189,85,0};           //rgb(189, 85, 0)
        const Color color_btn_normal_hovered{188,122,0};  //rgb(188, 122, 0)
        const Color color_btn_confirm{0,157,10};          //rgb(0,157,10)
        const Color color_btn_confirm_hovered{0, 213, 14};//rgb(0, 213, 14)
        const Color color_btn_cancel{141,0,0};            //rgb(141, 0, 0)
        const Color color_btn_cancel_hovered{255,10,10};  //rgb(255,10,10)
        const Color color_inputbox_txt{153,187,238};      //rgb(153,187,238)

        // 设置输出代码页为 UTF-8
        SetConsoleOutputCP(CP_UTF8);
        // 获取标准输出句柄
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            DWORD mode = 0;
            if (GetConsoleMode(hOut, &mode)) {
                // 启用虚拟终端处理（ANSI 转义序列）
                mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
                SetConsoleMode(hOut, mode);
            }
        }
        Sleep(1000);//for test
        int environment = 0;
        SetConsoleTitleW(L"MyApp_UniqueTitle");
        HWND hwnd = get_real_hwnd(environment, L"MyApp_UniqueTitle");

        std::random_device randomdevice{};
        auto random = std::mt19937(randomdevice());
        
        UI ui{hwnd, environment, SCREEN_WIDTH, SCREEN_HEIGHT};
        LayoutHelper layout{&ui};
        std::unique_ptr<Game> game_ptr = nullptr;
        POINT pos{};

        unsigned int page_menu        = ui.add_page();
        unsigned int page_chooseworld = ui.add_page();
        unsigned int page_settings    = ui.add_page();
        unsigned int page_reset       = ui.add_page();
        unsigned int page_achievement = ui.add_page();
        unsigned int page_genworld    = ui.add_page();
        unsigned int page_game        = ui.add_page();
        unsigned int page_pause       = ui.add_page();
        unsigned int page_settlement  = ui.add_page();
        unsigned int page_delworld    = ui.add_page();

        //use for layout helper
        int tempx = 1;
        int tempy = 1;

        ui.set_window_title("Helloworld");

        ui.flash_screen();
        //vector<vector<Pixel>> *screen = ;

        vector<vector<Pixel>> gametitle = filereader::PixelTXTreader("txts/t01.txt");
        int game_title_width = gametitle[0].size();
        int game_title_height = gametitle.size();

        vector<vector<Pixel>> verticalline = {{{"|",{255,255,255},{0,0,0}}},
                                              {{"|",{255,255,255},{0,0,0}}},
                                              {{"|",{255,255,255},{0,0,0}}}};

        //page menu
        vector<vector<Pixel>> main_image = filereader::BMP2Pixel(filereader::BMPreader("bmps/fm.bmp"));
        int main_image_width = main_image[0].size();
        int main_image_height = main_image.size();
        int game_title_dty = 2;
        //layout.set_page(page_menu).moveX((SCREEN_WIDTH-game_title_width)/2).moveY(1);
        LabelNoFrame *label_title = layout.set_page(page_menu).equalX(2,1).moveX(-game_title_width/2).moveY(1)
            .addLabelNoFrame("title", game_title_width, gametitle.size(), gametitle);
        //layout.moveXl().moveY(gametitle.size()+1);
        LabelNoFrame *label_main_image = layout.movetoX(2).moveY(gametitle.size()+1).autoX(true)
            .addLabelNoFrame("mainimage", main_image[0].size(), main_image.size(), main_image);
        //LabelNoFrame *label_title = ui.add_control<LabelNoFrame>(page_menu, "title", (SCREEN_WIDTH-game_title_width)/2, game_title_dty, game_title_width, gametitle.size(), gametitle);
        //LabelNoFrame *label_main_image = ui.add_control<LabelNoFrame>(page_menu, "mainimage", 1, game_title_height+game_title_dty+1, main_image_width, main_image.size(), main_image);
        unsigned int button_width = SCREEN_WIDTH-main_image_width-4;
        unsigned int button_height = (SCREEN_HEIGHT-game_title_height)/4-5;
        const unsigned int menubtndy = 8;
        //unsigned int menux0 = layout.moveX(2).getX();
        Label *label_menuinfo = layout.moveX(-3)
            .addLabel("menuinfo", button_width, 6, vector<vector<Pixel>>{});
        ButtonNoFrame *btn_startgame = layout.moveX(-1).moveY(8).putXl().autoX(false).autoY(true)
            .addButtonNoFrame("startgame", button_width, 3, vector<vector<string>>{{" "},split_str("启动")}, color_gray, color_black, color_gray_light);
        ButtonNoFrame *btn_achievement = layout.moveY(1)
            .addButtonNoFrame("achievement", button_width, button_height, vector<vector<string>>{{" "},split_str("成就")}, color_gray, color_black, color_gray_light);
        ButtonNoFrame *btn_settings = layout.moveY(1)
            .addButtonNoFrame("settings", button_width, button_height, vector<vector<string>>{{" "},split_str("设置")}, color_gray, color_black, color_gray_light);
        ButtonNoFrame *btn_exit = layout.moveY(1)
            .addButtonNoFrame("exit", button_width, button_height, vector<vector<string>>{{" "},split_str("退出")}, color_gray, color_black, color_gray_light);
        //Label *label_menuinfo = ui.add_control<Label>(page_menu, "menuinfo", main_image_width, game_title_height+game_title_dty+1, button_width, menubtndy-2, vector<vector<Pixel>>{str2Pixel(split_str("[ OK ]已接入远程终端!"))});
        //ButtonNoFrame *btn_startgame = ui.add_control<ButtonNoFrame>(page_menu, "startgame", main_image_width+1, game_title_height+game_title_dty+1+menubtndy, button_width, button_height, vector<vector<string>>{{" "},split_str("启动")}, Color{50,50,50}, color_black, Color{100,100,100});
        //ButtonNoFrame *btn_achievement = ui.add_control<ButtonNoFrame>(page_menu, "achievement", main_image_width+1, game_title_height+game_title_dty+button_height+2+menubtndy, button_width, button_height, vector<vector<string>>{{" "},split_str("成就")}, Color{50,50,50}, color_black, Color{100,100,100});
        //ButtonNoFrame *btn_settings = ui.add_control<ButtonNoFrame>(page_menu, "settings",  main_image_width+1, game_title_height+game_title_dty+2*button_height+3+menubtndy, button_width, button_height, vector<vector<string>>{{" "},split_str("设置")}, Color{50,50,50}, color_black, Color{100,100,100});
        //ButtonNoFrame *btn_exit = ui.add_control<ButtonNoFrame>(page_menu, "exit",  main_image_width+1, game_title_height+game_title_dty+3*button_height+4+menubtndy, button_width, button_height, vector<vector<string>>{{" "},split_str("退出")}, Color{50,50,50}, color_black, Color{100,100,100});

        unsigned int counter_menuinfo = 0;
        auto update_menuinfo = [&](vector<Pixel> line){
            auto data = label_menuinfo->get_data();
            if (counter_menuinfo<data.size()){
                data[counter_menuinfo] = line;
                ++counter_menuinfo;
            }else{
                for (int i=1; i<data.size(); ++i){
                    data[i-1] = data[i];
                }
                data[data.size()-1] = line;
            }
            label_menuinfo->set_data(data);
        };
        
        Timer *timer_update_menuinfo = ui.add_timer(500, false);
        // Timer *timer = ui.add_timer(500, false);
        //     update_menuinfo(str2Pixel(split_str("$> mount")));
        //     timer->set_on_timeout([&](UI *ui){
        //         update_menuinfo(str2Pixel(split_str("[INFO]正在获取世界列表")));
        //         timer->set_on_timeout([&](UI *ui){
        //             update_worldopinfo(str2Pixel(split_str("[ OK ]世界列表读取完成"),{50,255,50},{50,50,50}));
        //             ui->switch_page(page_chooseworld);
        //         });
        //         timer->start();
        //     });
        //     timer->start();

        btn_exit->set_on_pressed([&](){
            //update_menuinfo(str2Pixel(split_str("$> exit")));
            for (int i=0; i<4; ++i){
                label_menuinfo->set_pixel(i+3, counter_menuinfo-1, {std::string(1, "exit"[i]), color_white, color_black});
            }
            timer_update_menuinfo->set_on_timeout([&](){
                update_menuinfo(str2Pixel(split_str("[INFO]正在关闭连接...")));
                timer_update_menuinfo->set_on_timeout([&](){
                    ui.quit();
                });
                timer_update_menuinfo->start();
            });
            timer_update_menuinfo->start();
        });
        btn_settings->set_on_pressed([&](){
            //update_menuinfo(str2Pixel(split_str("$> config")));
            for (int i=0; i<6; ++i){
                label_menuinfo->set_pixel(i+3, counter_menuinfo-1, {std::string(1, "config"[i]), color_white, color_black});
            }
            timer_update_menuinfo->set_on_timeout([&](){
                ui.switch_page(page_settings);
            });
            timer_update_menuinfo->start();
        });
        btn_achievement->set_on_pressed([&](){
            //update_menuinfo(str2Pixel(split_str("$> stats")));
            for (int i=0; i<5; ++i){
                label_menuinfo->set_pixel(i+3, counter_menuinfo-1, {std::string(1, "stats"[i]), color_white, color_black});
            }
            timer_update_menuinfo->set_on_timeout([&](){
                update_menuinfo(str2Pixel(split_str("[INFO]正在载入数据...")));
                timer_update_menuinfo->set_on_timeout([&](){
                    ui.switch_page(page_achievement);
                });
                timer_update_menuinfo->start();
            });
            timer_update_menuinfo->start();
            //ui.switch_page(page_settings);
        });

        // ui.set_page_behavior(page_menu, [&](UI *ui){
        //     auto [res_mouse, res_key] = ui->get_console_events();
        //     auto [get_mouse, mouse_event] = res_mouse;
        //     auto [get_key, key_events] = res_key;
        //     for (auto &control: ui->get_controls(page_menu)){
        //         if (auto *interactive = dynamic_cast<Control*>(control.get())){
        //             if (get_mouse){
        //                 interactive->handle_mouse_event(mouse_event);
        //             }
        //             if (get_key){
        //                 interactive->handle_key_event(key_events);
        //             }
        //         }
        //         control->draw();
        //     }
        // });

        //page chooseworld
        int chooseid = -1;
        unsigned int worldpage = 0;
        std::pair<string, GameInit> choosing_worlddata = {"", {}};
        WorldShowOrder world_showorder = SORT_BY_TIME_U;
        unsigned int bottom_zone_dy = 5;
        unsigned int page_btn_width = 7;
        unsigned int centerwidth = SCREEN_WIDTH-page_btn_width*2;
        unsigned int world_label_height = SCREEN_HEIGHT-game_title_height-bottom_zone_dy;

        LabelNoFrame *label_game_title0 = layout.set_page(page_chooseworld).equalX(2,1).moveX(-game_title_width/2).movetoY(2).putXr().autoX(true).autoY(true)
            .addLabelNoFrame("gametitle0", game_title_width, gametitle.size(), gametitle);
        ButtonNoFrame *btn_showorder = layout.moveX(-6)
            .addButtonNoFrame("labelshowmode", 26, 1, vector<vector<string>>{split_str("排列顺序: 按创建时间(升序)")}, color_btn_normal, color_black, color_btn_normal_hovered);   
        Label *label_world0 = layout.putXl().autoX(false).autoY(false)//.moveX(-2)//-2 for test
            .addLabel("labelworld0", centerwidth - 2, 5);
        Button *btn_chooseworld0 = layout.moveX(-2).moveY(2)
            .addButton("btnchoose0", 6, 1, vector<vector<string>>{split_str(" 选择 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Label *label_world1 = layout.moveX(2).moveY(5)
            .addLabel("labelworld1", centerwidth - 2, 5);
        tempy = layout.getY()+1;
        Button *btn_chooseworld1 = layout.moveX(-2).moveY(2)
            .addButton("btnchoose1", 6, 1, vector<vector<string>>{split_str(" 选择 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Label *label_world2 = layout.moveX(2).moveY(5)
            .addLabel("labelworld2", centerwidth - 2, 5);
        Button *btn_chooseworld2 = layout.moveX(-2).moveY(2)
            .addButton("btnchoose2", 6, 1, vector<vector<string>>{split_str(" 选择 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // 翻页按钮（左侧和右侧）
        Button *btn_nextpage = layout.moveX(3).movetoY(tempy).putXr()
            .addButton("btnnextpage", 2, 3, vector<vector<string>>{{"下",""},{"一",""},{"页",""}}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Button *btn_lastpage = layout.movetoX(2).autoX(true).autoY(true)
            .addButton("btnlastpage", 2, 3, vector<vector<string>>{{"上",""},{"一",""},{"页",""}}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        LabelNoFrame *label_world_opinfo = layout.moveX(2).moveY(9).autoX(false).autoY(false)
            .addLabelNoFrame("labelworldopinfo", centerwidth - 2, 3, vector<vector<Pixel>>{
                str2Pixel(split_str(" "),{255,255,255},{50,50,50}),
                str2Pixel(split_str(" "),{255,255,255},{50,50,50}),
                str2Pixel(split_str(" "),{255,255,255},{50,50,50})//[ OK ]世界列表读取成功!//50,255,50//[INFO]等待新指令...
            });
        LabelNoFrame *label_world_pages = layout.equalX(2,1).moveX(-2).moveY(-1)
            .addLabelNoFrame("labelworldpage", 5, 1, vector<vector<Pixel>>{str2Pixel(split_str("01/01"),{255,255,255},{0,0,0})});
        Button *btn_delworld = layout.moveY(4).moveX(2).putXl()
            .addButton("btndelworld", 10, 1, vector<vector<string>>{split_str(" 删除世界 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Button *btn_newworld = layout.moveX(1).putXr()
            .addButton("btnnewworld", 10, 1, vector<vector<string>>{split_str("创建新世界")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Button *btn_back2menu = layout.movetoX(3)
            .addButton("btnbackmenu", 16, 1, vector<vector<string>>{split_str("      取消      ")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);
        Button *btn_startworld = layout.moveXr().moveX(-2).putXl().addButton("labelstartworld", 16, 1,
            vector<vector<string>>{split_str("      运行      ")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);
        // LabelNoFrame *label_game_title0 = ui.add_control<LabelNoFrame>(page_chooseworld, "gametitle0", (SCREEN_WIDTH-game_title_width)/2, 2, game_title_width, gametitle.size(), gametitle);
        // ButtonNoFrame *btn_showorder = ui.add_control<ButtonNoFrame>(page_chooseworld, "labelshowmode", SCREEN_WIDTH-27,game_title_height+2,20,1,vector<vector<string>>{split_str("排列顺序: 按创建时间")}, color_btn_normal, color_black, color_btn_normal_hovered);
        // Label *label_world0 = ui.add_control<Label>(page_chooseworld, "labelworld0", page_btn_width, game_title_height+3, (centerwidth-2), (world_label_height-11)/3);
        // Label *label_world1 = ui.add_control<Label>(page_chooseworld, "labelworld1", page_btn_width, game_title_height+5+(world_label_height-11)/3, (centerwidth-2), (world_label_height-11)/3);
        // Label *label_world2 = ui.add_control<Label>(page_chooseworld, "labelworld2", page_btn_width, game_title_height+7+2*(world_label_height-11)/3, (centerwidth-2), (world_label_height-11)/3);
        // Button *btn_chooseworld0 = ui.add_control<Button>(page_chooseworld, "btnchoose0", page_btn_width+centerwidth-10, game_title_height+(world_label_height-11)/3, 6,1, vector<vector<string>>{split_str(" 选择 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // Button *btn_chooseworld1 = ui.add_control<Button>(page_chooseworld, "btnchoose1", page_btn_width+centerwidth-10, game_title_height+7+(world_label_height-11)/3, 6,1, vector<vector<string>>{split_str(" 选择 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // Button *btn_chooseworld2 = ui.add_control<Button>(page_chooseworld, "btnchoose2", page_btn_width+centerwidth-10, game_title_height+14+(world_label_height-11)/3, 6,1, vector<vector<string>>{split_str(" 选择 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // Button *btn_lastpage = ui.add_control<Button>(page_chooseworld, "btnlastpage", 2, (SCREEN_HEIGHT-5)/2+1, 2, 3, vector<vector<string>>{{"上",""},
        //                                                                                                                                       {"一",""},
        //                                                                                                                                       {"页",""}}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // Button *btn_nextpage = ui.add_control<Button>(page_chooseworld, "btnnextpage", SCREEN_WIDTH-6, (SCREEN_HEIGHT-5)/2+1, 2, 3, vector<vector<string>>{{"下",""},
        //                                                                                                                                                    {"一",""},
        //                                                                                                                                                    {"页",""}}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // Button *btn_delworld = ui.add_control<Button>(page_chooseworld, "btndelworld", SCREEN_WIDTH/2-12, SCREEN_HEIGHT-4, 10 ,1, vector<vector<string>>{split_str(" 删除世界 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // Button *btn_newworld = ui.add_control<Button>(page_chooseworld, "btnnewworld", SCREEN_WIDTH/2+1, SCREEN_HEIGHT-4, 10 ,1, vector<vector<string>>{split_str("创建新世界")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // LabelNoFrame *label_world_pages = ui.add_control<LabelNoFrame>(page_chooseworld, "labelworldpage", (SCREEN_WIDTH-7)/2+2, SCREEN_HEIGHT-bottom_zone_dy-2, 5, 1, vector<vector<Pixel>>{str2Pixel(split_str("01/01"),{255,255,255},{0,0,0})});
        // LabelNoFrame *label_world_opinfo = ui.add_control<LabelNoFrame>(page_chooseworld, "labelworldopinfo", page_btn_width, SCREEN_HEIGHT-bottom_zone_dy-1, (centerwidth-2), 2, vector<vector<Pixel>>{str2Pixel(split_str("[ OK ]世界列表读取成功!"),{50,255,50},{50,50,50}),
        //                                                                                                                                                                                                 str2Pixel(split_str("[INFO]等待新指令..."),{255,255,255},{50,50,50})});
        // Button *btn_back2menu = ui.add_control<Button>(page_chooseworld, "btnbackmenu", 3, SCREEN_HEIGHT-bottom_zone_dy+1, 16, 1, vector<vector<string>>{split_str("      取消      ")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);
        // Button *btn_startworld = ui.add_control<Button>(page_chooseworld, "labelstartworld", SCREEN_WIDTH-21, SCREEN_HEIGHT-bottom_zone_dy+1, 16, 1,vector<vector<string>>{split_str("      运行      ")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);

        auto update_showworldlabel{[&](){
            int readid = worldpage*3;
            if (readid<worlds_data.size()){
                const auto &temp = worlds_data[readid];
                label_world0->set_data({str2Pixel(split_str(temp.first),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str("世界大小: "+std::to_string(temp.second.worldsize)+"; 时间限制: "+std::to_string(temp.second.gametime)),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("任务要求:")+((temp.second.wincondition&1)?"完全收集;":"不限收集;")+((temp.second.wincondition&2)?"成功逃离;":"无需逃离;")+((temp.second.wincondition&4)?"时间耗尽判胜":"时间耗尽判负")),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("创建时间: ")+format_time(temp.second.created_time)),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("尝试次数: ")+std::to_string(temp.second.starttimes)+"; 成功次数: "+std::to_string(temp.second.wintimes)))});
            }else{
                label_world0->set_data({str2Pixel(split_str("空槽位"),{255,255,255},{0,0,0})});
            }
            if (readid+1<worlds_data.size()){
                const auto &temp = worlds_data[readid+1];
                label_world1->set_data({str2Pixel(split_str(temp.first),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str("世界大小: "+std::to_string(temp.second.worldsize)+"; 时间限制: "+std::to_string(temp.second.gametime)),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("任务要求:")+((temp.second.wincondition&1)?"完全收集;":"不限收集;")+((temp.second.wincondition&2)?"成功逃离;":"无需逃离;")+((temp.second.wincondition&4)?"时间耗尽判胜":"时间耗尽判负")),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("创建时间: ")+format_time(temp.second.created_time)),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("尝试次数: ")+std::to_string(temp.second.starttimes)+"; 成功次数: "+std::to_string(temp.second.wintimes)))});
            }else{
                label_world1->set_data({str2Pixel(split_str("空槽位"),{255,255,255},{0,0,0})});
            }
            if (readid+2<worlds_data.size()){
                const auto &temp = worlds_data[readid+2];
                label_world2->set_data({str2Pixel(split_str(temp.first),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str("世界大小: "+std::to_string(temp.second.worldsize)+"; 时间限制: "+std::to_string(temp.second.gametime)),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("任务要求:")+((temp.second.wincondition&1)?"完全收集;":"不限收集;")+((temp.second.wincondition&2)?"成功逃离;":"无需逃离;")+((temp.second.wincondition&4)?"时间耗尽判胜":"时间耗尽判负")),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("创建时间: ")+format_time(temp.second.created_time)),{255,255,255},{0,0,0}),
                                        str2Pixel(split_str(string("尝试次数: ")+std::to_string(temp.second.starttimes)+"; 成功次数: "+std::to_string(temp.second.wintimes)))});
            }else{
                label_world2->set_data({str2Pixel(split_str("空槽位"),{255,255,255},{0,0,0})});
            }
        }};

        auto update_worldopinfo{[&](vector<Pixel> newline){
            label_world_opinfo->set_data({label_world_opinfo->get_data()[1],label_world_opinfo->get_data()[2],newline});
        }};

        //from page menu
        btn_startgame->set_on_pressed([&](){
            //update_menuinfo(str2Pixel(split_str("$> mount")));
            for (int i=0; i<5; ++i){
                label_menuinfo->set_pixel(i+3, counter_menuinfo-1, {std::string(1, "mount"[i]), color_white, color_black});
            }
            timer_update_menuinfo->set_on_timeout([&](){
                update_menuinfo(str2Pixel(split_str("[INFO]正在获取世界列表")));
                timer_update_menuinfo->set_on_timeout([&](){
                    update_worldopinfo(str2Pixel(split_str("[ OK ]世界列表读取完成"),{50,255,50},color_gray));
                    ui.switch_page(page_chooseworld);
                });
                timer_update_menuinfo->start();
            });
            timer_update_menuinfo->start();
        });

        ui.set_openpage_behavior(page_chooseworld, [&](){
            //初次加载
            update_worlds_data(worlds_data);
            // label_world_opinfo->set_data({str2Pixel(split_str(" "),{255,255,255},{50,50,50}),
            //                               str2Pixel(split_str("[ OK ]世界列表读取成功!"),{50,255,50},{50,50,50}),
            //                               str2Pixel(split_str("[INFO]等待新指令..."),{255,255,255},{50,50,50})});
            int worlds_page_total = 1;
            if (worlds_data.size()>0){
                worlds_page_total = (worlds_data.size()+2)/3;
            }
            string total_page_txt;
            if (worlds_page_total<10){
                total_page_txt = "0"+std::to_string(worlds_page_total);
            }else{
                total_page_txt = std::to_string(worlds_page_total);
            }
            label_world_pages->set_data({str2Pixel(split_str("01/"+total_page_txt),{255,255,255},{0,0,0})});
            world_showorder = SORT_BY_TIME_U;
            btn_showorder->set_data(vector<vector<string>>{split_str("排列顺序: 按创建时间(升序)")});
            sort_worlds(worlds_data, world_showorder);
            chooseid = -1;
            worldpage = 0;
            choosing_worlddata = {"", {}};
            update_showworldlabel();
        });

        btn_chooseworld0->set_on_pressed([&](){
            if (worldpage*3<worlds_data.size()){
                chooseid = 0;
                choosing_worlddata = worlds_data[worldpage*3];
                update_worldopinfo(str2Pixel(split_str("[ OK ]已选中世界"+std::to_string(worldpage*3)),{10,255,10},color_gray));
            }else{
                update_worldopinfo(str2Pixel(split_str("[WARN]该档位空缺!"),{255,255,0},color_gray));
                //label_world_opinfo->set_data({label_world_opinfo->get_data()[1],str2Pixel(split_str("[WARN]该档位空缺!"),{255,255,0},{50,50,50})});
            }
        });
        btn_chooseworld1->set_on_pressed([&](){
            if (worldpage*3+1<worlds_data.size()){
                chooseid = 1;
                choosing_worlddata = worlds_data[worldpage*3+1];
                update_worldopinfo(str2Pixel(split_str("[ OK ]已选中世界"+std::to_string(worldpage*3+1)),{10,255,10},color_gray));
            }else{
                update_worldopinfo(str2Pixel(split_str("[WARN]该档位空缺!"),{255,255,0},color_gray));
            }         
        });
        btn_chooseworld2->set_on_pressed([&](){
            if (worldpage*3+2<worlds_data.size()){
                chooseid = 2;
                choosing_worlddata = worlds_data[worldpage*3+2];
                update_worldopinfo(str2Pixel(split_str("[ OK ]已选中世界"+std::to_string(worldpage*3+2)),{10,255,10},color_gray));
            }else{
                update_worldopinfo(str2Pixel(split_str("[WARN]该档位空缺!"),{255,255,0},color_gray));
            }
        });
        btn_back2menu->set_on_pressed([&](){
            update_menuinfo(str2Pixel(split_str("$> ")));
            ui.switch_page(page_menu);
        });
        btn_newworld->set_on_pressed([&](){
            ui.switch_page(page_genworld);
        });
        
        btn_lastpage->set_on_pressed([&](){
            if (worldpage>0){
                --worldpage;
                update_showworldlabel();
                string current_page_txt;
                if (worldpage<9){
                    current_page_txt = "0"+std::to_string(worldpage+1);
                }else{
                    current_page_txt = std::to_string(worldpage+1);
                }
                int worlds_page_total = 1;
                if (worlds_data.size()>0){
                    worlds_page_total = (worlds_data.size()+2)/3;
                }
                string total_page_txt;
                if (worlds_page_total<10){
                    total_page_txt = "0"+std::to_string(worlds_page_total);
                }else{
                    total_page_txt = std::to_string(worlds_page_total);
                }
                label_world_pages->set_data({str2Pixel(split_str(current_page_txt+"/"+total_page_txt),{255,255,255},{0,0,0})});
            }else{
                update_worldopinfo(str2Pixel(split_str("[WARN]您已到达数据边界!"),{255,255,0},color_gray));
                //label_world_opinfo->set_data({label_world_opinfo->get_data()[1],label_world_opinfo->get_data()[2],str2Pixel(split_str("[WARN]您已到达数据边界!"),{255,255,0},{50,50,50})});
            }
        });
        btn_nextpage->set_on_pressed([&](){
            if (worldpage*3+3<worlds_data.size()){
                ++worldpage;
                update_showworldlabel();
                string current_page_txt;
                if (worldpage<9){
                    current_page_txt = "0"+std::to_string(worldpage+1);
                }else{
                    current_page_txt = std::to_string(worldpage+1);
                }
                int worlds_page_total = 1;
                if (worlds_data.size()>0){
                    worlds_page_total = (worlds_data.size()+2)/3;
                }
                string total_page_txt;
                if (worlds_page_total<10){
                    total_page_txt = "0"+std::to_string(worlds_page_total);
                }else{
                    total_page_txt = std::to_string(worlds_page_total);
                }
                label_world_pages->set_data({str2Pixel(split_str(current_page_txt+"/"+total_page_txt),{255,255,255},{0,0,0})});
            }else{
                update_worldopinfo(str2Pixel(split_str("[WARN]您已到达数据边界!"),{255,255,0},color_gray));
                //label_world_opinfo->set_data({label_world_opinfo->get_data()[1],label_world_opinfo->get_data()[2],str2Pixel(split_str("[WARN]您已到达数据边界!"),{255,255,0},{50,50,50})});
            }
        });

        btn_showorder->set_on_pressed([&](){
            switch (world_showorder){
                case SORT_BY_TIME_U:
                    world_showorder = SORT_BY_TIME_D;
                    btn_showorder->set_data(vector<vector<string>>{split_str("排列顺序: 按创建时间(降序)")});
                    break;
                case SORT_BY_TIME_D:
                    world_showorder = SORT_BY_ABC_U;
                    btn_showorder->set_data(vector<vector<string>>{split_str("排列顺序: 按世界名称(升序)")});
                    break;
                case SORT_BY_ABC_U:
                    world_showorder = SORT_BY_ABC_D;
                    btn_showorder->set_data(vector<vector<string>>{split_str("排列顺序: 按世界名称(降序)")});
                    break;
                case SORT_BY_ABC_D:
                    world_showorder = SORT_BY_PLAYTIMES_U;
                    btn_showorder->set_data(vector<vector<string>>{split_str("排列顺序: 按游玩次数(升序)")});
                    break;
                case SORT_BY_PLAYTIMES_U:
                    world_showorder = SORT_BY_PLAYTIMES_D;
                    btn_showorder->set_data(vector<vector<string>>{split_str("排列顺序: 按游玩次数(降序)")});
                    break;
                case SORT_BY_PLAYTIMES_D:
                    world_showorder = SORT_BY_TIME_U;
                    btn_showorder->set_data(vector<vector<string>>{split_str("排列顺序: 按创建时间(升序)")});
                    break;
            }
            sort_worlds(worlds_data, world_showorder);
            update_showworldlabel();
        });

        btn_startworld->set_on_pressed([&](){
            if (choosing_worlddata.first.empty()){
                update_worldopinfo(str2Pixel(split_str("[WARN]请先选择一个世界!"),{255,255,0},color_gray));
                //label_world_opinfo->set_data({label_world_opinfo->get_data()[1],str2Pixel(split_str("[WARN]请先选择一个世界!"),{255,255,0},{50,50,50})});
                return;
            }
            GameInit initializer0 = choosing_worlddata.second;
            if (initializer0.starttimes<INT_MAX){
                ++initializer0.starttimes;
                if (!update_game_initializer(initializer0, "wd_"+choosing_worlddata.first+".dat")){
                    update_worldopinfo(str2Pixel(split_str("[ERROR]写入数据失败!"),{255,255,0},color_gray));
                    //label_world_opinfo->set_data({label_world_opinfo->get_data()[1],str2Pixel(split_str("[ERROR]写入数据失败!"),{255,255,0},{50,50,50})});
                    --initializer0.starttimes;
                    return;
                };
            }
            int worldsize, worldseed, runtimeseed, gametime;
            double breakwallrate = initializer0.breakwall_rate_max;
            if (initializer0.worldsize == -1){
                worldsize = gen_random_int(random, 2);
            }else{
                worldsize = initializer0.worldsize;
            }
            if (initializer0.worldseed == -1){
                worldseed = gen_random_int(random, 9);
            }else{
                worldseed = initializer0.worldseed;
            }
            if (initializer0.runtimeseed == -1){
                runtimeseed = gen_random_int(random, 9);
            }else{
                runtimeseed = initializer0.runtimeseed;
            }
            if (initializer0.gametime == -1){
                gametime = gen_random_int(random, 4);
            }else{
                gametime = initializer0.gametime;
            }
            // if (initializer0.breakwall_rate_max == -1 || initializer0.breakwall_rate_max >= 0){
            //     breakwallrate = initializer0.breakwall_rate_max;//breakwallrate = std::uniform_real_distribution<double>(0.0,1.0)(random);
            // }else{
            //     breakwallrate = initializer0.breakwall_rate_max;
            // }
            WinCondition wincondition0 = {static_cast<bool>(initializer0.wincondition&1), static_cast<bool>(initializer0.wincondition&2), static_cast<bool>(initializer0.wincondition&4)};
            game_ptr = std::make_unique<Game>(
                ui, 
                config,
                "C:\\"+choosing_worlddata.first,
                worldsize,
                worldseed,
                runtimeseed,
                breakwallrate,
                wincondition0,
                gametime,
                -1,-1,-1,-1,
                initializer0.coin_num,
                initializer0.enemy_num,
                initializer0.barrier_num
            );
            game_ptr->bind_controls(page_game);
            ui.set_mouse_to_monitor_center();
            ui.switch_page(page_game);
        });

        btn_delworld->set_on_pressed([&](){
            if (choosing_worlddata.first.empty()){
                update_worldopinfo(str2Pixel(split_str("[WARN]请先选择一个世界!"),{255,255,0},color_gray));
                //label_world_opinfo->set_data({label_world_opinfo->get_data()[1],str2Pixel(split_str("[WARN]请先选择一个世界!"),{255,255,0},{50,50,50})});
                return;
            }
            
            ui.switch_page(page_delworld);
        });

        //page achievement
        LabelNoFrame *label_game_title_achievement = layout.set_page(page_achievement).equalX(2,1).moveX(-game_title_width/2).movetoY(2).putXr().putYb().autoX(false).autoY(true)
            .addLabelNoFrame("gametitlesetting", game_title_width, gametitle.size(), gametitle);
        

        //page settings
        GlobalConfig tempconfig{};
        LabelNoFrame *label_game_title_settings = layout.set_page(page_settings).equalX(2,1).moveX(-game_title_width/2).movetoY(2).putXr().putYb().autoX(false).autoY(true)
            .addLabelNoFrame("gametitlesetting", game_title_width, gametitle.size(), gametitle);
        LabelNoFrame *label_settings_bgm = layout.moveY(2).equalX(3,1).putXl().autoY(false)
            .addLabelNoFrame("labelstbgmtxt", 8, 1, {str2Pixel(split_str("音乐音量"))});
        Button *btn_bgm_dn = layout.moveY(-1).equalX(3,2).putXr().autoX(true)
            .addButton("btnbgmdn", 3, 1, {split_str(" - ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_bgm = layout
            .addInputbox("inputboxbgm", 5, split_str("100"), 3, color_inputbox_txt);
        Button *btn_bgm_up = layout.autoY(true)
            .addButton("btnbgmup", 3, 1, {split_str(" + ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        LabelNoFrame *label_settings_sound = layout.moveY(1).equalX(3,1).putXl().autoY(false)
            .addLabelNoFrame("labelsoundtxt", 8, 1, {str2Pixel(split_str("音效音量"))});
        Button *btn_sound_dn= layout.moveY(-1).equalX(3,2).putXr()
            .addButton("btnsounddn", 3, 1, {split_str(" - ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_sound = layout
            .addInputbox("inputboxsound", 5, split_str("100"), 3, color_inputbox_txt);
        Button *btn_sound_up = layout.autoY(true)
            .addButton("btnsoundup", 3, 1, {split_str(" + ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        LabelNoFrame *label_settings_sensitivity = layout.moveY(1).equalX(3,1).moveX(2).putXl().autoY(false)
            .addLabelNoFrame("labelsensitivitytxt", 10, 1, {str2Pixel(split_str("视角灵敏度"))});
        Button *btn_sensitivity_dn = layout.moveY(-1).equalX(3,2).putXr()
            .addButton("btnsensitivitydn", 3, 1, {split_str(" - ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_sensitivity = layout
            .addInputbox("inputboxsensitivity", 5, split_str("50"), 3, color_inputbox_txt);
        Button *btn_sensitivity_up = layout.autoY(true)
            .addButton("btnsensitivityup", 3, 1, {split_str(" + ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);

        Button *btn_cancel_config = layout.equalX(4,1).moveX(5).moveYb().putYt().putXl().autoY(false)
            .addButton("btncancelconfig", 16, 1, vector<vector<string>>{split_str("取消")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);    
        Button *btn_confirm_config = layout.equalX(4,3).moveX(-5).putXr()
            .addButton("btnconfirmconfig", 16, 1, vector<vector<string>>{split_str("确定")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);
        Button *btn_default_config = layout.equalX(2,1).moveX(-9).autoY(true)
            .addButton("btndefaultconfig", 16, 1, {split_str("重置为默认值")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Button *btn_reset_all = layout.moveY(-1).moveXr().moveX(-2).putXl().autoY(false)
            .addButton("btnresetall", 14, 1, {split_str("*清除全部数据*")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);
        LabelNoFrame *label_version = layout.movetoX(3).putXr()
            .addLabelNoFrame("labelversion", 50, 1, {str2Pixel(split_str("程序版本: "+std::to_string(PROJ_VERSION)))});

        ui.set_openpage_behavior(page_settings, [&](){
            tempconfig = config;
            inputbox_bgm->set_data(split_str(std::to_string(tempconfig.bgm)));
            inputbox_sound->set_data(split_str(std::to_string(tempconfig.sound)));
            inputbox_sensitivity->set_data(split_str(std::to_string(tempconfig.sensitivity)));
        });

        btn_bgm_dn->set_on_pressed([&](){
            try{
                int bgm = std::stoi(inputbox_bgm->get_str());
                if (bgm>0){
                    --bgm;
                    inputbox_bgm->set_data(split_str(std::to_string(bgm)));
                    // vector<string> bgmstr = split_str(std::to_string(bgm));
                    // bgmstr.insert(bgmstr.begin(), 3-bgmstr.size(), " ");
                }
            }catch(...){
                inputbox_bgm->set_data(split_str("0"));
            }
        });
        btn_bgm_up->set_on_pressed([&](){
            try{
                int bgm = std::stoi(inputbox_bgm->get_str());
                if (bgm<100){
                    ++bgm;
                    inputbox_bgm->set_data(split_str(std::to_string(bgm)));
                    // vector<string> bgmstr = split_str(std::to_string(bgm));
                    // bgmstr.insert(bgmstr.begin(), 3-bgmstr.size(), " ");
                }
            }catch(...){
                inputbox_bgm->set_data(split_str("100"));
            }
        });
        btn_sound_dn->set_on_pressed([&](){
            try{
                int sound = std::stoi(inputbox_sound->get_str());
                if (sound>0){
                    --sound;
                    inputbox_sound->set_data(split_str(std::to_string(sound)));
                    // vector<string> soundstr = split_str(std::to_string(sound));
                    // soundstr.insert(soundstr.begin(), 3-soundstr.size(), " ");
                }
            }catch(...){
                inputbox_sound->set_data(split_str("0"));
            }
        });
        btn_sound_up->set_on_pressed([&](){
            try{
                int sound = std::stoi(inputbox_sound->get_str());
                if (sound<100){
                    ++sound;
                    inputbox_sound->set_data(split_str(std::to_string(sound)));
                    // vector<string> soundstr = split_str(std::to_string(sound));
                    // soundstr.insert(soundstr.begin(), 3-soundstr.size(), " ");
                }
            }catch(...){
                inputbox_sound->set_data(split_str("100"));
            }
        });
        btn_sensitivity_dn->set_on_pressed([&](){
            try{
                int sensitivity = std::stoi(inputbox_sensitivity->get_str());
                if (sensitivity>0){
                    --sensitivity;
                    inputbox_sensitivity->set_data(split_str(std::to_string(sensitivity)));
                    // vector<string> sensitivitystr = split_str(std::to_string(sensitivity));
                    // sensitivitystr.insert(sensitivitystr.begin(), 3-sensitivitystr.size(), " ");
                }
            }catch(...){
                inputbox_sensitivity->set_data(split_str("0"));
            }
        });
        btn_sensitivity_up->set_on_pressed([&](){
            try{
                int sensitivity = std::stoi(inputbox_sensitivity->get_str());
                if (sensitivity<100){
                    ++sensitivity;
                    inputbox_sensitivity->set_data(split_str(std::to_string(sensitivity)));
                    //vector<string> sensitivitystr = split_str(std::to_string(sensitivity));
                    //sensitivitystr.insert(sensitivitystr.begin(), 3-sensitivitystr.size(), " ");
                }
            }catch(...){
                inputbox_sensitivity->set_data(split_str("100"));
            }
        });

        inputbox_bgm->set_on_end_input([&](){
            try{
                int bgm = std::stoi(inputbox_bgm->get_str());
                if (bgm<0){
                    bgm = 0;
                }else if (bgm>100){
                    bgm = 100;
                }
                inputbox_bgm->set_data(split_str(std::to_string(bgm)));
            }catch(...){
                inputbox_bgm->set_data(split_str("100"));
            }
        });
        inputbox_sound->set_on_end_input([&](){
            try{
                int sound = std::stoi(inputbox_sound->get_str());
                if (sound<0){
                    sound = 0;
                }else if (sound>100){
                    sound = 100;
                }
                inputbox_sound->set_data(split_str(std::to_string(sound)));
            }catch(...){
                inputbox_sound->set_data(split_str("100"));
            }
        });
        inputbox_sensitivity->set_on_end_input([&](){
            try{
                int sensitivity = std::stoi(inputbox_sensitivity->get_str());
                if (sensitivity<0){
                    sensitivity = 0;
                }else if (sensitivity>100){
                    sensitivity = 100;
                }
                inputbox_sensitivity->set_data(split_str(std::to_string(sensitivity)));
            }catch(...){
                inputbox_sensitivity->set_data(split_str("50"));
            }
        });

        btn_cancel_config->set_on_pressed([&](){
            update_menuinfo(str2Pixel(split_str("$> ")));
            ui.switch_page(page_menu);
        });
        btn_confirm_config->set_on_pressed([&](){
            try{
                int bgm = std::stoi(inputbox_bgm->get_str());
                if (bgm<0){
                    bgm = 0;
                }else if (bgm>100){
                    bgm = 100;
                }
                config.bgm = bgm;
            }catch(...){
                config.bgm = 100;
            }
            try{
                int sound = std::stoi(inputbox_sound->get_str());
                if (sound<0){
                    sound = 0;
                }else if (sound>100){
                    sound = 100;
                }
                config.sound = sound;
            }catch(...){
                config.sound = 100;
            }
            try{
                int sensitivity = std::stoi(inputbox_sensitivity->get_str());
                if (sensitivity<0){
                    sensitivity = 0;
                }else if (sensitivity>100){
                    sensitivity = 100;
                }
                config.sensitivity = sensitivity;
            }catch(...){
                config.sensitivity = 50;
            }
            save_globalconfig(config);
            update_menuinfo(str2Pixel(split_str("[ OK ]配置已保存!")));//label_menuinfo->set_data({label_menuinfo->get_data()[0], label_menuinfo->get_data()[1], label_menuinfo->get_data()[2], str2Pixel(split_str("[INFO]等待指令..."))});
            update_menuinfo(str2Pixel(split_str("$> ")));
            ui.switch_page(page_menu);
        });
        btn_default_config->set_on_pressed([&](){
            inputbox_bgm->set_data(split_str("100"));
            inputbox_sound->set_data(split_str("100"));
            inputbox_sensitivity->set_data(split_str("50"));
        });

        btn_reset_all->set_on_pressed([&](){
            ui.switch_page(page_reset);
        });

        //page reset /////////////////working
        LabelNoFrame *label_game_title_reset = layout.set_page(page_reset).equalX(2,1).moveX(-game_title_width/2).movetoY(2).putXr().putYb().autoX(false).autoY(true)
            .addLabelNoFrame("gametitlereset", game_title_width, gametitle.size(), gametitle);
        vector<string> infotext_reset = split_str("你确定要清除全部数据吗?");
        LabelNoFrame *label_reset_info0 = layout.equalY(2,1).moveY(-2).equalX(2,1).moveX(-static_cast<int>(infotext_reset.size())/2)
            .addLabelNoFrame("label_resetinfo0", 23, 1, {str2Pixel(infotext_reset)});
        vector<string> infotext_reset1 = split_str("这将重置一切内容, 且操作无法撤销!");
        LabelNoFrame *label_reset_info1 = layout.moveY(1).equalX(2,1).moveX(-static_cast<int>(infotext_reset1.size())/2)
            .addLabelNoFrame("label_resetinfo1", 33, 1, {str2Pixel(infotext_reset1)});
        Button *btn_cancel_reset = layout.equalX(3,1).moveX(5).moveYb().putYt().putXl().autoY(false)
            .addButton("btncancelreset", 16, 1, {split_str("取消")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);    
        Button *btn_confirm_reset = layout.equalX(3,2).moveX(-5).putXr()
            .addButton("btnconfirmreset", 16, 1, {split_str("确定")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);
        btn_cancel_reset->set_on_pressed([&](){
            //update_worldopinfo(str2Pixel(split_str("[INFO]操作已取消"), color_white, color_gray));
            //update_worldopinfo(str2Pixel(split_str("[INFO]页面已重置"),color_white,color_gray));
            ui.switch_page(page_settings);
        });
        btn_confirm_reset->set_on_pressed([&](){
            config.firstplay = true;
            config.bgm = 100;
            config.sound = 100;
            config.sensitivity = 50;
            std::filesystem::path world_dir = "world";
            if (std::filesystem::exists(world_dir)){
                for (const auto& worldfile : std::filesystem::directory_iterator(world_dir)) {
                    if (worldfile.is_regular_file() && worldfile.path().extension() == ".dat") {
                        std::filesystem::remove(worldfile.path());
                    }
                }
            }
            if (save_globalconfig(config)){
                update_menuinfo(str2Pixel(split_str("[ OK ]系统已重置")));
            }else{
                update_menuinfo(str2Pixel(split_str("[ERROR]记录写入失败")));
            }
            // std::filesystem::path worldpath{"world"};
            // worldpath /= "wd_"+choosing_worlddata.first+".dat";
            // try{
            //     if (!std::filesystem::remove(worldpath)){
            //         throw std::runtime_error("[ERROR]删除失败");
            //     }
            //     update_worldopinfo(str2Pixel(split_str("[ OK ]已删除所选世界"), color_white, color_gray));
            // }catch (const std::exception &e) {
            //     update_worldopinfo(str2Pixel(split_str(string("[ERROR]删除世界错误:")+e.what()),{255,0,0},color_gray));
            // }
            update_menuinfo(str2Pixel(split_str("$> ")));
            ui.switch_page(page_menu);
        });

        //page genworld
        WinCondition wincondition{true, true, false};

        LabelNoFrame *label_game_title1 = layout.set_page(page_genworld).equalX(2,1).moveX(-game_title_width/2).movetoY(2).putXr().putYb().autoX(false).autoY(true)
            .addLabelNoFrame("gametitle1", game_title_width, gametitle.size(), gametitle);
        //int value_zone_offset = game_title_height+5;
        //LabelNoFrame *label_game_title1 = ui.add_control<LabelNoFrame>(page_genworld, "gametitle1", (SCREEN_WIDTH-game_title_width)/2, 2, game_title_width, gametitle.size(), gametitle);
        //line0
        //tempy = layout.getY()+1;
        LabelNoFrame *label_world_name = layout.moveY(2).movetoX(2).autoY(false)
            .addLabelNoFrame("labelworldname", 8, 1, {str2Pixel(split_str("世界名称"))});
        Inputbox *inputbox_world_name = layout.moveY(-1).moveXr().moveX(-1).putXl().autoY(true)
            .addInputbox("inputboxworldname", 51, split_str("新的世界"), 50, color_inputbox_txt,color_black);
        LabelNoFrame *label_world_size = layout.movetoX(2).moveY(1).autoY(false).putXr()
            .addLabelNoFrame("labelworldsize", 8, 1, {str2Pixel(split_str("世界大小"))});
        Button *btn_set_random_world_size = layout.equalX(2,1).moveY(-1).moveX(-1).putXl().autoX(true)
            .addButton("genrandomworldsize", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_world_size = layout
            .addInputbox("inputboxworldsize", 21, split_str("10"), 2, color_inputbox_txt, color_black);
        LabelNoFrame *label_vertical_line1y0 = layout.equalX(2,1).putXr()
            .addLabelNoFrame("verticalline1y0", 1, 3, verticalline);
        LabelNoFrame *label_gametime = layout.moveX(1).moveY(1)
            .addLabelNoFrame("labelruntimeseed", 14, 1, {str2Pixel(split_str("时间限制(tick)"))});
        Button *btn_set_random_gametime = layout.moveY(-1).moveXr().moveX(-1).putXl()
            .addButton("genrandomruntimeseed", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_gametime = layout.autoY(true)
            .addInputbox("inputboxruntimeseed", 21, split_str("10800"), 9, color_inputbox_txt, color_black);
        LabelNoFrame *label_world_seed = layout.movetoX(2).moveY(1).autoY(false).putXr()
            .addLabelNoFrame("labelworldseed", 8, 1, {str2Pixel(split_str("世界种子"))});
        Button *btn_set_random_world_seed = layout.equalX(2,1).moveX(-1).putXl().moveY(-1)
            .addButton("genrandomworldseed", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_world_seed = layout
            .addInputbox("inputboxworldseed", 21, split_str("0"), 9, color_inputbox_txt, color_black);
        LabelNoFrame *label_vertical_line2y0 = layout.equalX(2,1).putXr()
            .addLabelNoFrame("verticalline2y0", 1, 3, verticalline);
        LabelNoFrame *label_runtime_seed = layout.moveX(1).moveY(1)
            .addLabelNoFrame("labelruntimeseed", 8, 1, {str2Pixel(split_str("运行种子"))});  
        Button *btn_set_random_runtime_seed = layout.moveY(-1).moveXr().moveX(-1).putXl()
            .addButton("genrandomruntimeseed", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_runtime_seed = layout.autoY(true)
            .addInputbox("inputboxruntimeseed", 21, split_str("0"), 9, color_inputbox_txt, color_black);
        LabelNoFrame *label_breakwallrate = layout.moveY(1).movetoX(2).moveY(-1).putXr().autoY(false)
            .addLabelNoFrame("labelbreakwallrate", 12, 1, {str2Pixel(split_str("最大破墙比例"))});
        Button *btn_set_random_breakwallrate = layout.moveXr().moveX(-1).putXl()
            .addButton("genrandombreakwallrate", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_breakwallrate = layout.autoY(true)
            .addInputbox("inputboxbreakwallrate", 21, split_str("1.0"), 5, color_inputbox_txt, color_black);
        LabelNoFrame *label_collection = layout.movetoX(2).putXr().moveY(1).autoY(false)
            .addLabelNoFrame("labelcollection", 10, 1, {str2Pixel(split_str("收集物数量"))});
        Button *btn_set_random_collection = layout.moveY(-1).equalX(3,1).moveX(-1).putXl()
            .addButton("genrandomcollection", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_collection = layout
            .addInputbox("inputboxcollection", 5, split_str("10"), 3, color_inputbox_txt, color_black);
        LabelNoFrame *label_vertical_line3y0 = layout.equalX(3,1).putXr()
            .addLabelNoFrame("verticalline3y0", 1, 3, verticalline);
        LabelNoFrame *label_enemy = layout.moveX(1).moveY(1)
            .addLabelNoFrame("labelenemy", 8, 1, {str2Pixel(split_str("敌怪数量"))});
        Button *btn_set_random_enemy = layout.equalX(3,2).moveX(-1).moveY(-1).putXl()
            .addButton("genrandomenemy", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_enemy = layout
            .addInputbox("inputboxenemy", 5, split_str("10"), 2, color_inputbox_txt, color_black);
        LabelNoFrame *label_vertical_line3y1 = layout.equalX(3,2).putXr()
            .addLabelNoFrame("verticalline3y1", 1, 3, verticalline);
        LabelNoFrame *label_barrier = layout.moveX(1).moveY(1)
            .addLabelNoFrame("labelbarrier", 8, 1, {str2Pixel(split_str("屏障数量"))});
        Button *btn_set_random_barrier = layout.moveXr().moveX(-1).putXl().moveY(-1)
            .addButton("genrandombarrier", 6, 1, {split_str(" 随机")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        Inputbox *inputbox_barrier = layout.autoY(true)
            .addInputbox("inputboxbarrier", 5, split_str("10"), 3, color_inputbox_txt, color_black);
        LabelNoFrame *label_win_condition_title = layout.movetoX(2).moveY(1).putXr().autoX(false).autoY(false)
            .addLabelNoFrame("winconditiontitle", 8, 1, {str2Pixel(split_str("获胜条件"))});
        LabelNoFrame *label_win_condition_collection = layout.moveY(2)
            .addLabelNoFrame("winconditioncollection", 17, 1, {str2Pixel(split_str("需要完全收集: On "))});
        Button *btn_switch_win_condition_collection = layout.moveY(-1).equalX(3,1).moveX(-1).putXl()
            .addButton("switchwinconditioncollection", 6, 1, {split_str(" 切换")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        LabelNoFrame *label_vertical_line5y0 = layout.moveX(1).putXr()
            .addLabelNoFrame("verticalline5y0", 1, 3, verticalline);
        LabelNoFrame *label_win_condition_arrival = layout.moveX(2).moveY(1)
            .addLabelNoFrame("winconditionarrival", 17, 1, {str2Pixel(split_str("需要到达出口: On "))});
        Button *btn_switch_win_condition_arrival = layout.moveY(-1).equalX(3,2).moveX(-1).putXl()
            .addButton("switchwinconditionarrival", 6, 1, {split_str(" 切换")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        LabelNoFrame *label_vertical_line5y1 = layout.moveX(1).putXr()
            .addLabelNoFrame("verticalline5y1", 1, 3, verticalline);
        LabelNoFrame *label_win_condition_timeout = layout.moveX(2).moveY(1)
            .addLabelNoFrame("winconditiontimeout", 17, 1, {str2Pixel(split_str("时间耗尽判负: On "))});
        Button *btn_switch_win_condition_timeout = layout.moveY(-1).moveXr().moveX(-1).putXl().autoY(true)
            .addButton("switchwinconditiontimeout", 6, 1, {split_str(" 切换")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        LabelNoFrame *label_note_value_set = layout.movetoX(2).moveY(1).putXr()
            .addLabelNoFrame("notevalueset", SCREEN_WIDTH-4, 1, {str2Pixel(split_str("Note: 若输入框填写-1, 每次启动世界时将重新随机取值."))});
        LabelNoFrame *label_genworldopinfo = layout
            .addLabelNoFrame("genworldinfo", SCREEN_WIDTH-4, 1, {str2Pixel(split_str("[INFO]等待确认输入..."),color_white,color_gray)});
        Button *btn_cancel_genworld = layout.equalX(3,1).moveX(5).moveYb().putYt().putXl().autoY(false)
            .addButton("cancelgenworld", 16, 1, {split_str("取消")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);    
        Button *btn_confirm_genworld = layout.equalX(3,2).moveX(-5).putXr()
            .addButton("confirmgenworld", 16, 1, {split_str("确定")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);
        
        btn_set_random_world_size->set_on_pressed([&](){
            inputbox_world_size->set_data(split_str(std::to_string(gen_random_int(random, 2))));
        });
        btn_set_random_world_seed->set_on_pressed([&](){
            inputbox_world_seed->set_data(split_str(std::to_string(gen_random_int(random, 9))));
        });
        btn_set_random_runtime_seed->set_on_pressed([&](){
            inputbox_runtime_seed->set_data(split_str(std::to_string(gen_random_int(random, 9))));
        });
        btn_set_random_gametime->set_on_pressed([&](){
            inputbox_gametime->set_data(split_str(std::to_string(gen_random_int(random, 4))));
        });
        btn_set_random_collection->set_on_pressed([&](){
            inputbox_collection->set_data(split_str(std::to_string(gen_random_int(random, 3))));
        });
        btn_set_random_enemy->set_on_pressed([&](){
            inputbox_enemy->set_data(split_str(std::to_string(gen_random_int(random, 2))));
        });
        btn_set_random_barrier->set_on_pressed([&](){
            inputbox_barrier->set_data(split_str(std::to_string(gen_random_int(random, 3))));
        });
        btn_set_random_breakwallrate->set_on_pressed([&](){
            inputbox_breakwallrate->set_data(split_str(std::to_string(std::uniform_real_distribution<double>(0.0,1.0)(random))));
        });

        btn_switch_win_condition_collection->set_on_pressed([&](){
            if (wincondition.get_all_coin){
                wincondition.get_all_coin = false;
                label_win_condition_collection->set_pixel(15,0,{"f",{255,255,255},{0,0,0}});
                label_win_condition_collection->set_pixel(16,0,{"f",{255,255,255},{0,0,0}});
            }else{
                wincondition.get_all_coin = true;
                label_win_condition_collection->set_pixel(15,0,{"n",{255,255,255},{0,0,0}});
                label_win_condition_collection->set_pixel(16,0,{" ",{255,255,255},{0,0,0}});
            }
        });
        btn_switch_win_condition_arrival->set_on_pressed([&](){
            if (wincondition.arrive_at_end){
                wincondition.arrive_at_end = false;
                label_win_condition_arrival->set_pixel(15,0,{"f",{255,255,255},{0,0,0}});
                label_win_condition_arrival->set_pixel(16,0,{"f",{255,255,255},{0,0,0}});
            }else{
                wincondition.arrive_at_end = true;
                label_win_condition_arrival->set_pixel(15,0,{"n",{255,255,255},{0,0,0}});
                label_win_condition_arrival->set_pixel(16,0,{" ",{255,255,255},{0,0,0}});
            }
        });
        btn_switch_win_condition_timeout->set_on_pressed([&](){
            if (!wincondition.timeout){
                wincondition.timeout = true;
                label_win_condition_timeout->set_pixel(15,0,{"f",{255,255,255},{0,0,0}});
                label_win_condition_timeout->set_pixel(16,0,{"f",{255,255,255},{0,0,0}});
            }else{
                wincondition.timeout = false;
                label_win_condition_timeout->set_pixel(15,0,{"n",{255,255,255},{0,0,0}});
                label_win_condition_timeout->set_pixel(16,0,{" ",{255,255,255},{0,0,0}});
            }
        });

        ui.set_openpage_behavior(page_genworld, [&](){
            label_genworldopinfo->set_data({str2Pixel(split_str("[INFO]等待确认输入..."),color_white,color_gray)});
            inputbox_world_name->clear_data();
            inputbox_world_seed->clear_data();
            inputbox_world_size->clear_data();
            inputbox_runtime_seed->clear_data();
            inputbox_gametime->clear_data();
            inputbox_collection->clear_data();
            inputbox_enemy->clear_data();
            inputbox_barrier->clear_data();
            inputbox_breakwallrate->clear_data();
            wincondition = {true, true, false};
            label_win_condition_collection->set_pixel(15,0,{"n",{255,255,255},{0,0,0}});
            label_win_condition_collection->set_pixel(16,0,{" ",{255,255,255},{0,0,0}});
            label_win_condition_arrival->set_pixel(15,0,{"n",{255,255,255},{0,0,0}});
            label_win_condition_arrival->set_pixel(16,0,{" ",{255,255,255},{0,0,0}});
            label_win_condition_timeout->set_pixel(15,0,{"n",{255,255,255},{0,0,0}});
            label_win_condition_timeout->set_pixel(16,0,{" ",{255,255,255},{0,0,0}});
        });

        btn_cancel_genworld->set_on_pressed([&](){
            update_worldopinfo(str2Pixel(split_str("[INFO]页面已重置"),color_white,color_gray));
            ui.switch_page(page_chooseworld);
        });
        btn_confirm_genworld->set_on_pressed([&](){
            try{
                int worldsize = std::stoi(inputbox_world_size->get_str());
                if (worldsize<=1 && worldsize!=-1){
                    throw std::runtime_error("世界大小应该是大于1的整数, 或-1以启用随机生成");
                }
                int worldseed = std::stoi(inputbox_world_seed->get_str());
                int runtimeseed = std::stoi(inputbox_runtime_seed->get_str());
                int gametime = std::stoi(inputbox_gametime->get_str());
                if (gametime<0 && gametime!=-1){
                    throw std::runtime_error("时间限制应该是非负整数, 或-1以启用随机生成");
                }
                int coinnum = std::stoi(inputbox_collection->get_str());
                if (coinnum<0 && coinnum!=-1){
                    throw std::runtime_error("收集物数量应该是非负整数, 或-1以启用随机生成");
                }
                int enemynum = std::stoi(inputbox_enemy->get_str());
                if (enemynum<0 && enemynum!=-1){
                    throw std::runtime_error("敌怪数量应该是非负整数, 或-1以启用随机生成");
                }
                int barriernum = std::stoi(inputbox_barrier->get_str());
                if (gametime<=1 && gametime!=-1){
                    throw std::runtime_error("时间限制应该是大于1的整数, 或-1以启用随机生成");
                }
                double breakwallrate = std::stod(inputbox_breakwallrate->get_str());
                if (breakwallrate!=-1 && (breakwallrate<0 || breakwallrate>1)){
                    throw std::runtime_error("最大破墙比例应该介于[0.0, 1.0]之间, 或-1以启用随机生成");
                }

                if (!verify_worldname(inputbox_world_name->get_data())){
                    throw std::runtime_error("世界名称非法");
                }
                const string &worldname = inputbox_world_name->get_str();
                string filename = "wd_"+worldname+".dat";
                
                GameInit initializer{};
                initializer.magic = 0x43455343;//CESC
                initializer.version = PROJ_VERSION;
                initializer.worldsize = worldsize;
                initializer.worldseed = worldseed;
                initializer.runtimeseed = runtimeseed;
                initializer.gametime = gametime;
                initializer.coin_num = coinnum;
                initializer.enemy_num = enemynum;
                initializer.barrier_num = barriernum;
                initializer.wincondition = wincondition.get_all_coin | (wincondition.arrive_at_end<<1) | (wincondition.timeout<<2);
                initializer.breakwall_rate_max = breakwallrate;
                initializer.starttimes = 0;
                initializer.wintimes = 0;
                initializer.created_time = static_cast<uint64_t>(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
                if (!save_game_initializer(initializer, filename)){
                    throw std::runtime_error("无法写入数据(请检查重名)");
                }
                update_worldopinfo(str2Pixel(split_str("[ OK ]世界创建成功"), color_white, color_gray));
                update_worldopinfo(str2Pixel(split_str("[INFO]页面已重置"),color_white,color_gray));
                ui.switch_page(page_chooseworld);
            }catch (const std::exception &e){
                //std::cerr << e.what() << endl;
                label_genworldopinfo->set_data(vector<vector<Pixel>>{str2Pixel(split_str(string("[FATAL]")+e.what()),{255,50,50},color_gray)});
                return;
            }
            
        });

        //page_delworld
        LabelNoFrame *label_game_title2 = layout.set_page(page_delworld).equalX(2,1).moveX(-game_title_width/2).movetoY(2).putXr().putYb().autoX(false).autoY(true)
            .addLabelNoFrame("gametitle2", game_title_width, gametitle.size(), gametitle);
        //LabelNoFrame *label_game_title2 = ui.add_control<LabelNoFrame>(page_delworld, "gametitle2", (SCREEN_WIDTH-game_title_width)/2, 2, game_title_width, gametitle.size(), gametitle);
        vector<string> infotext0 = split_str("你确定要删除这个世界吗?");
        // unsigned int totalwidth = SCREEN_WIDTH-2;
        // unsigned int packlenth = totalwidth-infotext0.size();
        // unsigned int leftpack = packlenth/2;
        // vector<string> infotext1{};
        // infotext1.reserve(totalwidth);
        // infotext1.insert(infotext1.end(), leftpack, " ");
        // infotext1.insert(infotext1.end(), infotext0.begin(), infotext0.end());
        // infotext1.insert(infotext1.end(), packlenth-leftpack, " ");
        LabelNoFrame *label_delworld_info0 = layout.equalY(2,1).moveY(-2).equalX(2,1).moveX(-static_cast<int>(infotext0.size())/2)
            .addLabelNoFrame("labeldelworldinfo0", 23, 1, vector<vector<Pixel>>{str2Pixel(infotext0)});
        //LabelNoFrame *label_delworld_info = ui.add_control<LabelNoFrame>(page_delworld, "labeldelworldinfo", 2, gametitle.size()+10, SCREEN_WIDTH-4, 2, vector<vector<Pixel>>{str2Pixel(infotext1)});
        LabelNoFrame *label_delworld_info1 = layout.moveY(1).moveXl()
            .addLabelNoFrame("labeldelworldinfo1", SCREEN_WIDTH-2, 1);
        //LabelNoFrame *label_delworld_opinfo = ui.add_control<LabelNoFrame>(page_delworld, "labeldelworldopinfo", 2, SCREEN_HEIGHT-8, SCREEN_WIDTH-4, 1, vector<vector<Pixel>>{str2Pixel(split_str("[INFO]waiting..."))});
        Button *btn_cancel_delworld = layout.equalX(3,1).moveX(5).moveYb().putYt().putXl().autoY(false)
            .addButton("btncanceldelworld", 16, 1, vector<vector<string>>{split_str("取消")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);    
        Button *btn_confirm_delworld = layout.equalX(3,2).moveX(-5).putXr()
            .addButton("btnconfirmdelworld", 16, 1, vector<vector<string>>{split_str("确定")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);
        
        // Button *btn_cancel_delworld = layout.moveYb().moveY(-1).putYt().equalX(2,1).moveX(-1).putXl().autoY(false)
        //     .addButton("btncanceldelworld", 6, 1, vector<vector<string>>{split_str(" 取消 ")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);
        // Button *btn_confirm_delworld = layout.moveX(3).putXr()
        //     .addButton("btnconfirmdelworld", 6, 1, vector<vector<string>>{split_str(" 删除 ")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);
        // Button *btn_cancel_delworld = ui.add_control<Button>(page_delworld, "btncanceldelworld", SCREEN_WIDTH/2-10, SCREEN_HEIGHT-5, 6, 1, vector<vector<string>>{split_str(" 取消 ")}, color_btn_confirm, color_black, color_white, color_black, color_btn_confirm_hovered);
        // Button *btn_confirm_delworld = ui.add_control<Button>(page_delworld, "btnconfirmdelworld", SCREEN_WIDTH/2+2, SCREEN_HEIGHT-5, 6, 1, vector<vector<string>>{split_str(" 删除 ")}, color_btn_cancel, color_black, color_white, color_black, color_btn_cancel_hovered);

        // ui.set_openpage_behavior(page_delworld, [&](UI *ui){
        //     label_delworld_opinfo->set_data({str2Pixel(split_str("[INFO]waiting..."))});
        // });

        btn_cancel_delworld->set_on_pressed([&](){
            update_worldopinfo(str2Pixel(split_str("[INFO]操作已取消"), color_white, color_gray));
            update_worldopinfo(str2Pixel(split_str("[INFO]页面已重置"),color_white,color_gray));
            ui.switch_page(page_chooseworld);
        });

        btn_confirm_delworld->set_on_pressed([&](){
            std::filesystem::path worldpath{"world"};
            worldpath /= "wd_"+choosing_worlddata.first+".dat";
            try{
                if (!std::filesystem::remove(worldpath)){
                    throw std::runtime_error("[ERROR]删除失败");
                }
                update_worldopinfo(str2Pixel(split_str("[ OK ]已删除所选世界"), color_white, color_gray));
            }catch (const std::exception &e) {
                update_worldopinfo(str2Pixel(split_str(string("[ERROR]删除世界错误:")+e.what()),{255,0,0},color_gray));
                //label_delworld_opinfo->set_data({str2Pixel(split_str(string("[INFO]")+e.what()))});
            }
            update_worldopinfo(str2Pixel(split_str("[INFO]页面已重置"),color_white,color_gray));
            ui.switch_page(page_chooseworld);
        });

        ui.set_openpage_behavior(page_delworld, [&](){
            vector<string> infotext0 = split_str("\""+choosing_worlddata.first+"\"将会永久消失! (真的很久!)");
            unsigned int totalwidth = label_delworld_info1->get_width();
            unsigned int packlenth = totalwidth-infotext0.size();
            unsigned int leftpack = packlenth/2;
            vector<string> infotext2{};
            infotext2.reserve(totalwidth);
            infotext2.insert(infotext2.end(), leftpack, " ");
            infotext2.insert(infotext2.end(), infotext0.begin(), infotext0.end());
            infotext2.insert(infotext2.end(), packlenth-leftpack, " ");
            label_delworld_info1->set_data({str2Pixel(infotext2, color_white, color_black)});
            // vector<string> infotext2 = split_str("\""+choosing_worlddata.first+"\"将会永久消失! (真的很久!)");
            // vector<string> infotext1{};//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            // leftpack = packlenth/2;
            // infotext1.clear();
            // infotext1.reserve(infotext2.size());
            // infotext1.insert(infotext2.end(), leftpack, " ");
            // infotext1.insert(result.end(), infotext0.begin(), infotext0.end());
            // infotext1.insert(result.end(), packlenth-leftpack, " ");
            // packlenth = label_delworld_info->get_width()-infotext2.size();
            // vector<string> infotext0 = split_str("你确定要删除这个世界吗?");
            // packlenth = infotext2.size()-infotext0.size();
            // leftpack = packlenth/2;
            // infotext1.clear();
            // infotext1.reserve(infotext2.size());
            // infotext1.insert(result.end(), leftpack, " ");
            // infotext1.insert(result.end(), infotext0.begin(), infotext0.end());
            // infotext1.insert(result.end(), packlenth-leftpack, " ");
            // vector<Pixel> delworldinfo_txt1 = str2Pixel(split_str(infotext2),{255,255,255},{0,0,0});
            // vector<Pixel> delworldinfo_txt0 = str2Pixel(split_str(infotext1),{255,255,255},{0,0,0});
            
        });

        //page_game
        Label *label_level_name = layout.set_page(page_game).movetoX(GAME_WIDTH+3).movetoY(1).autoX(false).autoY(true).putXr().putYb()
            .addLabel("levelname", SCREEN_WIDTH-GAME_WIDTH-7, 1, vector<vector<Pixel>>{str2Pixel(split_str("C:\\测试level                                 "), {10,220,10}, color_gray)});//rgb(0, 216, 0)
        Label *label_mini_map = layout
            .addLabel("minimap", SCREEN_WIDTH-GAME_WIDTH-7, (SCREEN_WIDTH-GAME_WIDTH-13)/2, vector<vector<Pixel>>{str2Pixel(split_str("                                             "),color_white,color_black)});
        Label *label_operation_info = layout
            .addLabel("gameopinfo", SCREEN_WIDTH-GAME_WIDTH-7, 5, vector<vector<Pixel>>{str2Pixel(split_str("                                             "),color_white,color_gray)});
        HorizontalBar *player_life_bar = layout.autoX(true).autoY(false)
            .addHorizontalBar("life", (SCREEN_WIDTH-GAME_WIDTH-9)/2, 1, 1);
        HorizontalBar *player_energy_bar = layout.autoX(false).autoY(true)
            .addHorizontalBar("energy", (SCREEN_WIDTH-GAME_WIDTH-9)/2, 1, 1, Color{0,0,255});
        HorizontalBar *time_left_bar = layout.autoY(false)
            .addHorizontalBar("timeleft", (SCREEN_WIDTH-GAME_WIDTH-9)/2, 1, 1, Color{255,255,10});
        HorizontalBar *task_completion_bar = layout.putXl()
            .addHorizontalBar("task", (SCREEN_WIDTH-GAME_WIDTH-9)/2, 1, 0, Color{0,255,0});
        // HorizontalBar *player_energy_bar = ui.add_control<HorizontalBar>(page_game, "energy",GAME_WIDTH+3,SCREEN_HEIGHT-4,(SCREEN_WIDTH-GAME_WIDTH-9)/2,1,1,Color{0,0,255});
        // HorizontalBar *player_life_bar = ui.add_control<HorizontalBar>(page_game, "life",GAME_WIDTH+5+(SCREEN_WIDTH-GAME_WIDTH-9)/2,SCREEN_HEIGHT-4,(SCREEN_WIDTH-GAME_WIDTH-9)/2,1,1);
        // HorizontalBar *task_completion_bar = ui.add_control<HorizontalBar>(page_game, "task",GAME_WIDTH+3,SCREEN_HEIGHT-7,(SCREEN_WIDTH-GAME_WIDTH-9)/2,1,0,Color{0,255,0});
        // HorizontalBar *time_left_bar = ui.add_control<HorizontalBar>(page_game, "timeleft",GAME_WIDTH+5+(SCREEN_WIDTH-GAME_WIDTH-9)/2,SCREEN_HEIGHT-7,(SCREEN_WIDTH-GAME_WIDTH-9)/2,1,1,Color{255,255,10});
        // Label *label_level_name = ui.add_control<Label>(page_game, "levelname",GAME_WIDTH+3,1,SCREEN_WIDTH-GAME_WIDTH-7,1,vector<vector<Pixel>>{str2Pixel(split_str("C:\\测试level                                 "),Color{10,255,10},Color{100,100,100})});
        // Label *label_mini_map = ui.add_control<Label>(page_game, "minimap",GAME_WIDTH+3,4,SCREEN_WIDTH-GAME_WIDTH-7,(SCREEN_WIDTH-GAME_WIDTH-13)/2,vector<vector<Pixel>>{str2Pixel(split_str("                                             "),Color{255,10,10},Color{100,100,0})});
        // Label *label_operation_info = ui.add_control<Label>(page_game, "opinfo",GAME_WIDTH+3,(SCREEN_WIDTH-GAME_WIDTH-13)/2+6,SCREEN_WIDTH-GAME_WIDTH-7,5,vector<vector<Pixel>>{str2Pixel(split_str("                                             "),Color{50,50,50},Color{0,0,0})});

        //page_pause
        Label *label_pause_bg = layout.set_page(page_pause).equalX(2,1).moveX(-11).equalY(2,1).moveY(-6).putXr().autoX(false).autoY(false)
            .addLabel("pausebg", 22, 11, vector<vector<Pixel>>{{{" ",{10,255,10},color_gray}},str2Pixel(split_str("     *游戏已暂停*"), {10,255,10},color_gray)});
        Button *btn_resume = layout.equalX(2,1).moveX(-7).moveY(4).autoY(true)
            .addButton("resume", 14, 1, vector<vector<string>>{split_str("   继续游戏   ")},color_btn_confirm,color_black,color_white,color_black,color_btn_confirm_hovered);
        Button *btn_quit = layout.moveY(1)
            .addButton("quit_game", 14, 1, vector<vector<string>>{split_str("   退出游戏   ")},color_btn_cancel,color_black,color_white,color_black,color_btn_cancel_hovered);
        // Label *label_pause_bg = ui.add_control<Label>(page_pause, "pausebg", SCREEN_WIDTH/2-9,SCREEN_HEIGHT/2-10,16,11,vector<vector<Pixel>>{{{" ",{10,255,10},{10,10,10}}},str2Pixel(split_str("  *游戏已暂停*"), {10,255,10},{10,10,10})});
        // Button *btn_resume = ui.add_control<Button>(page_pause, "resume", SCREEN_WIDTH/2-7,SCREEN_HEIGHT/2-6,12,1,vector<vector<string>>{split_str(" 继续游戏 ")},Color{50,50,50},color_black,color_white,color_black,color_btn_confirm_hovered);
        //Button *btn_quicksave = ui.add_control<Button>(page_pause, "quicksave", SCREEN_WIDTH/2-7,SCREEN_HEIGHT/2+2,12,1,vector<vector<string>>{split_str(" 快速保存 ")});
        //Button *btn_quickload = ui.add_control<Button>(page_pause, "quickload", SCREEN_WIDTH/2-7,SCREEN_HEIGHT/2+5,12,1,vector<vector<string>>{split_str(" 快速加载 ")});
        // Button *btn_quit = ui.add_control<Button>(page_pause, "quit_game", SCREEN_WIDTH/2-7,SCREEN_HEIGHT/2-2,12,1,vector<vector<string>>{split_str(" 退出游戏 ")},Color{50,50,50},color_black,color_white,color_black,color_btn_cancel_hovered);
        
        btn_resume->set_on_pressed([&](){
            ui.set_mouse_to_monitor_center();
            ui.switch_page(page_game);
        });
        btn_quit->set_on_pressed([&](){
            game_ptr->build_settlementdata(GAME_LOSE);
            ui.switch_page(page_settlement);
            //ui.quit();
        });

        //page_settlement
        LabelNoFrame *label_settlement_title = layout.set_page(page_settlement).equalX(2,1).moveX(-game_title_width/2).movetoY(2).putXr().putYb().autoX(false).autoY(true)
            .addLabelNoFrame("settlementtitle", game_title_width, gametitle.size(), gametitle);
        Label *label_settlementinfo = layout.movetoX(2).moveY(1).autoY(false)
            .addLabel("settlementinfo", SCREEN_WIDTH-6, SCREEN_HEIGHT-gametitle.size()-9);
        LabelNoFrame *label_result = layout.equalX(2,1).moveX(-4).moveY(2).autoY(true)
            .addLabelNoFrame("labelresult", 8, 1, {str2Pixel(split_str("任务成功"),{255,255,0},color_black)});
        LabelNoFrame *label_stm_worldname_txt = layout.moveY(1).equalX(3,1).putXl().autoY(false)
            .addLabelNoFrame("labelstmworldnametxt", 8, 1, {str2Pixel(split_str("世界名称"), color_white, color_gray)});
        LabelNoFrame *label_stm_worldname = layout.equalX(2,1).putXr().autoY(true)
            .addLabelNoFrame("labelstmworldname", 52, 1, {});
        LabelNoFrame *label_stm_tasktime_txt = layout.equalX(3,1).putXl().moveY(1).autoY(false)
            .addLabelNoFrame("labelstmtasktimetxt", 8, 1, {str2Pixel(split_str("任务用时"), color_white, color_gray)});
        LabelNoFrame *label_stm_tasktime = layout.equalX(2,1).putXr().autoY(true)
            .addLabelNoFrame("labelstmtasktime", 52, 1, {str2Pixel(split_str("10800/10800"))});
        LabelNoFrame *label_stm_lifeleft_txt = layout.equalX(3,1).putXl().moveY(1).autoY(false)
            .addLabelNoFrame("labelstmlifelefttxt", 8, 1, {str2Pixel(split_str("剩余生命"), color_white, color_gray)});
        LabelNoFrame *label_stm_lifeleft = layout.equalX(2,1).putXr().autoY(true)
            .addLabelNoFrame("labelstmlifeleft", 52, 1, {str2Pixel(split_str("100/100"))});
        LabelNoFrame *label_stm_collection_txt = layout.equalX(3,1).putXl().moveY(1).autoY(false)
            .addLabelNoFrame("labelstmcollectiontxt", 8, 1, {str2Pixel(split_str("收集数据"), color_white, color_gray)});
        LabelNoFrame *label_stm_collection = layout.equalX(2,1).putXr().autoY(true)
            .addLabelNoFrame("labelstmcollection", 52, 1, {str2Pixel(split_str("10/10"))});
        LabelNoFrame *label_stm_energyusage_txt = layout.equalX(3,1).putXl().moveY(1).autoY(false)
            .addLabelNoFrame("labelstmenergyusagetxt", 8, 1, {str2Pixel(split_str("消耗能量"), color_white, color_gray)});
        LabelNoFrame *label_stm_energyusage = layout.equalX(2,1).putXr().autoY(true)
            .addLabelNoFrame("labelstmenergyusage", 52, 1, {str2Pixel(split_str("0"))});
        LabelNoFrame *label_stm_runtimes_txt = layout.equalX(3,1).putXl().moveY(1).autoY(false)
            .addLabelNoFrame("labelstmruntimestxt", 8, 1, {str2Pixel(split_str("尝试次数"), color_white, color_gray)});
        LabelNoFrame *label_stm_runtimes = layout.equalX(2,1).putXr().autoY(true)
            .addLabelNoFrame("labelstmruntimes", 52, 1, {str2Pixel(split_str("0"))});
        LabelNoFrame *label_stm_wintimes_txt = layout.equalX(3,1).putXl().moveY(1).autoY(false)
            .addLabelNoFrame("labelstmwintimestxt", 8, 1, {str2Pixel(split_str("成功次数"), color_white, color_gray)});
        LabelNoFrame *label_stm_wintimes = layout.equalX(2,1).putXr().autoY(true)
            .addLabelNoFrame("labelstmwintimes", 52, 1, {str2Pixel(split_str("0"))});
        LabelNoFrame *label_stm_info = layout.equalX(2,1).moveX(-10).putXr().moveYb().moveY(-5).autoY(false)
            .addLabelNoFrame("labelstminfo", 20, 1, {str2Pixel(split_str("[ OK ]记录写入成功!"), color_white, color_gray)});
        Button *btn_endsettlement = layout.equalX(2,1).moveX(-6).moveYb().putXr().putYt()
            .addButton("btnendsettlement", 10, 1, vector<vector<string>>{split_str("   结束   ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // LabelNoFrame *label_settlement_title = ui.add_control<LabelNoFrame>(page_settlement, "settlementtitle", (SCREEN_WIDTH-game_title_width)/2, 2, game_title_width, gametitle.size(), gametitle);
        // Label *label_settlementinfo = ui.add_control<Label>(page_settlement, "settlementinfo", 2, gametitle.size()+3, SCREEN_WIDTH-6, SCREEN_HEIGHT-gametitle.size()-9);
        // Button *btn_endsettlement = ui.add_control<Button>(page_settlement, "btncanceldelworld", SCREEN_WIDTH/2-4, SCREEN_HEIGHT-4, 6, 1, vector<vector<string>>{split_str(" 结束 ")}, color_btn_normal, color_black, color_white, color_black, color_btn_normal_hovered);
        // label_operation_info->set_data({{{" ", {255,255,255}, {50,50,50}}}});

        btn_endsettlement->set_on_pressed([&](){
            update_menuinfo(str2Pixel(split_str("$> ")));
            ui.switch_page(page_menu);
        });

        ui.set_openpage_behavior(page_settlement, [&](){
            //auto data = label_settlementinfo->get_data();
            auto stmdata = game_ptr->get_settlementdata();
            auto initializer0 = choosing_worlddata.second;
            switch (stmdata.result){
                case GAME_WIN:
                    initializer0.wintimes += 1;
                    if (!update_game_initializer(initializer0, "wd_"+choosing_worlddata.first+".dat")){
                        label_stm_wintimes_txt->set_data({str2Pixel(split_str("[ERROR]记录写入失败!"),color_white,color_gray)});
                    }
                    label_result->set_data({str2Pixel(split_str("任务成功"),{255,255,0},color_black)});
                    break;
                case GAME_LOSE:
                    label_result->set_data({str2Pixel(split_str("任务失败"),{255,255,0},color_black)});
                    break;
                case GAME_TIMEOUT:
                    label_result->set_data({str2Pixel(split_str("任务超时"),{255,255,0},color_black)});
                    break;
            }
            int wintimes = initializer0.wintimes;
            label_stm_worldname->set_data({str2Pixel(split_str(choosing_worlddata.first),color_white,color_gray)});
            label_stm_tasktime->set_data({str2Pixel(split_str(std::to_string(stmdata.gametime)+"/"+std::to_string(stmdata.total_gametime)),color_white,color_gray)});
            label_stm_lifeleft->set_data({str2Pixel(split_str(std::to_string(stmdata.playerlife)+"/100"),color_white,color_gray)});
            label_stm_collection->set_data({str2Pixel(split_str(std::to_string(stmdata.collection)+"/"+std::to_string(stmdata.total_collection)),color_white,color_gray)});
            ostringstream energyusagetxt{};
            energyusagetxt << std::fixed << std::setprecision(2) << stmdata.energy_usage;
            label_stm_energyusage->set_data({str2Pixel(split_str(energyusagetxt.str()),color_white,color_gray)});
            label_stm_runtimes->set_data({str2Pixel(split_str(std::to_string(choosing_worlddata.second.starttimes+1)),color_white,color_gray)});
            label_stm_wintimes->set_data({str2Pixel(split_str(std::to_string(wintimes)),color_white,color_gray)});
        });
        ui.show_cursor();
        if (0){
            ui.hide_cursor();
        }

        //bool rungame = true;
        vector<vector<Pixel>> game_shot = *ui.get_screen();
        //build background
        ui.put_pixel(GAME_WIDTH+1, 0, {"┳", {255,255,255}, {0,0,0}});
        for (int i=1; i<SCREEN_HEIGHT-1; ++i){
            ui.put_pixel(GAME_WIDTH+1, i, {"┃", {255,255,255}, {0,0,0}});
        }
        ui.put_pixel(GAME_WIDTH+1, SCREEN_HEIGHT-1, {"┻", {255,255,255}, {0,0,0}});
        vector<vector<Pixel>> game_background = *ui.get_screen();
        bool result = false;
        ui.set_page_behavior(page_game, [&](){
            if (ui.get_keydown(VK_ESCAPE)){
                game_shot = *(ui.get_screen());
                ui.switch_page(page_pause);
                ui.ignore_console_events();
                return;
            }

            //one game loop
            ui.fill_screen(game_background);
            switch (game_ptr->run()){
                case GAME_WIN:
                    ui.switch_page(page_settlement);
                    ui.ignore_console_events();
                    result = true;
                    game_shot = *(ui.get_screen());
                    return;
                case GAME_LOSE:
                    ui.switch_page(page_settlement);
                    ui.ignore_console_events();
                    result = false;
                    game_shot = *(ui.get_screen());
                    return;
                case GAME_TIMEOUT:
                    ui.switch_page(page_settlement);
                    ui.ignore_console_events();
                    result = false;
                    game_shot = *(ui.get_screen());
                    return;
            }
            
            for (auto &control: ui.get_controls(page_game)){
                control->draw();
            }

            ui.flash_screen();
        });

        ui.set_page_behavior(page_pause, [&](){
            auto [res_mouse, res_key] = ui.get_console_events();
            auto [get_mouse, mouse_event] = res_mouse;
            auto [get_key, key_events] = res_key;

            ui.fill_screen(game_shot);
            for (auto &control: ui.get_controls(page_pause)){
                if (auto *interactive = dynamic_cast<Control*>(control.get())){
                    if (get_mouse){
                        interactive->handle_mouse_event(mouse_event);
                    }
                    if (get_key){
                        interactive->handle_key_event(key_events);
                    }
                }
                control->draw();
            }
            ui.flash_screen();
        });

        // ui.set_page_behavior(page_settlement, [&](UI *ui){//结算界面
        //     //
        // });

        //这个应该在切换到game页面时调用一次以避免开局视角飞天

        //game.debug();
        //int a;
        //cin>>a;
        btn_startgame->set_visible(false);
        btn_achievement->set_visible(false);
        btn_settings->set_visible(false);
        btn_exit->set_visible(false);
        //Timer *timer_update_menuinfo = ui.add_timer(500, false);
        update_menuinfo(str2Pixel(split_str("[ OK ]已接入远程终端!")));
        timer_update_menuinfo->set_on_timeout([&](){
            update_menuinfo(str2Pixel(split_str("[ OK ]数据校验成功!")));//label_menuinfo->set_data({label_menuinfo->get_data()[0], str2Pixel(split_str("[ OK ]数据校验成功!"))});
            timer_update_menuinfo->set_on_timeout([&](){
                update_menuinfo(str2Pixel(split_str("[INFO]等待指令...")));//label_menuinfo->set_data({label_menuinfo->get_data()[0], label_menuinfo->get_data()[1], str2Pixel(split_str("[INFO]等待指令..."))});
                update_menuinfo(str2Pixel(split_str("$> ")));
                btn_startgame->set_visible(true);
                btn_achievement->set_visible(true);
                btn_settings->set_visible(true);
                btn_exit->set_visible(true);
            });
            timer_update_menuinfo->start();
        });
        timer_update_menuinfo->start();
        ui.switch_page(page_menu);
        //ui.switch_page(page_genworld);
        //ui.switch_page(page_chooseworld);
        ui.run();
        //game.run();

        ui.show_cursor();
        return 0;
    }catch (const std::exception& e) {
        // 捕获所有派生自 std::exception 的异常
        std::cerr << "Standard exception: " << e.what() << std::endl;
        return 1;
    }catch (...) {
        // 捕获任何其他类型的异常
        std::cerr << "Unknown exception caught!" << std::endl;
        return 1;
    }
    return 0;
}