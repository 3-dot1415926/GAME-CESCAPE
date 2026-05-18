#include "EntityBarrier.h"

namespace gameModule{
    
Barrier::Barrier(Pos pos, int worldx, int worldy, double size, double ang, const image *imgptr): Entity(pos, imgptr), worldx(worldx), worldy(worldy){
    set_z(-7);
    set_ang(ang);
    set_size(size);
}

const double Barrier::get_z() const{
    return z;
}

const bool Barrier::if_at_world_pos(int worldx, int worldy){
    return this->worldx==worldx && this->worldy== worldy;
}

} // namespace gameModule
