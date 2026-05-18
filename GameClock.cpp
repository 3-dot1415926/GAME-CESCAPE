#include "GameClock.h"

namespace gameModule{

GameClock::GameClock(int set_time): set_time(set_time){}

//递增tick时间，达到设定值后归零并返回true，否则返回false
bool GameClock::update(int tick){
    if (time >= set_time){
        time = 0;
        return true;
    }else{
        time += tick;
        if (time<0){
            time = 0;
        }
        return false;
    }
}

const int &GameClock::get_time() const {
    return time;
}

const int &GameClock::get_settime() const {
    return set_time;
}

// 更新并返回更新后的计时值
int GameClock::update_and_get_time(int tick){
    return time>=set_time ? time=0,set_time : time+=tick;
}

//递增tick时间，达到设定值后不归零并返回true，否则返回false
bool GameClock::update_once(int tick){
    time += tick;
    if (time >= set_time){
        time = set_time;
        return true;
    }else{
        if (time < 0){
            time = 0;
        }
        return false;
    }
}

void GameClock::set_current_time(int currenttime){
    if (currenttime<0){
        time = 0;
    }else if (currenttime>set_time){
        time = set_time;
    }else{
        time = currenttime;
    }
}

void GameClock::reset(){
    time = 0;
}

} // end gameModule
