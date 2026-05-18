// 实体 基类

#ifndef ENTITY_H
#define ENTITY_H

#include "basic_structs.h"
#include "GameStructs.h"
#include "GameClock.h"

namespace gameModule{

using namespace BasicStructs;
    
class Entity{
public:
    Entity(Pos pos, const image *imgptr);
    virtual const double get_z() const;   
    const Pos &get_pos() const;
    void set_pos(Pos pos);
    void set_z(double z);
    const double get_ang() const;
    void set_ang(double ang);
    const double get_size() const;
    void set_size(double size);
    const image *get_image() const;
    int get_img_width() const;
    int get_img_height() const;
protected:
    Pos pos{};
    double ang = 0;
    double z = 0;
    double size = 1;
    const image *img;
    int img_width;
    int img_height;
};

}

#endif