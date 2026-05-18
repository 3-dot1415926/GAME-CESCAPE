#include <cstdint>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>//for TXTreader
#include <iomanip>


#include "file_reader.h"

namespace filereader{

using std::string;
using std::vector;
using std::ifstream;
using std::stringstream;
using BasicStructs::RGBA;
using BasicStructs::Pixel;
using BasicStructs::Color;
using BasicStructs::WAVData;

typedef vector<vector<RGBA>> image;

image BMPreader(const string &filename){
    ifstream file(filename, std::ios::binary);
    if (file){
        BMPHeader header;
        InfoHeader info;
        file.read(reinterpret_cast<char*>(&header), sizeof(header));
        file.read(reinterpret_cast<char*>(&info), sizeof(info));
        file.seekg(header.bfOffBits, std::ios::beg);
        int row_size = info.biWidth*4;
        image img(info.biHeight, vector<RGBA>(info.biWidth));
        vector<char> row(row_size);
        if (info.biHeight<0){
            for (int j=0; j<-info.biHeight; j++){
                file.read(row.data(), row_size);
                for (int i=0; i<info.biWidth; i++){
                    char *pixel = &row[i*4];
                    img[j][i] = {
                        static_cast<unsigned char>(pixel[2]),
                        static_cast<unsigned char>(pixel[1]),
                        static_cast<unsigned char>(pixel[0]),
                        static_cast<unsigned char>(pixel[3])
                    };
                }
            }
        }else{
            for (int j=0; j<info.biHeight; j++){
                file.read(row.data(), row_size);
                for (int i=0; i<info.biWidth; i++){
                    char *pixel = &row[i*4];
                    img[info.biHeight-1-j][i] = {
                        static_cast<unsigned char>(pixel[2]),
                        static_cast<unsigned char>(pixel[1]),
                        static_cast<unsigned char>(pixel[0]),
                        static_cast<unsigned char>(pixel[3])
                    };
                }
            }
        }
        file.close();
        return img;
    }
    return image{};
}

vector<vector<Pixel>> PixelTXTreader(const string &filename){
    ifstream file(filename);
    if (file){
        vector<vector<Pixel>> output{};
        vector<Pixel> temp_line{};
        Pixel temp_pixel{};
        string data{};
        unsigned int lineid = 0;
        string single_txt = "";
        bool getchar = true;
        stringstream color_str{};
        color_str << std::hex;
        uint64_t color_value{};

        while (std::getline(file, data, ';')){
            unsigned int lenth = data.size();
            bool getchar = true;
            for (unsigned int i=1; i<lenth; ++i){
                unsigned char c = data[i];
                if (c=='\''){
                    if (getchar){
                        if (data[i+1]=='\''){
                            single_txt = '\'';
                            continue;
                        }
                        temp_pixel.txt = single_txt;
                        single_txt = "";
                        getchar = false;
                    }else{
                        color_str >> color_value;
                        int fr = color_value>>40;
                        int fg = (color_value>>32)&0xFF;
                        int fb = (color_value>>24)&0xFF;
                        int br = (color_value>>16)&0xFF;
                        int bg = (color_value>>8)&0xFF;
                        int bb = color_value&0xFF;
                        temp_pixel.foreground = {fr, fg, fb};
                        temp_pixel.background = {br, bg, bb};
                        temp_line.push_back(temp_pixel);
                        
                        //std::cout << temp_pixel.txt;// << std::endl;

                        color_str.str("");
                        color_str << std::hex;
                        getchar = true;
                    }
                    
                    continue;
                }
                if (getchar){
                    single_txt.push_back(c);
                }else{
                    color_str << c;
                }
            }
            color_str >> color_value;
            int fr = color_value>>40;
            int fg = (color_value>>32)&0xFF;
            int fb = (color_value>>24)&0xFF;
            int br = (color_value>>16)&0xFF;
            int bg = (color_value>>8)&0xFF;
            int bb = color_value&0xFF;
            temp_pixel.foreground = {fr, fg, fb};
            temp_pixel.background = {br, bg, bb};
            temp_line.push_back(temp_pixel);
            //std::cout << temp_pixel.txt;// << std::endl;
            color_str.str("");
            color_str << std::hex;

            output.push_back(temp_line);
            temp_line.clear();

            //std::cout << std::endl;
            //std::cout << data << std::endl;
            //++lineid;
        }
        return output;
    }
    return {};
}

vector<vector<Pixel>> BMP2Pixel(vector<vector<RGBA>> img){
    unsigned int height2 = img.size();
    if (height2==0){
        return {};
    }
    unsigned int width = img[0].size();
    if (height2%2==1){
        vector<RGBA> empty_line{width, RGBA{}};
        img.push_back(empty_line);
        ++height2;
    }
    unsigned int height = height2/2;
    vector<vector<Pixel>> output{};
    for (unsigned int y=0; y<height; ++y){
        unsigned int y2 = y*2;
        vector<Pixel> temp_line{};
        for (unsigned int x=0; x<width; ++x){
            RGBA c01 = img[y2][x];
            Color c1 = {c01.r, c01.g, c01.b};
            RGBA c02 = img[y2+1][x];
            Color c2 = {c02.r, c02.g, c02.b};
            if (c1==c2){
                temp_line.emplace_back("█", c1, Color{0,0,0});
            }else{
                temp_line.emplace_back("▀", c1, c2);
            }
        }
        output.push_back(temp_line);
    }
    return output;
}

WAVData LoadWav(const string &filename) {
    WAVData wav;
    std::ifstream file(filename, std::ios::binary);
    if (!file) return wav;

    // 获取文件大小
    file.seekg(0, std::ios::end);
    std::streamsize fsize = file.tellg();
    file.seekg(0, std::ios::beg);
    if (fsize <= 0) return wav;

    // 一次性读取整个文件到缓冲区
    std::vector<char> buf(static_cast<size_t>(fsize));
    if (!file.read(buf.data(), fsize)) return wav;
    file.close();

    // 解析 RIFF/WAVE 结构
    char* p = buf.data();
    char* end = buf.data() + buf.size();
    if (end - p < 12 || strncmp(p, "RIFF", 4) != 0) return wav;
    p += 4;          // 跳过 'RIFF'
    p += 4;          // 跳过文件大小
    if (strncmp(p, "WAVE", 4) != 0) return wav;
    p += 4;

    bool hasFmt = false, hasData = false;
    while (p + 8 <= end && (!hasFmt || !hasData)) {
        char id[5] = {0};
        memcpy(id, p, 4);
        DWORD size = *reinterpret_cast<DWORD*>(p + 4);
        p += 8;
        if (p + size > end) break;

        if (strcmp(id, "fmt ") == 0) {
            if (size < 16) return wav;
            WAVEFORMATEX fmt = {};
            fmt.wFormatTag      = *reinterpret_cast<WORD*>(p);
            fmt.nChannels       = *reinterpret_cast<WORD*>(p + 2);
            fmt.nSamplesPerSec  = *reinterpret_cast<DWORD*>(p + 4);
            fmt.nAvgBytesPerSec = *reinterpret_cast<DWORD*>(p + 8);
            fmt.nBlockAlign     = *reinterpret_cast<WORD*>(p + 12);
            fmt.wBitsPerSample  = *reinterpret_cast<WORD*>(p + 14);
            fmt.cbSize          = 0;

            if (fmt.wFormatTag != WAVE_FORMAT_PCM || fmt.wBitsPerSample != 16)
                return wav;
            wav.format = fmt;
            hasFmt = true;
        }
        else if (strcmp(id, "data") == 0) {
            // 将样本数据复制到 WavData 的 vector 中
            wav.data.assign(p, p + size);
            hasData = true;
        }
        p += size;
    }

    if (hasFmt && hasData) wav.valid = true;
    return wav;
}

}