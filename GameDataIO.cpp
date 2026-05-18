#include <iostream>
#include "GameDataIO.h"
#include "GameConfig.h"

namespace gameModule{

using std::vector;
using std::string;

bool verify_worldname(const vector<string> &name){
    if (name.size()>50){return false;};
    for (auto &chr: name){
        switch (chr.c_str()[0]){
            case '<':
            case '>':
            case ':':
            case '\\':
            case '"':
            case '/':
            case '|':
            case '?':
            case '*':
                return false;
        }
    }
    return true;
}

bool load_globalconfig(GlobalConfig &config){
    std::ifstream file(std::filesystem::path("config.bin"), std::ios::binary);
    file.read(reinterpret_cast<char*>(&config), sizeof(config));
    if (!file || config.magic != 0x45434647 || config.version != PROJ_VERSION) {
        return false;
    }
    return true;
}

bool save_globalconfig(const GlobalConfig &config){
    std::ofstream file(std::filesystem::path("config.bin"), std::ios::binary);
    if (!file){return false;}
    file.write(reinterpret_cast<const char*>(&config), sizeof(config));
    file.close();
    return file.good();
}

bool load_game_initializer(GameInit &initializer, const string &filename){
    std::ifstream file(std::filesystem::path("world") / filename, std::ios::binary);
    file.read(reinterpret_cast<char*>(&initializer), sizeof(initializer));
    if (!file || initializer.magic != 0x43455343 || initializer.version != PROJ_VERSION) {
        return false;
    }
    return true;
}

bool save_game_initializer(const GameInit &initializer, string filename){
    auto path = std::filesystem::path("world") / filename;
    if (std::filesystem::exists(path)){return false;}
    std::ofstream file(path, std::ios::binary);
    if (!file){return false;}
    file.write(reinterpret_cast<const char*>(&initializer), sizeof(initializer));
    file.close();
    return file.good();
}

bool update_game_initializer(const GameInit &initializer, string filename){
    auto path = std::filesystem::path("world") / filename;
    if (!std::filesystem::exists(path)){return false;}
    std::ofstream file(path, std::ios::binary);
    if (!file){return false;}
    file.write(reinterpret_cast<const char*>(&initializer), sizeof(initializer));
    file.close();
    return file.good();
}

bool update_worlds_data(vector<std::pair<string, GameInit>> &worlds_data){
    try {
        worlds_data.clear();
        unsigned int count = 0;
        for (const auto &file : std::filesystem::directory_iterator("world")) {
            if (file.is_regular_file() && file.path().extension() == ".dat") {
                string worldname = file.path().filename().string();
                if (worldname.size()>57){continue;}
                GameInit newinitializer{};
                load_game_initializer(newinitializer, worldname);
                worlds_data.push_back({worldname.substr(3,worldname.size()-7), newinitializer});
                if (++count==297){
                    return true;
                }
            }
        }
        return true;
    } catch (const std::filesystem::filesystem_error &e) {
        std::cerr << "文件系统错误: " << e.what() << '\n';
        return false;
    }catch (...){
        return false;
    }
}

}