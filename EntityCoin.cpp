#include "EntityCoin.h"
#include "GameConfig.h"
#include "GameUtil.h"
#include <cmath>

namespace gameModule{
    
Coin::Coin(Pos pos, int r, const image *imgptr): Entity(pos, imgptr){
    set_z(-3);
    set_size(get_img_width()/10.0);
}

bool Coin::check_collect(double x, double y) const {
    Pos pos = get_pos();
    return (pow(pos.x-x,2)+pow(pos.y-y,2) <= COIN_COLLECT_RADIO_POW_2);
}
    
const double Coin::get_z() const {
    return z+2*sin(radians(6*zcounter.get_time()));
}

void Coin::floating(){
    zcounter.update(1);
}

void Coin::rotate(){
    if (ang<360){
        set_ang(ang+3);
    }else{
        set_ang(0);
    }
}

} // namespace gameModule