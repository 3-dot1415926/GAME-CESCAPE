// 逻辑时钟
// done

#ifndef GAMECLOCK_H
#define GAMECLOCK_H

namespace gameModule{
    
class GameClock{
public:
    GameClock(int set_time);
    bool update(int tick=1);
    const int &get_time() const;
    const int &get_settime() const;
    int update_and_get_time(int tick=1);
    bool update_once(int tick=1);
    void set_current_time(int currenttime);
    void reset();
private:
    int time = 0;
    int set_time;
};

} // end gameModule

#endif