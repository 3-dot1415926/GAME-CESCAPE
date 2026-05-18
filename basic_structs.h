//该文件储存公共结构体
#ifndef BASIC_STRUCTS_H
#define BASIC_STRUCTS_H

#include <cstdint>
#include <string>
#include <vector>
#include <windows.h>
#include <mmsystem.h>

namespace BasicStructs{

struct RGBA {
    uint8_t r, g, b, a;
};

typedef std::vector<std::vector<RGBA>> image;

struct Color{
    int r, g, b;
    bool operator==(Color &other){
        return r==other.r && g==other.g && b==other.b;
    }
    Color operator*(double n){
        return {static_cast<int>(r*n), static_cast<int>(g*n), static_cast<int>(b*n)};
    }
};

struct Pixel{
    std::string txt;
    Color foreground;
    Color background;
};

struct WAVData {
    std::vector<char> data;        // 16 位 PCM 样本数据
    WAVEFORMATEX format{};
    bool valid = false;
};

}

#endif