//实体

#ifndef ENTITYBARRIER_H
#define ENTITYBARRIER_H

#include "GameStructs.h"
#include "GameClock.h"
#include "Entity.h"

namespace gameModule{

using namespace BasicStructs;
    
class Barrier: public Entity{
public:
    Barrier(Pos pos, int worldx, int worldy, double size, double ang, const image *imgptr);
    const double get_z() const override;
    const bool if_at_world_pos(int worldx, int worldy);
private:
    int worldx;
    int worldy;
};


}

#endif