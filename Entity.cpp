#include "Entity.h"

namespace gameModule{

Entity::Entity(Pos pos, const image *imgptr): pos(pos), img(imgptr){
    img_width = (*img)[0].size();
    img_height = img->size();
}

const Pos &Entity::get_pos() const {
    return pos;
}

const double Entity::get_z() const {
    return z;
}

void Entity::set_pos(Pos pos){
    this->pos = pos;
}

void Entity::set_z(double z){
    this->z = z;
}

const double Entity::get_ang() const {
    return ang;
}

void Entity::set_ang(double ang){
    this->ang = ang;
}

const double Entity::get_size() const {
    return size;
}

void Entity::set_size(double size){
    this->size = size;
}

const image *Entity::get_image() const {
    return img;
}

int Entity::get_img_width() const {
    return img_width;
}

int Entity::get_img_height() const {
    return img_height;
}

}