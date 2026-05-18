#ifndef GAMEUTIL_H
#define GAMEUTIL_H

#include <numbers>

namespace gameModule{

inline constexpr double radians(double degree){
    return std::numbers::pi*degree/180.0;
}

inline constexpr double degrees(double radian){
    return 180.0*radian/std::numbers::pi;
}

}

#endif