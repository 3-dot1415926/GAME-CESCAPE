#ifndef BMPREADER_H
#define BMPREADER_H
#include <cstdint>
#include <fstream>
#include <vector>
#include <string>

#include "basic_structs.h"

// using std::string;
// using std::vector;
// using std::ifstream;

namespace filereader{

#pragma pack(push, 1)
struct BMPHeader {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
};

struct InfoHeader {
    uint32_t biSize;
    int32_t  biWidth;
    int32_t  biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;      // 必需：位深度
    uint32_t biCompression;    // 必需：压缩类型
    uint32_t biSizeImage;
    int32_t  biXPelsPerMeter;
    int32_t  biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
};

#pragma pack(pop)

std::vector<std::vector<BasicStructs::RGBA>> BMPreader(const std::string &filename);
//WAVData WAVreader(const std::string &filename);
std::vector<std::vector<BasicStructs::Pixel>> PixelTXTreader(const std::string &filename);
std::vector<std::vector<BasicStructs::Pixel>> BMP2Pixel(std::vector<std::vector<BasicStructs::RGBA>> img);

BasicStructs::WAVData WAVreader(const std::string& filename);

}

#endif