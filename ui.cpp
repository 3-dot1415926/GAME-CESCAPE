#include "ui.h"
#include <string>
#include <vector>
#include <cstdint>

namespace EasyTUI{

using BasicStructs::Pixel;
using BasicStructs::Color;
using std::string;
using std::ostringstream;
using std::vector;
using std::array;
using std::cout;

std::pair<unsigned int, string> wchar2string(WCHAR ch){
    if (ch == 0) return {0, ""};
    const WCHAR wstr[2] = {ch, L'\0'};   // 构造空终止字符串
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {0, ""};
    std::vector<char> buffer(len);
    WideCharToMultiByte(CP_UTF8, 0, wstr, -1, buffer.data(), len, nullptr, nullptr);
    cout << string(buffer.data(), len) << std::endl;
    int a;
    std::cin>>a;
    return {static_cast<unsigned int>(len - 1), std::string(buffer.data())};
}

/// 返回由 UTF‑8 字节序列构成的单字符子串（1-4 字节）
/// 若遇到无效字节则返回空串，并推进 index 跳过 1 字节
std::string next_utf8_char(const std::string& utf8, size_t& index) {
    if (index >= utf8.size()) return {};
    unsigned char c = static_cast<unsigned char>(utf8[index]);
    size_t len = 1;          // 字符所占字节数
    uint32_t cp = 0;         // Unicode 码点（可选，这里仅用于长度判断）

    if ((c & 0x80) == 0) {   // 0xxxxxxx 单字节 ASCII
        cp = c;
    } else if ((c & 0xE0) == 0xC0) { // 110xxxxx 双字节
        len = 2;
        cp = c & 0x1F;
    } else if ((c & 0xF0) == 0xE0) { // 1110xxxx 三字节（中文在此范围）
        len = 3;
        cp = c & 0x0F;
    } else if ((c & 0xF8) == 0xF0) { // 11110xxx 四字节（emoji等）
        len = 4;
        cp = c & 0x07;
    } else {
        ++index; // 非法首字节，跳过 1 字节
        return {};
    }

    if (index + len > utf8.size()) {
        index = utf8.size();
        return {};
    }
    // 校验后续字节均为 10xxxxxx 形式
    for (size_t i = 1; i < len; ++i) {
        unsigned char follow = static_cast<unsigned char>(utf8[index + i]);
        if ((follow & 0xC0) != 0x80) {
            index += i; // 跳过多余的非法字节
            return {};
        }
        cp = (cp << 6) | (follow & 0x3F);
    }
    std::string ch = utf8.substr(index, len);
    index += len;
    return ch;   // 返回原始 UTF‑8 字节序列，可直接输出/存储
}

/// 将整个 UTF‑8 字符串拆分为单字符 vector
std::vector<std::string> split_str(const std::string& text) {
    std::vector<std::string> result;
    size_t i = 0;
    while (i < text.size()) {
        std::string ch = next_utf8_char(text, i);
        if (!ch.empty()){
            result.push_back(ch);
            if (ch.size()>1){
                result.push_back("");
            }
        }
    }
    return result;
}

/**
 * @brief 判断一个长度为1的 UTF-8 字符串是否属于英文、数字或英文标点（ASCII 可打印字符）
 * @param s 输入的 std::string, 期望长度为 1 个 Unicode 字符（UTF-8 编码）
 * @return @c true 如果是英文/数字/英文标点; @c false 其他情况
 */
bool str_is_single(const std::string& s) {
    size_t idx = 0;
    std::string ch = next_utf8_char(s, idx);
    if (ch.empty() || ch.size() != 1) return false; // 非单字节字符
    unsigned char c = static_cast<unsigned char>(ch[0]);
    // ASCII 可打印字符范围 0x20-0x7E
    if (c >= 0x20 && c <= 0x7E) {
        // 可选：排除一些控制类标点？当前逻辑与原始函数一致，全部保留
        return true;
    }
    return false;
}

// bool str_is_single(const std::string& s){
//     if (s.empty()) return false;
//     // 1. 将 UTF-8 字符串转换为 UTF-16（Windows 宽字符）
//     int wide_len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
//     if (wide_len <= 0) return false;
//     std::wstring wide_str(wide_len, L'\0');
//     MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &wide_str[0], wide_len);
//     // 只取第一个字符（传入字符串应只有一个字符）
//     wchar_t ch = wide_str[0];
//     // 2. 判断是否为 ASCII 范围 (0x00 - 0x7F)
//     if (ch > 0x7F) return false;
//     // 3. 判断具体类别：英文字母、数字或英文标点
//     if ((ch >= L'A' && ch <= L'Z') || (ch >= L'a' && ch <= L'z')) {
//         return true;  // 英文字母
//     }
//     if (ch >= L'0' && ch <= L'9') {
//         return true;  // 数字
//     }
//     // 英文标点：ASCII 中除了字母数字和控制字符外的可打印符号
//     if ((ch >= 0x20 && ch <= 0x2F) ||   // 空格 ! " # $ % & ' ( ) * + , - . /
//         (ch >= 0x3A && ch <= 0x40) ||   // : ; < = > ? @
//         (ch >= 0x5B && ch <= 0x60) ||   // [ \ ] ^ _ `
//         (ch >= 0x7B && ch <= 0x7E)) {   // { | } ~
//         return true;
//     }
//     return false;
// }

vector<Pixel> str2Pixel(vector<string> str, Color fcolor, Color bcolor){
    vector<Pixel> output{};
    for (auto &t: str){
        output.emplace_back(t, fcolor, bcolor);
    }
    return output;
}

Timer::Timer(int interval, bool repeat): interval(interval), repeat(repeat){
    //
}

void Timer::start(){
    active = true;
    starttime = std::chrono::steady_clock::now();
}

void Timer::stop(){
    active = false;
}

bool Timer::update(){
    if (!active){return false;}
    if (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-starttime).count()>=interval){
        active = repeat;
        auto f = timeout_func;
        f();
        return true;
    }
    return false;
}

void Timer::set_interval(int interval){
    this->interval = interval;
}

const bool Timer::is_active() const {
    return active;
}

void Timer::set_on_timeout(TimeoutCallback func){
    timeout_func = std::move(func);
}

StaticControl::StaticControl(UI *ui, string name, int x, int y, int width, int height): ui(ui), name(name), x(x), y(y), width(width), height(height){
    if (x<0 || x+width>ui->get_screen_width() || y<0 || y+height>ui->get_screen_height()){
        ostringstream err{};
        err << "\"" << name << "\" control rect out of screen range with x=" << x << ", y=" << y << ", width=" << width << ", height=" << height;
        throw std::runtime_error(err.str());
    }
}

const string &StaticControl::get_name() const {
    return name;
}

const POINT StaticControl::get_pos() const {
    return {x, y};
}

const int &StaticControl::get_width() const {
    return width;
}

const int &StaticControl::get_height() const {
    return height;
}

void StaticControl::set_visible(bool visible){
    this->visible = visible;
}

bool StaticControl::is_visible(){
    return visible;
}

const bool &Control::is_hovered() const {
    return hovered;
}

Control::Control(UI *ui, string name, int x, int y, int width, int height): StaticControl(ui, name, x, y, width, height){}

const bool Control::mouse_in_rect(int mousex, int mousey) const {
    return x<=mousex && mousex<x+width && y<=mousey && mousey<y+height;
}

void Control::set_hovered(bool state){
    hovered = state;
}

// Slider::Slider(UI *ui, std::string name, int x, int y, int width, int height, Color br_color, Color bg_color, Color hd_color): Control(ui, name, x, y, width, height){
//     //
// }

Inputbox::Inputbox(UI *ui, string name, int x, int y, int width, vector<string> default_txt, int max_text_lenth, Color ft_color, Color bg_color, Color fm_color, Color fb_color, Color on_color, Color cs_color): Control(ui, name, x, y, width+2, 3), data(default_txt), default_data(default_txt), max_text_lenth(max_text_lenth), ft_color(ft_color), bg_color(bg_color), fm_color(fm_color), fb_color(fb_color), on_color(on_color), cs_color(cs_color){
    cursorx = data.size();
    /*first time build linei*/
    Pixel vertical_frame = {"┃", fm_color, fb_color};
    linei = {vertical_frame};
    if (data.size()>=width){
        for (int i=0; i<width; ++i){
            linei.emplace_back(data[i], ft_color, bg_color);
        }
    }else{
        for (auto &txt: data){
            linei.emplace_back(txt, ft_color, bg_color);
        }
        for (int i=data.size(); i<width; ++i){
            linei.emplace_back(" ", ft_color, bg_color);
        }
    }
    linei.push_back(vertical_frame);

    line0.emplace_back("┏", fm_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line0.emplace_back("━", fm_color, fb_color);
    }
    line0.emplace_back("┓", fm_color, fb_color);

    line1.emplace_back("┗", fm_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line1.emplace_back("━", fm_color, fb_color);
    }
    line1.emplace_back("┛", fm_color, fb_color);
}

void Inputbox::build_linei(){
    const Color *main_color;
    if (getting_input){
        main_color = &on_color;
    }else{
        main_color = &bg_color;
    }
    Pixel vertical_frame = {"┃", fm_color, fb_color};
    linei = {vertical_frame};

    // int end_candidate = 

    // ---------- 调整 end 以避免截断宽字符 ----------
    int end = std::min(showx_offset+width-2, static_cast<unsigned int>(data.size()));
    if (end < data.size()) {
    // 若 end 指向宽字符前半部分
    if (end>1 && !data[end-1].empty() && end < data.size() && data[end].empty()) {
        // 只有当该宽字符的后半部分（空）超出可视区域时才回退
        if (end + 1 >= showx_offset + width-2) {
            --end;
        }
    }
}
    // -------------------------------------------------

    // 填充从 start 到 end 的字符
    for (int i = showx_offset; i < end; ++i) {
        linei.emplace_back(data[i], ft_color, *main_color);
    }

    // 填充剩余空格
    for (int i = end - showx_offset; i < width-2; ++i) {
        linei.emplace_back(" ", ft_color, *main_color);
    }

    linei.push_back(vertical_frame);

    // 光标绘制（根据 showx_offset 调整）
    if (getting_input) {
        //int cursor_visible_pos = cursorx - showx_offset;
        if (cursorx >= showx_offset && cursorx < width-2+showx_offset) {
            //int idx = ;  // +1 跳过左竖线
            linei[cursorx+1-showx_offset].foreground = cs_color;
            // // 如果光标位于宽字符前半部分，且后半部分也可见，则高亮两个单元格
            // if (cursorx + 1 < data_len && data[cursorx + 1].empty() && cursor_visible_pos + 3 < width) {
            //     linei[idx + 1].foreground = cs_color;
            // }
        }
    }

    // if (data.size()+2-showx_offset>=width){
    //     for (int i=0; i<width-3; ++i){
    //         linei.emplace_back(data[i+showx_offset], ft_color, *main_color);
    //     }
    //     if (width-2+showx_offset<data.size() && data[width-2+showx_offset] == ""){
    //         linei.emplace_back(data[width-2+showx_offset], ft_color, *main_color);
    //     }
    // }else{
    //     for (auto &txt: data){
    //         linei.emplace_back(txt, ft_color, *main_color);
    //     }
    //     for (int i=data.size()+2; i<width; ++i){
    //         linei.emplace_back(" ", ft_color, *main_color);
    //     }
    // }
    // linei.push_back(vertical_frame);

    // if (getting_input){
    //     int show_cursor_max_x = std::min(static_cast<int>(data.size()), width-2);
    //     if (cursorx<show_cursor_max_x){
    //         linei[cursorx+1].foreground = cs_color;
    //         if (cursorx+1<show_cursor_max_x && data[cursorx+1] == ""){
    //             linei[cursorx+2].foreground = cs_color;
    //         }
    //     }
    // }
}

const vector<string> &Inputbox::get_data() const{
    return data;
}

string Inputbox::get_str() const{
    string output{};
    for (const auto &chr: data){
        if (!chr.empty()){
            output += chr;
        }
    }
    return output;
}

vector<Pixel> Inputbox::get_data_as_pixel(unsigned int begin, unsigned int end) const{
    // if (begin<0 || begin>=width-2 || end<1 || end>width-2){
    //     return {};
    // }
    // if (end+1<=data.size() && linei[end+1].txt == ""){
    //         ++end;
    //     }
    // return {linei.begin()+1+begin, linei.begin()+1+end};
    if (begin>end){return {};}
    if (begin>=data.size()){return {end-begin, Pixel{" ",ft_color,bg_color}};}
    vector<Pixel> d1{};
    if (end>data.size()){
        for (auto &txt: data){
            d1.emplace_back(txt, ft_color, bg_color);
        }
        return d1;
    }
    for (int i=begin; i<end-1; ++i){
        d1.emplace_back(data[i], ft_color, bg_color);
    }
    if (end==data.size() || (end<data.size() && data[end]!="")){
        d1.emplace_back(data[end-1], ft_color, bg_color);
    }
    return d1;
}

void Inputbox::set_data(std::vector<std::string> new_data){
    if (new_data.size()==0){
        clear_data();
    }else{
        data = new_data;
        cursorx = data.size();
        any_input = true;
    }
    build_linei();
}

void Inputbox::clear_data(){
    set_data(default_data);
    // data = default_data;
    // cursorx = 0;
    // any_input = false;
}

void Inputbox::add_data(string new_data, unsigned int lenth){
    if (data.size()+lenth>max_text_lenth){return;}
    data.insert(data.begin()+cursorx, new_data);
    if (lenth>1){
        data.insert(data.begin()+cursorx+1, "");
        cursorx += 2;
    }else{
        ++cursorx;
    }
    build_linei();
}

void Inputbox::back_data(){
    if (data.size()==0){return;}
    if (cursorx>0){
        if (data[cursorx-1]!=""){
            data.erase(data.begin()+cursorx-1);
            --cursorx;
        }else{
            data.erase(data.begin()+cursorx-2, data.begin()+cursorx);
            cursorx -= 2;
        }
        build_linei();
    }
}

void Inputbox::handle_mouse_event(const MOUSE_EVENT_RECORD &mouse_event){
    if (mouse_event.dwButtonState&1){
        if (mouse_in_rect(mouse_event.dwMousePosition.X, mouse_event.dwMousePosition.Y)){ 
            if (!getting_input){
                getting_input = true;
                if (!any_input){
                    data = {};
                    cursorx = 0;
                }
                build_linei();
            }
        }else{
            if (getting_input){
                getting_input = false;
                if (!any_input){
                    data = default_data;
                }
                if (endinput_func){
                    auto func = endinput_func;
                    func();
                }
                build_linei();
            }
        }
    }
}

void Inputbox::clear_input_buffer(){
    txt_input_buffer.clear();
    txt_input_buffer_expect_lenth = 0;
}

bool Inputbox::deal_with_key_input(unsigned char ch) {
    // ASCII 字符
    if (ch < 0x80) {
        if (!txt_input_buffer.empty()) {
            // 之前有未完成的多字节序列，视为无效，丢弃
            clear_input_buffer();
        }
        return false;   // 表示不是中文部分，外部需将 ch 作为普通字符处理
    }
    // 多字节字符首字节
    if (txt_input_buffer.empty()) {
        if ((ch & 0xE0) == 0xC0) txt_input_buffer_expect_lenth = 2;
        else if ((ch & 0xF0) == 0xE0) txt_input_buffer_expect_lenth = 3;
        else if ((ch & 0xF8) == 0xF0) txt_input_buffer_expect_lenth = 4;
        else {
            // 非法的首字节，丢弃
            return false;
        }
    }
    txt_input_buffer.push_back(static_cast<char>(ch));
    // 返回 true 表示当前字节已被内部缓冲处理（无论是否完整）
    return true;
}

std::string Inputbox::get_input_buffer(){
    if (txt_input_buffer_expect_lenth>0 && txt_input_buffer.size() == txt_input_buffer_expect_lenth){
        string res = txt_input_buffer;
        clear_input_buffer();
        return res;
    }
    return "";
}

void Inputbox::handle_key_event(const vector<KEY_EVENT_RECORD> &key_events){
    if (!getting_input){return;}
    bool rebuild_linei = false;
    for (auto &key_event: key_events){
        if (!key_event.bKeyDown){continue;}
        switch (key_event.wVirtualKeyCode){
            case VK_BACK:
                back_data();
                if (data.size()<showx_offset+width-1){
                    showx_offset = std::max(0, static_cast<int>(data.size()-width+2));
                    if (showx_offset<data.size() && data[showx_offset].empty()){
                        ++showx_offset;
                    }
                }
                if (data.size()==0){
                    any_input = false;
                }
                break;
            case VK_LEFT:
                if (cursorx>0){
                    if (data[cursorx-1] == ""){
                        cursorx -= 2;
                    }else{
                        --cursorx;
                    }
                    if (cursorx<showx_offset){
                        showx_offset = cursorx;
                    }
                    rebuild_linei = true;
                }else{
                    any_input = false;
                }
                break;
            case VK_RIGHT:
                if (cursorx<data.size()){
                    if (cursorx<data.size()-1 && data[cursorx+1] == ""){
                        cursorx += 2;
                    }else{
                        ++cursorx;
                    }
                    if (cursorx>showx_offset+width-3){
                        showx_offset = cursorx-width+3;
                        if (data[showx_offset].empty()){
                            ++showx_offset;
                        }
                    }
                    rebuild_linei = true;
                }
                break;
            default:
                if (key_event.wVirtualKeyCode == VK_ESCAPE ||
                    key_event.wVirtualKeyCode == VK_RETURN ||
                    key_event.wVirtualKeyCode == VK_TAB ||
                    key_event.wVirtualKeyCode == VK_HOME ||
                    key_event.wVirtualKeyCode == VK_END ||
                    key_event.wVirtualKeyCode == VK_DELETE ||
                    key_event.wVirtualKeyCode == VK_INSERT ||
                    key_event.wVirtualKeyCode == VK_PRIOR ||   // Page Up
                    key_event.wVirtualKeyCode == VK_NEXT ||    // Page Down
                    key_event.wVirtualKeyCode == VK_UP ||
                    key_event.wVirtualKeyCode == VK_DOWN) {
                    break;  // 直接忽略，不插入任何字符
                }
                any_input = true;    
                unsigned char byte = static_cast<unsigned char>(key_event.uChar.UnicodeChar & 0xFF);
                if (byte==0){break;}
                if (deal_with_key_input(byte)){
                    string res = get_input_buffer();
                    if (res!=""){
                        add_data(res, 2);
                        rebuild_linei = true;
                    }
                }else{
                    std::string str(1, byte);
                    add_data(str, 1);
                    rebuild_linei = true;
                }
                if (cursorx-showx_offset>width-3){
                    showx_offset = cursorx-width+3;
                    if (data[showx_offset].empty()){
                        ++showx_offset;
                        rebuild_linei = true;
                    }
                }
                
                
                // if (byte != 0) {
                //     std::string byteStr(1, byte);
                //     std::cout << std::hex << (unsigned int)(unsigned char)byte << " ";
                //     int a;
                //     std::cin >> a;
                //     add_data(byteStr, 1);   // 直接插入字节
                //     build_linei();
                // }
        }
    }
    if (rebuild_linei){
        build_linei();
    }
}

void Inputbox::draw(){
    ui->put_text_horizental(x, y, line0);
    //cout << "e" << std::endl;
    ui->put_text_horizental(x, y+2, line1);
    ui->put_text_horizental(x, y+1, linei);
    
}

void Inputbox::set_on_end_input(CallbackOnEndInput func){
    this->endinput_func = std::move(func);
}

LabelNoFrame::LabelNoFrame(UI *ui, std::string name, int x, int y, int width, int height, std::vector<std::vector<Pixel>> data): StaticControl(ui, name, x, y, width, height){
    set_data(data);
}

void LabelNoFrame::set_data(std::vector<std::vector<Pixel>> data){
    //vector<vector<Pixel>> temp = data;
    Color fore;
    Color back;
    if (data.size()==0||data[0].size()==0){
        fore = {255,255,255};
        back = {0,0,0};
    }else{
        vector<Pixel> templine = data[data.size()-1];
        Pixel temppixel = templine[templine.size()-1];
        fore = temppixel.foreground;
        back = temppixel.background;
    }
    for (auto &row: data){
        row.resize(width, Pixel{" ", fore, back});
    }
    data.resize(height, vector<Pixel>{static_cast<size_t>(width), Pixel{" ", fore, back}});
    this->data = data;
}

void LabelNoFrame::set_pixel(int x, int y, Pixel pixel){
    if (x<0 || x>=width || y<0 || y>=height){
        throw std::runtime_error("x or y is out of label range");
    }
    data[y][x] = pixel;
}

vector<vector<Pixel>> LabelNoFrame::get_data() const {
    return data;
};

void LabelNoFrame::draw(){
    for (int i=0; i<height; ++i){
        ui->put_text_horizental(x, y+i, data[i]);
    }
}

// Label::Label(UI *ui, string name, int x, int y, int width, int height): StaticControl(ui, name, x, y, width, height){
//     vector<Pixel> temp{static_cast<size_t>(width), {"", {255,255,255}, {0,0,0}}};
//     for (int j=0; j<height; ++j){
//         data.push_back(temp);
//     }
// }

Label::Label(UI *ui, string name, int x, int y, int width, int height, std::vector<std::vector<Pixel>> data, Color ff_color, Color fb_color): StaticControl(ui, name, x, y, width+2, height+2), ff_color(ff_color), fb_color(fb_color){
    // if (data.size()==0 || height != data.size() || width != data[0].size()){
    //     throw std::runtime_error("data size is not match width or height");
    // }
    
    // this->data = data;
    set_data(data);
    line0.emplace_back("┏", ff_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line0.emplace_back("━", ff_color, fb_color);
    }
    line0.emplace_back("┓", ff_color, fb_color);
    line1.emplace_back("┗", ff_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line1.emplace_back("━", ff_color, fb_color);
    }
    line1.emplace_back("┛", ff_color, fb_color);
}

void Label::set_data(std::vector<std::vector<Pixel>> data){
    // if (data.size()==0 || height < data.size() || width != data[0].size()){
    //     throw std::runtime_error("data size is not match width or height");
    // }

    //vector<vector<Pixel>> temp = data;
    Color fore;
    Color back;
    if (data.size()==0||data[0].size()==0){
        fore = {255,255,255};
        back = {0,0,0};
    }else{
        vector<Pixel> templine = data[data.size()-1];
        Pixel temppixel = templine[templine.size()-1];
        fore = temppixel.foreground;
        back = temppixel.background;
    }
    for (auto &row: data){
        //if (row.size()<width){
        row.resize(width-2, Pixel{" ", fore, back});

    }
    //if (data.size()<height){
    data.resize(height-2, vector<Pixel>{static_cast<size_t>(width-2), Pixel{" ", fore, back}});
    //}else if (data)
    // vector<vector<Pixel>> temp;
    // if (data.size()>height){
    //     temp = vector<vector<Pixel>>(data.begin(), data.begin()+height);
    // }else{
    //     temp = data;
    //     for (int i=temp.size(); i<height; ++i){
    //         temp.push_back(vector<Pixel>{width, Pixel{" ",ft_color,bg_color}});
    //     }
    // }

    this->data = data;
}

vector<vector<Pixel>> Label::get_data() const {
    return data;
};

void Label::set_pixel(int x, int y, Pixel pixel){
    if (x<0 || x>=width-2 || y<0 || y>=height-2){
        throw std::runtime_error("x or y is out of label range");
    }
    data[y][x] = pixel;
}

void Label::draw(){
    Pixel vertical{"┃", ff_color, fb_color};
    ui->put_text_horizental(x, y, line0);
    for (int i=0; i<height-2; ++i){
        int y1 = y+i+1;
        ui->put_pixel(x, y1, vertical);
        ui->put_text_horizental(x+1, y1, data[i]);
        ui->put_pixel(x+width-1, y1, vertical);
    }
    ui->put_text_horizental(x, y+height-1, line1);
}


ButtonNoFrame::ButtonNoFrame(UI *ui, string name, int x, int y, int width, int height, vector<vector<string>> text, Color ft_color, Color bg_color, Color on_color, Color tx_color): Control(ui, name, x, y, width, height), ft_color(ft_color), bg_color(bg_color), on_color(on_color), tx_color(tx_color){
    for (auto &row: text){
        if (row.size()>width){
            row.resize(width, " ");
        }
    }
    if (text.size()>height){
        text.resize(height, vector<string>{static_cast<size_t>(width), " "});
    }
    this->text = text;
    /*first time build linei*/
    vector<Pixel> lineii;
    for (int j=0; j<height; ++j){
        if (j<text.size()){
            blank_total.push_back(width-text[j].size());
        }else{
            blank_total.push_back(width);
        }
        blank_fore.push_back(blank_total[j]/2);
        blank_back.push_back(blank_total[j]-blank_fore[j]);
        for (int i=0; i<blank_fore[j]; ++i){
            lineii.emplace_back("█", ft_color, bg_color);
        }
        if (j<text.size()){
            for (string txt: text[j]){
                lineii.emplace_back(txt, tx_color, ft_color);
            }
        }
        for (int i=0; i<blank_back[j]; ++i){
            lineii.emplace_back("█", ft_color, bg_color);
        }
        linei.push_back(lineii);
        lineii.clear();
    }
}

void ButtonNoFrame::build_linei(){
    const Color *main_color;
    if (hovered){
        main_color = &on_color;
    }else{
        main_color = &ft_color;
    }
    linei.clear();
    for (int j=0; j<height; ++j){
        vector<Pixel> lineii{};
        for (int i=0; i<blank_fore[j]; ++i){
            lineii.emplace_back("█", *main_color, bg_color);
        }
        if (j<text.size()){
            for (string txt: text[j]){
                lineii.emplace_back(txt, tx_color, *main_color);
            }
        }
        for (int i=0; i<blank_back[j]; ++i){
            lineii.emplace_back("█", *main_color, bg_color);
        }
        linei.push_back(lineii);
    }
}

void ButtonNoFrame::set_on_pressed(CallbackOnPressed func){
    on_pressed_func = std::move(func);
}

void ButtonNoFrame::handle_mouse_event(const MOUSE_EVENT_RECORD &mouse_event){
    const bool in_rect = mouse_in_rect(mouse_event.dwMousePosition.X, mouse_event.dwMousePosition.Y);
    if (in_rect != hovered){
        hovered = in_rect;
        build_linei();
    }
    if (on_pressed_func && hovered && (mouse_event.dwButtonState&1)){
        on_pressed_func();
    }
}

void ButtonNoFrame::draw(){
    for (int i=0; i<height; ++i){
        ui->put_text_horizental(x, y+i, linei[i]);
    }
}

void ButtonNoFrame::set_data(std::vector<std::vector<std::string>> text){
    for (auto &row: text){
        if (row.size()>width){
            row.resize(width, " ");
        }
    }
    if (text.size()>height){
        text.resize(height, vector<string>{static_cast<size_t>(width), " "});
    }
    this->text = text;
    build_linei();
}

Button::Button(UI *ui, string name, int x, int y, int width, int height, vector<vector<string>> text, Color ft_color, Color bg_color, Color fm_color, Color fb_color, Color on_color, Color tx_color): Control(ui, name, x, y, width+2, height+2), ft_color(ft_color), bg_color(bg_color), fm_color(fm_color), fb_color(fb_color), on_color(on_color), tx_color(tx_color){
    Pixel vertical_frame = {"┃", fm_color, fb_color};
    // if (x<0 || x+width+2>ui->get_screen_width() || y<0 || y+height+2>ui->get_screen_height()){
    //     throw std::runtime_error("button rect is out of screen range with x:"+std::to_string(x)+" y:"+std::to_string(y)+" width:"+std::to_string(width)+" height:"+std::to_string(height));
    // }else 
    // if (text.size()>height){
    //     //throw std::runtime_error("text is too large to show in the button");
    // }
    // for (auto &row: text){
    //     row.resize(width, " ");
    // }
    // text.resize(height, vector<string>{static_cast<size_t>(width), " "});
    for (auto &row: text){
        if (row.size()>width){
            row.resize(width, " ");
        }
    }
    if (text.size()>height){
        text.resize(height, vector<string>{static_cast<size_t>(width), " "});
    }
    this->text = text;
    /*first time build linei*/
    vector<Pixel> lineii;
    for (int j=0; j<height; ++j){
        if (j<text.size()){
            blank_total.push_back(width-text[j].size());
        }else{
            blank_total.push_back(width);
        }
        blank_fore.push_back(blank_total[j]/2);
        blank_back.push_back(blank_total[j]-blank_fore[j]);
        lineii = {vertical_frame};
        for (int i=0; i<blank_fore[j]; ++i){
            lineii.emplace_back("█", ft_color, bg_color);
        }
        if (j<text.size()){
            for (string txt: text[j]){
                lineii.emplace_back(txt, tx_color, ft_color);
            }
        }
        for (int i=0; i<blank_back[j]; ++i){
            lineii.emplace_back("█", ft_color, bg_color);
        }
        lineii.push_back(vertical_frame);
        linei.push_back(lineii);
    }
    line0.emplace_back("┏", fm_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line0.emplace_back("━", fm_color, fb_color);
    }
    line0.emplace_back("┓", fm_color, fb_color);

    line1.emplace_back("┗", fm_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line1.emplace_back("━", fm_color, fb_color);
    }
    line1.emplace_back("┛", fm_color, fb_color);
}

void Button::build_linei(){
    const Color *main_color;
    if (hovered){
        main_color = &on_color;
    }else{
        main_color = &ft_color;
    }
    Pixel vertical_frame = {"┃", fm_color, fb_color};
    vector<Pixel> lineii{};
    linei.clear();
    for (int j=0; j<height-2; ++j){
        lineii = {vertical_frame};
        for (int i=0; i<blank_fore[j]; ++i){
            lineii.emplace_back("█", *main_color, bg_color);
        }
        if (j<text.size()){
            for (string txt: text[j]){
                //linei.push_back({txt, bg_color, *main_color});
                //cout << txt << std::endl;
                lineii.emplace_back(txt, tx_color, *main_color);
            }
        }
        for (int i=0; i<blank_back[j]; ++i){
            lineii.emplace_back("█", *main_color, bg_color);
        }
        lineii.push_back(vertical_frame);
        linei.push_back(lineii);
    }
}

void Button::set_on_pressed(CallbackOnPressed func){
    on_pressed_func = std::move(func);
}

void Button::handle_mouse_event(const MOUSE_EVENT_RECORD &mouse_event){
    const bool in_rect = mouse_in_rect(mouse_event.dwMousePosition.X, mouse_event.dwMousePosition.Y);
    if (in_rect != hovered){
        hovered = in_rect;
        build_linei();
    }//else{
    //     cout << xi << " " << yi << " " << x << " " << y << " " << width << " " << height << std::endl;
    //     cout << (x<xi) << " " << (xi<=x+width) << " " << (y<yi) << " " << (yi<=y+height) << std::endl; // y<mousey && mousey<y+height
    // }
    if (on_pressed_func && hovered && (mouse_event.dwButtonState&1)){
        auto f = on_pressed_func;
        f();
    }//else{
        //cout << hovered << " " << mouse_button_down << std::endl;
    //}
}

void Button::set_data(std::vector<std::vector<std::string>> text){
    for (auto &row: text){
        if (row.size()>width-2){
            row.resize(width-2, " ");
        }
    }
    if (text.size()>height-2){
        text.resize(height-2, vector<string>{static_cast<size_t>(width-2), " "});
    }
    this->text = text;
    build_linei();
}

// const bool Button::is_pressed(int mousex, int mousey) const {
//     return x<mousex && mousex<=x+width && y<mousey && mousey<=y+height;
// }



// const vector<Pixel> &Button::get_line0() const {
//     return line0;
// }

// const vector<Pixel> &Button::get_line1() const {
//     return line1;
// }

// const vector<vector<Pixel>> &Button::get_linei() const {
//     return linei;
// }

void Button::draw(){
    //cout << "d" << std::endl;
    ui->put_text_horizental(x, y, line0);
    //cout << "e" << std::endl;
    ui->put_text_horizental(x, y+height-1, line1);
    for (int i=1; i<height-1; ++i){
        //cout << "f " << i << std::endl;
        ui->put_text_horizental(x, y+i, linei[i-1]);
    }
}


HorizontalBar::HorizontalBar(UI *ui, string name, int x, int y, int width, int height, double default_value, Color ft_color, Color bg_color, Color fm_color, Color fb_color): StaticControl(ui, name, x, y, width+2, height+2), ft_color(ft_color), bg_color(bg_color), fm_color(fm_color), fb_color(fb_color) {
    line0.emplace_back("┏", fm_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line0.emplace_back("━", fm_color, fb_color);
    }
    line0.emplace_back("┓", fm_color, fb_color);

    line1.emplace_back("┗", fm_color, fb_color);
    for (int i = 0; i < width; ++i) {
        line1.emplace_back("━", fm_color, fb_color);
    }
    line1.emplace_back("┛", fm_color, fb_color);

    vertical_frame = {"┃", fm_color, fb_color};

    build_linei(default_value);
}

// const int &HorizontalBar::get_height(){
//     return height;
// }

// const vector<Pixel> &HorizontalBar::get_line0(){
//     return line0;
// }

// const vector<Pixel> &HorizontalBar::get_line1(){
//     return line1;
// }

// const vector<Pixel> &HorizontalBar::get_linei(){
//     return linei;
// }

// const POINT HorizontalBar::get_pos(){
//     return {x,y};
// }

const vector<Pixel> &HorizontalBar::build_linei(double value){//value:0~1
    int real_length = (width-2) * value * 4;
    int fulln = real_length / 4;
    int add1 = real_length % 4;
    int sub1 = 1;
    linei = {vertical_frame};
    // 填充部分
    for (int i = 0; i < fulln; ++i) {
        linei.emplace_back("█", ft_color, bg_color);
    }
    switch (add1){
        case 0:
            sub1 = 0;
            break;
        case 1:
            linei.emplace_back("▎", ft_color, bg_color);
            break;
        case 2:
            linei.emplace_back("█", ft_color, bg_color);
            sub1 = 1;
            break;
        default://case 3:
            linei.emplace_back("▊", ft_color, bg_color);
    }

    // 空白部分
    for (int i = 0; i < width-2-fulln-sub1; ++i) {
        linei.emplace_back(" ", ft_color, bg_color);
    }
    linei.push_back(vertical_frame);
    return linei;
}

void HorizontalBar::draw(){
    // POINT pos = bar->get_pos();
    // put_text_horizental(pos.x, pos.y, bar->get_line0());
    // put_text_horizental(pos.x, pos.y+bar->get_height()+1, bar->get_line1());
    // //ui.set test:line0
    // //ui.set test:line1

    // // 2. 计算填充长度
    
    // for (int row = 0; row < bar->get_height(); ++row) {
    //     put_text_horizental(pos.x, pos.y+1+row, bar->get_linei());
    //     //ui.set test:linei
    // }
    ui->put_text_horizental(x, y, line0);
    ui->put_text_horizental(x, y+height-1, line1);
    for (int i=1; i<height-1; ++i){
        ui->put_text_horizental(x, y+i, linei);
    }
}

UI::UI(HWND console_hwnd, int environment, int screen_width, int screen_height): environment(environment), screen_width(screen_width), screen_height(screen_height){
    hwnd = console_hwnd;

    // if (!GetWindowRect(hwnd, &window_rect)){
    //     throw std::runtime_error("Can not get rect");
    // };//console_rect;
    //cout << hwnd << " hwnd" << endl;
    const Color fg{255,255,255}, bg{0,0,0};
    auto make_row = [&](const string &t1, const string &t2, const string &t3){
        vector<Pixel> row = {};
        row.reserve(screen_width);
        row.emplace_back(t1,fg,bg);
        for (int i=0; i<screen_width-2; ++i)
            row.emplace_back(t2,fg,bg);
        row.emplace_back(t3,fg,bg);
        return row;
    };

    screen = {};
    screen.push_back(make_row("┏","━","┓"));
    for (int i=0; i<screen_height-2; ++i)
        screen.push_back(make_row("┃"," ","┃"));
    screen.push_back(make_row("┗","━","┛"));
    background = screen;

    //init a invisible mouse cursor
    char andMask[2] = {0, 0};
    char xorMask[2] = {0, 0};
    invisible_cursor = CreateCursor(GetModuleHandle(NULL), 0, 0, 1, 1, andMask, xorMask);

    atexit(static_cleanup);
    SetConsoleCtrlHandler(console_handler, TRUE);

    if (!get_in_out_handle()){
        throw std::runtime_error("Cannot get std in/out handle.");
    }

    cursor_info.dwSize = sizeof(CONSOLE_CURSOR_INFO);
    GetConsoleCursorInfo(std_out, &cursor_info);
    cursor_info.bVisible = false;
    SetConsoleCursorInfo(std_out, &cursor_info);

    CONSOLE_FONT_INFOEX font_info{};
    font_info.cbSize = sizeof(CONSOLE_FONT_INFOEX);
    GetCurrentConsoleFontEx(std_out, false, &font_info);
    default_font_Y = font_info.dwFontSize.Y;
    wcscpy_s(default_font_face, LF_FACESIZE, font_info.FaceName);
    font_info.dwFontSize.Y = font_Y;
    //font_info.dwFontSize.Y = 16;
    //font_info.dwFontSize.X = 8;          // =0 自动按比例
    wcscpy_s(font_info.FaceName, L"Consolas");////////////////////////////////////////////////////
    SetCurrentConsoleFontEx(std_out, false, &font_info);

    GetCurrentConsoleFontEx(std_out, false, &font_info);//再次获取字体信息确认修改成功
    new_font_Y = font_info.dwFontSize.Y;

    RECT ori_rect0{};
    if (hwnd) {
        if (GetWindowRect(hwnd, &ori_rect0)) {
            //std::cout << "\033[32m窗口坐标: (" << rect.left << ", " << rect.top << ")\033[0m" << std::endl;
            ori_rect[0] = ori_rect0.left;                   //x
            ori_rect[1] = ori_rect0.top;                    //y
            ori_rect[2] = ori_rect0.right-ori_rect0.left;   //w
            ori_rect[3] = ori_rect0.bottom-ori_rect0.top;   //h
        }
    }
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(std_out, &csbi)) {
        //std::cerr << "错误: 无法获取控制台信息。" << std::endl;
        //return settings;
        throw std::runtime_error("错误: 无法获取控制台信息。");
    }
    ori_buffer_size = csbi.dwSize;
    // 保存可视窗口位置和大小
    ori_client_rect = csbi.srWindow;
    int ori_client_width = ori_client_rect.Right - ori_client_rect.Left + 1;
    int ori_client_height = ori_client_rect.Bottom - ori_client_rect.Top + 1;
    dt_width = ori_rect[2]-new_font_Y/2*ori_client_width;
    dt_height = ori_rect[3]-new_font_Y*ori_client_height;
    /*
    int text_width = default_font_Y/2*SCREEN_WIDTH;
    int dt_width = ori_rect[2]-text_width;
    int text_height = default_font_Y*SCREEN_HEIGHT;
    int dt_height = ori_rect[3]-text_height;
    cout << text_width << ";" << text_height << ";" << dt_width << ";" << dt_height << endl;
    int a;
    cin >>a;//for test*/
    // if (environment == 1){
    //     SetWindowPos(hwnd, nullptr, 10, 10, (font_info.dwFontSize.Y/2)*(SCREEN_WIDTH+150), (font_info.dwFontSize.Y)*(SCREEN_HEIGHT+10), SWP_NOZORDER);//new terminal
    // }else{
    //     SetWindowPos(hwnd, nullptr, 10, 10, font_info.dwFontSize.Y/2*(SCREEN_WIDTH+0), font_info.dwFontSize.Y*(SCREEN_HEIGHT+5), SWP_NOZORDER);//conhost
    // }
    ori_style = GetWindowLongPtr(hwnd, GWL_STYLE);
    //style &= ~WS_SIZEBOX;      // 禁用窗口边缘拖拽调整大小
    //style &= ~WS_MAXIMIZEBOX;  // 禁用标题栏最大化按钮
    SetWindowLongPtr(hwnd, GWL_STYLE, ori_style & ~WS_SIZEBOX & ~WS_MAXIMIZEBOX);

    if (environment == 1){
        SetWindowPos(hwnd, nullptr, 0, 0, (font_info.dwFontSize.Y/2)*(screen_width)+1.1*dt_width, (font_info.dwFontSize.Y)*(screen_height+5)+dt_height, SWP_NOZORDER|SWP_NOMOVE|SWP_FRAMECHANGED);//new terminal
    }else{
        //SetWindowPos(hwnd, nullptr, 10, 10, font_info.dwFontSize.Y/2*ori_client_width+dt_width, font_info.dwFontSize.Y*ori_client_height+dt_height, SWP_NOZORDER);//conhost
        set_client_and_window_size(screen_width, screen_height+1);
        //SetWindowPos(hwnd, nullptr, 10, 10, font_info.dwFontSize.Y/2*(SCREEN_WIDTH)+dt_width, font_info.dwFontSize.Y*(SCREEN_HEIGHT)+dt_width, SWP_NOZORDER);
    }

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    //禁用快速编辑模式
    GetConsoleMode(std_in, &default_consolemode);
    SetConsoleMode(std_in, default_consolemode & ~ENABLE_QUICK_EDIT_MODE | ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

    monitor_centerx = GetSystemMetrics(SM_CXVIRTUALSCREEN)/2;
    monitor_centery = GetSystemMetrics(SM_CYVIRTUALSCREEN)/2;
}

UI::~UI(){
    show_cursor();
    if (invisible_cursor) {
        DestroyCursor(invisible_cursor); // 销毁自己创建的透明光标
    }

    SetWindowLongPtr(hwnd, GWL_STYLE, ori_style);
        
    SetConsoleMode(std_in, default_consolemode);

    cursor_info.bVisible = true;
    SetConsoleCursorInfo(std_out, &cursor_info);
    SetConsoleScreenBufferSize(std_out, ori_buffer_size);
    SetConsoleWindowInfo(std_out, TRUE, &ori_client_rect);
    
    CONSOLE_FONT_INFOEX font_info{};
    font_info.cbSize = sizeof(CONSOLE_FONT_INFOEX);
    GetCurrentConsoleFontEx(std_out, false, &font_info);
    wcscpy_s(font_info.FaceName, default_font_face);
    font_info.dwFontSize.Y = default_font_Y;
    SetCurrentConsoleFontEx(std_out, false, &font_info);

    if (environment == 1){
        SetWindowPos(hwnd, nullptr, ori_rect[0], ori_rect[1], ori_rect[2], ori_rect[3], SWP_NOZORDER);//new terminal
    }else{
        SetWindowPos(hwnd, nullptr, ori_rect[0], ori_rect[1], 0, 0, SWP_NOZORDER);//conhost
        set_client_and_window_size(ori_client_rect.Right - ori_client_rect.Left + 1, ori_client_rect.Bottom - ori_client_rect.Top + 1);
    }

    delete_all_pages();

    std::cout << "\033[2J\033[0;0H\033[0m" << std::endl;    //清除最后一帧屏幕，然后移动文本光标到左上角，然后重置颜色设置
}

void UI::cls(){
    screen = background;
}

void UI::fill_screen(std::vector<std::vector<Pixel>> background0){
    if (background0.size()==screen_height){
        for (int i=0; i<screen_height; ++i){
            if (background0[i].size()!=screen_width){
                throw std::runtime_error("wrong background size");
            }
        }
        screen = background0;
    }
};

void UI::flash_screen(){
    ostringstream stream{};
    //"\033[0;0H"
    stream << "\033[0;0H";//"\033c";
    for (int j=0; j<screen_height; ++j){
        for (int i=0; i<screen_width; ++i){
            const Pixel &pixel = screen[j][i];
            stream << construct_string_stream(pixel, "");
        }
        stream << "\n\033[0m";
    }
    DWORD written;
    string streamstr = stream.str();
    WriteConsole(std_out, streamstr.c_str(), streamstr.size(), &written, nullptr);
}

vector<vector<Pixel>> *UI::get_screen(){
    return &screen;
}

const int UI::get_screen_height() const {
    return screen.size();
}

const int UI::get_screen_width() const {
    return screen[0].size();
}

RECT UI::get_window_pos() const {
    RECT rect{};
    if (GetWindowRect(hwnd, &rect)) {
        std::cout << "\033[32m窗口坐标: (" << rect.left << ", " << rect.top << ")\033[0m" << std::endl;
    }
    return rect;
}

// POINT UI::get_mouse_pos(){/////////////////////////need to modify 'rect' to client rect////////////////////////////////////////////
//     // GetCursorPos(&mouse_pos);
//     // ScreenToClient(hwnd, &mouse_pos);
//     //mouse_pos = {static_cast<long>(mouse_pos.x-dt_width/2), static_cast<long>(mouse_pos.y-dt_height/2.0)};
//     //return mouse_pos;
//     //return {static_cast<int>(mouse_pos.x-window_rect.left-dt_width), static_cast<int>(mouse_pos.y-window_rect.top-dt_height)};
//     return 
// }

POINT UI::get_mouse_pos_at_monitor(){
    GetCursorPos(&mouse_pos);
    return {mouse_pos.x, mouse_pos.y};
}

void UI::set_mouse_to_monitor_center(){
    SetCursorPos(monitor_centerx, monitor_centery);
}

POINT UI::get_monitor_center_info(){
    return {monitor_centerx, monitor_centery};
}

// bool UI::get_mouse_state(){
//     INPUT_RECORD input_record;
//     DWORD numEvents;
//     if (!GetNumberOfConsoleInputEvents(std_in, &numEvents))
//         return false;
//     if (numEvents==0)
//         return false;
//     cout << "0" << numEvents << std::endl;
//     if (!PeekConsoleInput(std_in, &input_record, 1, &numEvents))
//         return false;
//     if (numEvents==0)
//         return false;
//     cout << "1" << numEvents << std::endl;
//     if (input_record.EventType == MOUSE_EVENT){
//         ReadConsoleInput(std_in, &input_record, 1, &numEvents);
//         MOUSE_EVENT_RECORD mouse_event_record = input_record.Event.MouseEvent;
//         if (mouse_event_record.dwEventFlags == MOUSE_MOVED){
//             cout << "mouse pos:"+std::to_string(mouse_event_record.dwMousePosition.X)+","+std::to_string(mouse_event_record.dwMousePosition.Y) << std::endl;
//             mouse_pos = {mouse_event_record.dwMousePosition.X, mouse_event_record.dwMousePosition.Y};
//         }
//         cout << "2" << input_record.EventType << std::endl;
//         return true;
//     }
//     return false;
// }

void UI::set_mouse_pos(POINT pos) const {//////need to modify 'rect' to client rect///////////////////////////////////////////////////
    SetCursorPos(pos.x+window_rect.left+dt_width, pos.y+window_rect.top+dt_height);
}

std::pair<std::pair<bool, MOUSE_EVENT_RECORD>, std::pair<bool, vector<KEY_EVENT_RECORD>>> UI::get_console_events(){
    INPUT_RECORD input_record;
    DWORD event_num;
    MOUSE_EVENT_RECORD mouse_event{};
    vector<KEY_EVENT_RECORD> key_events{};
    bool get_mouse = false;
    bool get_key = false;
    while (GetNumberOfConsoleInputEvents(std_in, &event_num) && event_num>0){
        DWORD readnum = 0;
        if (ReadConsoleInput(std_in, &input_record, 1, &readnum)){
            if (readnum == 0){
                break;//fail to read a new event
            }
            switch (input_record.EventType){
                case MOUSE_EVENT:
                    get_mouse = true;
                    mouse_event = input_record.Event.MouseEvent;
                    //cout <<  << std::endl;
                    break;
                case KEY_EVENT:
                    get_key = true;
                    key_events.push_back(input_record.Event.KeyEvent);//cout << 2 << std::endl;
                    //auto b = key_event.uChar.UnicodeChar;
                    //std::cout << std::hex << (unsigned int)(unsigned char)b << " ";
                    break;
            }
        }
        Sleep(1);
    }
    return {{get_mouse, mouse_event}, {get_key, key_events}};
}

void UI::ignore_console_events(){
    // INPUT_RECORD input_record;
    // DWORD event_num;
    // if (GetNumberOfConsoleInputEvents(std_in, &event_num) && event_num>0){
    //     DWORD readnum;
    //     ReadConsoleInput(std_in, &input_record, event_num, &readnum);
    // }
    FlushConsoleInputBuffer(std_in);
}

bool UI::get_keydown(int key_id) const {
    return GetAsyncKeyState(key_id) & 0x8000;
}

void UI::hide_cursor() const {
    HCURSOR cursor = CopyCursor(invisible_cursor);
    SetSystemCursor(cursor, 32512); // OCR_NORMAL = 32512
}

void UI::show_cursor() const {
    SystemParametersInfo(SPI_SETCURSORS, 0, NULL, SPIF_SENDCHANGE);
}

void UI::set_client_and_window_size(int width, int height) const {
    string cmd_str = "mode con cols="+std::to_string(width)+" lines="+std::to_string(height);
    char *cmd_char = new char[cmd_str.size()+1];
    strcpy(cmd_char, cmd_str.c_str());
    system(cmd_char);
    delete[] cmd_char;
}

void UI::update_window_info(){
    // HMONITOR hmonitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    // MONITORINFO monitorinfo;
    // monitorinfo.cbSize = sizeof(MONITORINFO);
    // GetMonitorInfo(hmonitor, &monitorinfo);
    /*bool res = */GetWindowRect(hwnd, &window_rect);
    // //cout << window_rect.left << " " << window_rect.top << std::endl;//for test
    // console_centerx = (window_rect.right-window_rect.left)/2;
    // console_centery = (window_rect.bottom-window_rect.top)/2;
    // return res;
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    /*bool res = */GetConsoleScreenBufferInfo(std_out, &csbi);
    current_client_rect = csbi.srWindow;
    console_centerx = (current_client_rect.Right-current_client_rect.Left)/2;
    console_centery = (current_client_rect.Bottom-current_client_rect.Top)/2;
    //return res;
}

array<int, 2> UI::get_console_center() const {
    return {console_centerx, console_centery};
}

bool UI::get_in_out_handle(){
    std_in = GetStdHandle(STD_INPUT_HANDLE);
    if (std_in == INVALID_HANDLE_VALUE){
        return false;
    }
    std_out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (std_out == INVALID_HANDLE_VALUE){
        return false;
    }
    return true;
}

void UI::set_window_title(string title) const {
    //LPCTSTR windowtitle = title;
    //SetConsoleTitleW(title);
    cout << "\033]0;"+title+"\007";
}

void UI::put_text_horizental(const int x, const int y, const vector<Pixel> &text){
    if (y>=screen_height || y<0){
        return;
    }
    for (int i=0; i<text.size(); ++i){
        if (x+i>=screen_width){
            if (text[i].txt==""){//use "" to set a empty place (0 width will be printed)
                screen[y][x+i] = text[i];
            }
            break;
        }
        screen[y][x+i] = text[i];
    }
};

void UI::draw_horizontalbar(HorizontalBar *bar) {
    //vector<Pixel> line0{};
    // 1. 绘制上边框
    
    //output.emplace_back("\n", fm_color, fb_color);
    
}

string UI::construct_string_stream(const Pixel &pixel, const string &end){
    ostringstream stream;
    const Color &fg = pixel.foreground;
    const Color &bg = pixel.background; 
    stream<<"\033[38;2;"<<fg.r<<";"<<fg.g<<";"<<fg.b<<";48;2;"<<bg.r<<";"<<bg.g<<";"<<bg.b<<"m"<<pixel.txt<<end;
    return stream.str();
}

void UI::static_cleanup() {
    SystemParametersInfo(SPI_SETCURSORS, 0, NULL, SPIF_SENDCHANGE);
}

BOOL WINAPI UI::console_handler(DWORD ctrl_type) {
    static_cleanup();
    return false;
}

void UI::put_pixel(int x, int y, Pixel pixel){
    if (0<=x && x<screen_width && 0<=y && y<screen_height){
        screen[y][x] = pixel;
    }
}

void UI::update_mouse_pixel_pos(const MOUSE_EVENT_RECORD &mouse_event){
    if (mouse_event.dwEventFlags == MOUSE_MOVED){
        mouse_pixel_pos = {mouse_event.dwMousePosition.X, mouse_event.dwMousePosition.Y};
    }
}

std::vector<std::unique_ptr<StaticControl>> &UI::get_controls(unsigned int page_id){
    return controls[page_id];
}


void UI::switch_page(unsigned int new_page_id){
    if (0<=new_page_id && new_page_id<controls.size()){
        MOUSE_EVENT_RECORD virtual_mouse_event{};
        virtual_mouse_event.dwMousePosition.X = -1;
        virtual_mouse_event.dwMousePosition.Y = -1;
        for (auto &control: controls[page_id]){
            if (auto *interactive = dynamic_cast<Control*>(control.get())){
                interactive->handle_mouse_event(virtual_mouse_event);//取消高亮状态
                //set_hovered(false);
            }
        }
        page_id = new_page_id;
        openpage_behaviors[page_id]();
        for (auto &control: controls[page_id]){
            if (auto *interactive = dynamic_cast<Control*>(control.get())){
                interactive->handle_mouse_event(virtual_mouse_event);//取消高亮状态
                //interactive->set_hovered(false);
            }
        }
    }
}

unsigned int UI::get_page_id(){
    return page_id;
}

unsigned int UI::add_page(){
    controls.emplace_back();
    page_behaviors.push_back(default_behavior);
    openpage_behaviors.push_back(default_openpage_behavior);
    return controls.size()-1;
}

unsigned int UI::get_page_num(){
    return controls.size();
}

void UI::clear_controls_all(){
    for (auto &page: controls){
        page.clear();
    }
}

void UI::delete_all_pages(){
    clear_controls_all();
    controls.clear();
    page_behaviors.clear();
    openpage_behaviors.clear();
}

void UI::clear_controls_page(unsigned int page_id){
    if (0<=page_id && page_id<controls.size()){
        controls[page_id].clear();
    }
}

void UI::set_page_behavior(unsigned int page_id, PageBehavior func){
    if (0<=page_id && page_id<page_behaviors.size()){
        page_behaviors[page_id] = std::move(func);
    }
}

void UI::clear_page_behavior(unsigned int page_id){
    if (0<=page_id && page_id<page_behaviors.size()){
        page_behaviors[page_id] = default_behavior;
    }
}

void UI::set_openpage_behavior(unsigned int page_id, OnOpenPage func){
    if (0<=page_id && page_id<openpage_behaviors.size()){
        openpage_behaviors[page_id] = func;
    }
}

void UI::clear_openpage_behavior(unsigned int page_id){
    if (0<=page_id && page_id<openpage_behaviors.size()){
        openpage_behaviors[page_id] = default_behavior;
    }
}

Timer *UI::add_timer(int interval, bool repeat){
    auto timer = std::make_unique<Timer>(interval, repeat);
    Timer *timer_ptr = timer.get();
    timers.push_back(std::move(timer));
    return timer_ptr;
}

void UI::update_timers(){
    for (auto &timer_ptr: timers){
        Timer *timer = timer_ptr.get();
        if (!timer->is_active()){continue;}
        timer->update();
    }
}

void UI::update_controls(){
    auto [res_mouse, res_key] = get_console_events();
    auto [get_mouse, mouse_event] = res_mouse;
    auto [get_key, key_events] = res_key;
    for (auto &control: controls[this->get_page_id()]){
        //cout << "a" << std::endl;
        if (!control->is_visible()){continue;}
        if (auto *interactive = dynamic_cast<Control*>(control.get())){
            if (get_mouse){
                interactive->handle_mouse_event(mouse_event);
            }
            if (get_key){
                interactive->handle_key_event(key_events);
            }
        }
        //cout << "c" << std::endl;
        control->draw();
    }
}


// void UI::add_button(int x, int y, int width, int height=1, vector<string> text={""}, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0}, Color on_color={100,100,100}){
//     buttons.emplace_back(x, y, width, height, text, ft_color, bg_color, fm_color, fb_color, on_color);
// }

// /**
//  * @brief add a button to current ui
//  * 
//  * @param button the button to be added
//  * @throw RuntimeError when rect of button out of range of screen
//  */
// void UI::add_button(Button &button){
//     auto [x, y] = button.get_pos();
//     buttons.push_back(button);
// }

// void UI::run(){
//     //bool running0 = true;
//     int current_page = page_id;//当事件(回调函数)修改页面编号则终止当前页面循环
//     while (page_id == current_page){
//         auto [mouse_event, key_event] = get_console_events();
//         update_mouse_pixel_pos(mouse_event);
//         cls();      
//         //put_pixel(testpos.x, testpos.y, Pixel{"█",{255,255,0},{0,0,0}});
//         //draw labels
//         // for (Label &label: labels){
//         //     label.draw();
//         // }
//         // //update buttons
//         // for (Button &button: buttons){
//         //     button.handle_mouse_event(mouse_pixel_pos.x, mouse_pixel_pos.y, mouse_event.dwButtonState&1);
//         //     button.draw();
//         //     // POINT button_pos = button.get_pos();
//         //     // int button_height = button.get_height();
//         //     // put_text_horizental(button_pos.x, button_pos.y, button.get_line0());
//         //     // put_text_horizental(button_pos.x, button_pos.y+button_height+1, button.get_line1());
//         //     // vector<vector<Pixel>> button_linei = button.get_linei();
//         //     // for (int i=1; i<=button_height; ++i){
//         //     //     put_text_horizental(button_pos.x, button_pos.y+i, button_linei[i-1]);
//         //     // }
//         // }
//         // for (auto &control: controls[current_page]){
//         //     control->handle_mouse_event(mouse_pixel_pos.x, mouse_pixel_pos.y, mouse_event.dwButtonState&1);
//         //     control->draw();
//         // }
//         // if (key_event.bKeyDown){
//         //     //if (key_event.uChar.UnicodeChar);
//         //     put_pixel(mouse_pixel_pos.x, mouse_pixel_pos.y, Pixel{"M",{255,255,255},{0,0,0}});
//         // }else{
//         //     put_pixel(mouse_pixel_pos.x, mouse_pixel_pos.y, Pixel{"█",{0,0,255},{0,0,0}});
//         // }
//         flash_screen();
//         Sleep(50);
//         // if (get_keydown(VK_ESCAPE)){
//         //     running0 = false;
//         //     break;
//         // }
//     }
// }

void UI::quit(){
    running = false;
}

void UI::run(){
    running = true;
    while (running){
        page_behaviors[page_id]();
    }
}

LayoutHelper::LayoutHelper(UI *ui): ui(ui), maxx(ui->get_screen_width()-1), maxy(ui->get_screen_height()-1){
    //
}

LayoutHelper &LayoutHelper::set_page(unsigned int page_id){
    if (page_id>=ui->get_page_num()){
        throw std::runtime_error("page id out of range");
    }
    this->page_id = page_id;
    return *this;
}

LayoutHelper &LayoutHelper::moveX(int dx){
    unsigned int temp = x+dx;
    std::cout << temp << " " << x << " " << dx << std::endl;
    if (temp>maxx){
        x = maxx;
    }else if (temp==0){
        x = 1;
    }else{
        x = temp;
    }
    return *this;
}

LayoutHelper &LayoutHelper::moveY(int dy){
    unsigned int temp = y+dy;
    if (temp>maxy){
        y = maxy;
    }else if (temp==0){
        y = 1;
    }else{
        y = temp;
    }
    return *this;
}

LayoutHelper &LayoutHelper::movetoX(int nx){
    if (nx>maxx){
        x = maxx;
    }else if (nx==0){
        x = 1;
    }else{
        x = nx;
    }
    return *this;
}

LayoutHelper &LayoutHelper::movetoY(int ny){
    if (ny>maxy){
        y = maxy;
    }else if (ny==0){
        y = 1;
    }else{
        y = ny;
    }
    return *this;
}

//将x移动至横向第m个n等分点
LayoutHelper &LayoutHelper::equalX(unsigned int n, unsigned int m){
    if (m>=n){
        throw std::runtime_error("m>=n with m="+std::to_string(m)+", n="+std::to_string(n));
    }
    x = m*(1+maxx)/n;
    return *this;
}

//将y移动至纵向第m个n等分点
LayoutHelper &LayoutHelper::equalY(unsigned int n, unsigned int m){
    if (m>=n){
        throw std::runtime_error("m>=n with m="+std::to_string(m)+", n="+std::to_string(n));
    }
    y = m*(1+maxy)/n;
    return *this;
}

LayoutHelper &LayoutHelper::moveXl(){
    x = 1;
    put_at_right = true;
    return *this;
}

LayoutHelper &LayoutHelper::moveXr(){
    x = maxx;
    put_at_right = false;
    return *this;
}

LayoutHelper &LayoutHelper::moveYt(){
    y = 1;
    put_at_bottom = true;
    return *this;
}

LayoutHelper &LayoutHelper::moveYb(){
    y = maxy;
    put_at_bottom = false;
    return *this;
}

LayoutHelper &LayoutHelper::putXl(){
    put_at_right = false;
    return *this;
}

LayoutHelper &LayoutHelper::putXr(){
    put_at_right = true;
    return *this;
}

LayoutHelper &LayoutHelper::putYt(){
    put_at_bottom = false;
    return *this;
}

LayoutHelper &LayoutHelper::putYb(){
    put_at_bottom = true;
    return *this;
}

LayoutHelper &LayoutHelper::autoX(bool a){
    auto_moveX = a;
    return *this;
}

LayoutHelper &LayoutHelper::autoY(bool a){
    auto_moveY = a;
    return *this;
}

Label *LayoutHelper::addLabel(std::string name, int width, int height, std::vector<std::vector<Pixel>> data, Color ff_color, Color fb_color){
    int x0 = x;
    int y0 = y;
    process_pos(width, height, x0, y0);
    return ui->add_control<Label>(page_id, name, x0, y0, width, height, data, ff_color, fb_color);
}

LabelNoFrame *LayoutHelper::addLabelNoFrame(std::string name, int width, int height, std::vector<std::vector<Pixel>> data){
    int x0 = x;
    int y0 = y;
    process_pos_noframe(width, height, x0, y0);
    return ui->add_control<LabelNoFrame>(page_id, name, x0, y0, width, height, data);
}

Button *LayoutHelper::addButton(std::string name, int width, int height, std::vector<std::vector<std::string>> text, Color ft_color, Color bg_color, Color fm_color, Color fb_color, Color on_color, Color tx_color){
    int x0 = x;
    int y0 = y;
    process_pos(width, height, x0, y0);
    return ui->add_control<Button>(page_id, name, x0, y0, width, height, text, ft_color, bg_color, fm_color, fb_color, on_color, tx_color);
}

ButtonNoFrame *LayoutHelper::addButtonNoFrame(std::string name, int width, int height, std::vector<std::vector<std::string>> text, Color ft_color, Color bg_color, Color on_color, Color tx_color){
    int x0 = x;
    int y0 = y;
    process_pos_noframe(width, height, x0, y0);
    return ui->add_control<ButtonNoFrame>(page_id, name, x0, y0, width, height, text, ft_color, bg_color, on_color, tx_color);
}

HorizontalBar *LayoutHelper::addHorizontalBar(std::string name, int width, int height, double default_value, Color ft_color, Color bg_color, Color fm_color, Color fb_color){
    int x0 = x;
    int y0 = y;
    process_pos(width, height, x0, y0);
    return ui->add_control<HorizontalBar>(page_id, name, x0, y0, width, height, default_value, ft_color, bg_color, fm_color, fb_color);
}

Inputbox *LayoutHelper::addInputbox(std::string name, int width, std::vector<std::string> default_txt, int max_text_lenth, Color ft_color, Color bg_color, Color fm_color, Color fb_color, Color on_color, Color cs_color){
    int x0 = x;
    int y0 = y;
    process_pos(width, 1, x0, y0);
    return ui->add_control<Inputbox>(page_id, name, x0, y0, width, default_txt, max_text_lenth, ft_color, bg_color, fm_color, fb_color, on_color, cs_color);
}

unsigned int LayoutHelper::getX() const {
    return x;
}

unsigned int LayoutHelper::getY() const {
    return y;
}

void LayoutHelper::process_pos(int width, int height, int &x0, int &y0){
    if (put_at_right){
        if (auto_moveX){
            x += width+2;
        }
    }else{
        if (auto_moveX){
            x -= width+2;
        }
        x0 -= width+2;
    }
    if (put_at_bottom){
        if (auto_moveY){
            y += height+2;
        }
    }else{
        if (auto_moveY){
            y -= height+2;
        }
        y0 -= height+2;
    }
}

void LayoutHelper::process_pos_noframe(int width, int height, int &x0, int &y0){
    if (put_at_right){
        if (auto_moveX){
            x += width;
        }
    }else{
        if (auto_moveX){
            x -= width;
        }
        x0 -= width;
    }
    if (put_at_bottom){
        if (auto_moveY){
            y += height;
        }
    }else{
        if (auto_moveY){
            y -= height;
        }
        y0 -= height;
    }
}

}