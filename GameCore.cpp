#include "GameCore.h"

#include <iostream>

namespace gameModule{

using namespace EasyTUI;
using std::string;
using std::max;

Game::Game(UI &ui, const GlobalConfig &config, const string &worldname, const int size, 
           unsigned int worldseed, unsigned int runtimeseed, double breakwallrate, 
           WinCondition wincondition, int gametime,
           int startx, int starty, int endx, int endy, 
           int coin_num, int enemy_num, int barrier_num): 
        runtime_random(runtimeseed),
        genworld_random(worldseed),
        gameUI(ui, worldname),
        gameWorld(size, breakwallrate), 
        gameMinimap(gameWorld.get_world()),
        entityManager(gameWorld,runtime_random),
        player(size, config.sensitivity),
        render(size),
        wincondition(wincondition),
        gametime_clock(gametime){
    if (!(gameWorld.set_start(startx, starty) && gameWorld.set_end(endx, endy))){
        gameWorld.gen_start_end_pair(genworld_random);
    }
    gameWorld.prim(genworld_random);
    
    gameWorld.break_random_wall(genworld_random, breakwallrate);
    
    gameWorld.build_wall(genworld_random);
    
    entityManager.gen_entities(gameWorld.get_start(), gameWorld.get_end(), coin_num, enemy_num, barrier_num);
    
    gameMinimap.build_minimap();
    gameMinimap.set_end(gameWorld.get_end());

    player.bind_world(gameWorld.get_world(), gameWorld.get_howall(), gameWorld.get_vewall());
    auto start_pos = gameWorld.get_start();
    player.set_pos(start_pos.x, start_pos.y);
    render.bind_world(gameWorld);
    render.bind_player(player);
    render.bind_entity(entityManager);
    entityManager.bind_opinfo_error([&](string text){
        gameUI.opinfo_error(text);
    });
    entityManager.bind_opinfo_ok([&](string text){
        gameUI.opinfo_ok(text);
    });
    entityManager.bind_update_collection_bar([&](const double &rate){
        gameUI.collect_info(rate);
    });
    entityManager.bind_attack_effect([&](){
        render.start_attact_effect();
    });
    entityManager.bind_collect_effect([&](){
        render.start_collect_effect();
    });
    player.bind_rush_effect([&](const bool &flag){
        render.update_rush_effect(flag);
    });
    player.bind_delete_barrier([&](const int &worldx, const int &worldy){
        entityManager.delete_barrier(worldx, worldy);
    });
    player.bind_update_life_bar([&](const double &life){
        gameUI.update_life_bar(life);
    });
    player.bind_opinfo_warn([&](string text){
        gameUI.opinfo_warn(text);
    });
    player.bind_opinfo_info([&](string text){
        gameUI.opinfo_info(text);
    });
    player.bind_opinfo_ok([&](string text){
        gameUI.opinfo_ok(text);
    });
    player.bind_update_energy_bar([&](const double &energy){
        gameUI.update_energy_bar(energy);
    });
    gameMinimap.bind_player(player);
    gameMinimap.bind_entity(entityManager);
    entityManager.bind_minimap_show_exit([&](const bool &flag){
        gameMinimap.set_show_exit(flag);
    });
}

int Game::run(){
    auto current_time = std::chrono::steady_clock::now();
    delta = current_time - last_time;
    dt_time = delta.count();
    last_time = current_time;
    
    player.rotate(gameUI.get_mouse_dx());
    gameUI.set_mouse_to_center();
    
    bool k_w = gameUI.get_keydown('W');
    bool k_a = gameUI.get_keydown('A');
    bool k_s = gameUI.get_keydown('S');
    bool k_d = gameUI.get_keydown('D');
    bool k_space = gameUI.get_keydown(VK_SPACE);
    bool any_arrow_keydown = k_a || k_d || k_w || k_s;

    if (k_space && any_arrow_keydown){
        energy_usage += player.rush(true);
    }else{
        energy_usage += player.rush(false);
    }
    if (any_arrow_keydown){
        //走路晃动动画
        player.walk_animation();
        //实际移动逻辑
        if (k_w){
            player.forward(dt_time);
        }
        if (k_s){
            player.rotate_angle(180);
            player.forward(dt_time);
            player.rotate_angle(180);
        }
        if (k_a){
            player.rotate_angle(-90);
            player.forward(dt_time);
            player.rotate_angle(90);
        }
        if (k_d){
            player.rotate_angle(90);
            player.forward(dt_time);
            player.rotate_angle(-90);
        }
    }else{
        //重置移动动画
        player.stop();
    }
    //角色技能: 扫描enemy
    if (gameUI.get_keydown('Q')){
        gameMinimap.start_show_enemy();
        energy_usage += player.ability_scan();
    }
    //角色技能：范围收集
    if (gameUI.get_keydown('E')){
        gameMinimap.start_collecting_circle_animation();// 动画
        entityManager.start_range_collect();// 收集
        energy_usage += player.ability_collect();
    }
    entityManager.coin_update({player.get_x(), player.get_y()});
    entityManager.enemy_update(player, dt_time);
    gameUI.update_time_bar(1-gametime_clock.get_time()/gametime_clock.get_settime());
    gametime_clock.update_once();
    render.render();
    render.flash_drawevent();
    render.show_effect();
    gameMinimap.update_minimap();
    gameUI.update_minimap_label(gameMinimap.get_minimap_color());
    gameUI.update_main_screen(render.get_color_cache());
    
    Sleep(max(0.0, 16-dt_time*1000));
    
    return check_win();
}

void Game::build_settlementdata(GameState state){
    settlementdata.result = state;
    settlementdata.playerlife = player.get_life();
    settlementdata.total_collection = entityManager.get_total_coin_num();
    settlementdata.collection = entityManager.get_collect_coin_num();
    settlementdata.energy_usage = energy_usage;
    settlementdata.total_gametime = gametime_clock.get_settime();
    settlementdata.gametime = gametime_clock.get_time();
}

const SettlementData &Game::get_settlementdata(){
    return settlementdata;
}

int Game::check_win(){
    if (player.get_life()==0){
        build_settlementdata(GAME_LOSE);
        return GAME_LOSE;
    }
    if (wincondition.arrive_at_end || wincondition.get_all_coin){
        if (gametime_clock.update_once(0)){
            build_settlementdata(GAME_TIMEOUT);
            return GAME_TIMEOUT;
        }
        const Pos &end = gameWorld.get_end();
        bool arrival = !wincondition.arrive_at_end || (2*end.x==static_cast<int>(player.get_x()/BLOCK_SIZE) && 2*end.y==static_cast<int>(player.get_y()/BLOCK_SIZE));
        bool collection = !wincondition.get_all_coin || entityManager.get_collect_coin_num()==entityManager.get_total_coin_num();
        if (arrival && collection){
            build_settlementdata(GAME_WIN);
            return GAME_WIN;
        }
        return GAME_CONTINUE;
    }
    if (!gametime_clock.update_once(0)){
        return GAME_CONTINUE;
    }
    if (wincondition.timeout){
        build_settlementdata(GAME_WIN);
        return GAME_WIN;
    }else{
        build_settlementdata(GAME_LOSE);
        return GAME_LOSE;
    }
}

void Game::bind_controls(const int &page_id){
    gameUI.bind_controls(page_id);
}

} // namespace gameModule