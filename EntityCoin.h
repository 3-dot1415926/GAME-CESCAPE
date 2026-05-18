//实体

#ifndef ENTITYCOIN_H
#define ENTITYCOIN_H

#include "basic_structs.h"
#include "GameStructs.h"
#include "GameClock.h"
#include "Entity.h"

namespace gameModule{

using namespace BasicStructs;

class Coin: public Entity{
public:
    Coin(Pos pos, int r, const image *imgptr);
    bool check_collect(double x, double y) const;
    const double get_z() const override;
    void floating();
    void rotate();
private:
    GameClock zcounter{60};
};

}

#endif