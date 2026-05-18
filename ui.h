#ifndef UI_H
#define UI_H

#include <array>
#include <chrono>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <windows.h>

#include "basic_structs.h"

namespace EasyTUI{

std::string next_utf8_char(const std::string& utf8, size_t& index);
std::pair<unsigned int, std::string> wchar2string(WCHAR ch);
std::vector<std::string> split_str(const std::string& text);
bool str_is_single(const std::string& s);
std::vector<BasicStructs::Pixel> str2Pixel(std::vector<std::string> str, BasicStructs::Color fcolor={255,255,255}, BasicStructs::Color bcolor={0,0,0});

class UI;

class Timer{
public:
    using TimeoutCallback = std::function<void()>;
    Timer(int interval, bool repeat);
    void start();   // 激活
    //void pause();   // 暂停
    void stop();    // 终止
    bool update(); // 
    void set_interval(int interval);
    const bool is_active() const;
    void set_on_timeout(TimeoutCallback func);
private:
    bool repeat;
    bool active = false;
    int interval = 0;
    std::chrono::steady_clock::time_point starttime{};
    TimeoutCallback timeout_func{};
};

/**
 * @brief 控件, 只会显示内容, 而不响应任何事件
 * 
 */
class StaticControl{
public:
    using Pixel = BasicStructs::Pixel;
    using Color = BasicStructs::Color;
    StaticControl(UI *ui, std::string name, int x, int y, int width, int height);
    virtual ~StaticControl() = default;
    virtual void draw() = 0;
    const int &get_height() const;
    const int &get_width() const;
    const POINT get_pos() const;
    const std::string &get_name() const;
    //void set_pos(int x, int y);
    void set_visible(bool visible);
    bool is_visible();
protected:
    bool visible = true;
    int x = 0;
    int y = 0;
    int width = 1;
    int height = 1;
    std::string name;
    UI *ui;
};

/**
 * @brief 控件, 通过回调函数响应事件
 * 
 */
class Control: public StaticControl{
public:
    //using Callback = std::function<void()>;
    Control(UI *ui, std::string name, int x, int y, int width, int height);
    virtual void handle_mouse_event(const MOUSE_EVENT_RECORD &mouse_event){}
    virtual void handle_key_event(const std::vector<KEY_EVENT_RECORD> &key_events){}
    const bool &is_hovered() const;
    void set_hovered(bool state);
    //virtual void handle_mouse_event(MOUSE_EVENT_RECORD mouse_event){};
protected:
    //Callback func{};
    bool hovered = false;
    const bool mouse_in_rect(int mousex, int mousey) const;
};

// class Slider: public Control{
// public:
//     Slider(UI *ui, std::string name, int x, int y, int width, int height, Color br_color={100,100,100}, Color bg_color={0,0,0}, Color hd_color={0,255,0});
// private:
//     //
// };

class Inputbox: public Control{
public:
    using CallbackOnEndInput = std::function<void()>;
    Inputbox(UI *ui, std::string name, int x, int y, int width, std::vector<std::string> default_txt={""}, int max_text_lenth=10, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0}, Color on_color={100,100,100}, Color cs_color={0,255,0});
    const std::vector<std::string> &get_data() const;
    std::string get_str() const;
    std::vector<Pixel> get_data_as_pixel(unsigned int begin, unsigned int end) const;
    void set_data(std::vector<std::string> new_data);
    void add_data(std::string new_data, unsigned int lenth);
    void back_data();
    void clear_data();
    void handle_mouse_event(const MOUSE_EVENT_RECORD &mouse_event);
    void handle_key_event(const std::vector<KEY_EVENT_RECORD> &key_events);
    void draw();
    void set_on_end_input(CallbackOnEndInput func);
private:
    bool any_input = false;
    bool getting_input = false;
    unsigned int cursorx{};
    unsigned int showx_offset{};
    std::vector<std::string> data{};
    std::vector<std::string> default_data{};
    int max_text_lenth;
    Color ft_color;
    Color bg_color;
    Color fm_color;
    Color fb_color;
    Color on_color;
    Color cs_color;
    std::vector<Pixel> line0;
    std::vector<Pixel> linei;
    std::vector<Pixel> line1;
    void build_linei();
    std::string txt_input_buffer{};
    unsigned int txt_input_buffer_expect_lenth{};
    bool deal_with_key_input(unsigned char ch);
    void clear_input_buffer();
    std::string get_input_buffer();
    CallbackOnEndInput endinput_func{};
};

class Label: public StaticControl{
public: 
    //Label(UI *ui, std::string name, int x, int y, int width, int height);
    Label(UI *ui, std::string name, int x, int y, int width, int height, std::vector<std::vector<Pixel>> data={{{" ",{255,255,255},{0,0,0}}}}, Color ff_color={255,255,255}, Color fb_color={0,0,0});
    void set_data(std::vector<std::vector<Pixel>> data={{{" ",{255,255,255},{0,0,0}}}});
    //note: 这个x,y参数是相对于label左上角的坐标,而不是ui的屏幕
    void set_pixel(int x, int y, Pixel pixel);
    std::vector<std::vector<Pixel>> get_data() const;
    void draw() override;
private:
    Color ff_color;
    Color fb_color;
    std::vector<Pixel> line0;
    std::vector<Pixel> line1;
    std::vector<std::vector<Pixel>> data{};
};

class LabelNoFrame: public StaticControl{
public: 
    //Label(UI *ui, std::string name, int x, int y, int width, int height);
    LabelNoFrame(UI *ui, std::string name, int x, int y, int width, int height, std::vector<std::vector<Pixel>> data={{{" ",{255,255,255},{0,0,0}}}});
    void set_data(std::vector<std::vector<Pixel>> data={{{" ",{255,255,255},{0,0,0}}}});
    //note: 这个x,y参数是相对于label左上角的坐标,而不是ui的屏幕
    void set_pixel(int x, int y, Pixel pixel);
    std::vector<std::vector<Pixel>> get_data() const;
    void draw() override;
private:
    std::vector<std::vector<Pixel>> data{};
};

class ButtonNoFrame: public Control{
public:   
    using CallbackOnPressed = std::function<void()>;
    ButtonNoFrame(UI *ui, std::string name, int x, int y, int width, int height=1, std::vector<std::vector<std::string>> text={{" "}}, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color on_color={0,255,0}, Color tx_color={255,255,255});
    //const std::vector<Pixel> &get_line0() const;
    //const std::vector<std::vector<Pixel>> &get_linei() const;
    //const std::vector<Pixel> &get_line1() const;
    //const bool is_pressed(int mousex, int mousey) const;
    void set_on_pressed(CallbackOnPressed on_pressed_func);
    void handle_mouse_event(const MOUSE_EVENT_RECORD &mouse_event) override;
    void draw() override;
    void set_data(std::vector<std::vector<std::string>> text);
private:
    Color ft_color;
    Color bg_color;
    Color on_color;
    Color tx_color;
    std::vector<std::vector<Pixel>> linei;
    std::vector<std::vector<std::string>> text;
    std::vector<int> blank_total{};
    std::vector<int> blank_fore{};
    std::vector<int> blank_back{};
    void build_linei();
    CallbackOnPressed on_pressed_func;
};

class Button: public Control{
public:   
    using CallbackOnPressed = std::function<void()>;
    Button(UI *ui, std::string name, int x, int y, int width, int height=1, std::vector<std::vector<std::string>> text={{" "}}, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0}, Color on_color={0,255,0}, Color tx_color={255,255,255});
    //const std::vector<Pixel> &get_line0() const;
    //const std::vector<std::vector<Pixel>> &get_linei() const;
    //const std::vector<Pixel> &get_line1() const;
    //const bool is_pressed(int mousex, int mousey) const;
    void set_on_pressed(CallbackOnPressed on_pressed_func);
    void handle_mouse_event(const MOUSE_EVENT_RECORD &mouse_event) override;
    void draw() override;
    void set_data(std::vector<std::vector<std::string>> text);
private:
    Color ft_color;
    Color bg_color;
    Color fm_color;
    Color fb_color;
    Color on_color;
    Color tx_color;
    std::vector<Pixel> line0;
    std::vector<std::vector<Pixel>> linei;
    std::vector<Pixel> line1;
    std::vector<std::vector<std::string>> text;
    std::vector<int> blank_total{};
    std::vector<int> blank_fore{};
    std::vector<int> blank_back{};
    void build_linei();
    CallbackOnPressed on_pressed_func;
};

class HorizontalBar final: public StaticControl{
public:
    // 构造函数
    HorizontalBar(UI *ui, std::string name, int x, int y, int width, int height=1, double default_value=0, Color ft_color={255,0,0}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0});//: x(x), y(y), width(width), height(height), ft_color(ft_color), bg_color(bg_color), fm_color(fm_color), fb_color(fb_color) 

    //const int &get_height();
    // const std::vector<Pixel> &get_line0();
    // const std::vector<Pixel> &get_line1();
    // const std::vector<Pixel> &get_linei();
    //const POINT get_pos();
    const std::vector<Pixel> &build_linei(double value);
    void draw() override;
private:
    //int x, y;            // 左上角坐标
    //int width, height;   // 宽、高
    Color ft_color;      // 填充前景色
    Color bg_color;      // 填充背景色
    Color fm_color;      // 框前景色
    Color fb_color;      // 框背景色
    Pixel vertical_frame;
    std::vector<Pixel> line0{};
    std::vector<Pixel> line1{};
    std::vector<Pixel> linei{};
};

class UI{
public:
    using Pixel = BasicStructs::Pixel;
    using Color = BasicStructs::Color;
    using PageBehavior = std::function<void()>;
    using OnOpenPage = std::function<void()>;
    UI(HWND console_hwnd, int environment, int screen_width, int screen_height);
    ~UI();

    //copy the saved background to current screen (no print)
    void cls();
    void fill_screen(std::vector<std::vector<Pixel>> background0);
    //move output cursor to (0,0) and print the whole screen
    void flash_screen();
    //get the pointer to std::vector screen
    std::vector<std::vector<Pixel>> *get_screen();
    const int get_screen_height() const;
    const int get_screen_width() const;
    std::pair<std::pair<bool, MOUSE_EVENT_RECORD>, std::pair<bool, std::vector<KEY_EVENT_RECORD>>> get_console_events();
    void ignore_console_events();
    RECT get_window_pos() const;
    //update mouse_pos and return mouse_pos
    POINT get_mouse_pos_at_monitor();
    POINT get_monitor_center_info();
    void update_mouse_pixel_pos(const MOUSE_EVENT_RECORD &mouse_event);
    //bool get_mouse_state();
    void set_mouse_pos(POINT pos) const;
    void set_mouse_to_monitor_center();
    bool get_keydown(int key_id) const;
    void hide_cursor() const;
    void show_cursor() const;
    void set_client_and_window_size(int width, int height) const;
    void update_window_info();
    std::array<int, 2> get_console_center() const;
    bool get_in_out_handle();
    void set_window_title(std::string title) const;
    void put_text_horizental(const int x, const int y, const std::vector<Pixel> &text);
    void draw_horizontalbar(HorizontalBar *bar);
    void put_pixel(int x, int y, Pixel pixel);

    void switch_page(unsigned int new_page_id);//切换UI页面
    unsigned int add_page();
    unsigned int get_page_id();//获取当前UI页面编号
    //void add_button(int x, int y, int width, int height=1, std::vector<std::string> text={""}, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0}, Color on_color={100,100,100});
    //void add_button(Button &button);
    unsigned int get_page_num();//获取已添加的页面数量

    void clear_controls_all();//delete all controls
    void clear_controls_page(unsigned int page_id);

    void set_page_behavior(unsigned int page_id, PageBehavior func);
    void clear_page_behavior(unsigned int page_id);
    //设置打开某页面时的初始化行为
    void set_openpage_behavior(unsigned int page_id, OnOpenPage func);
    void clear_openpage_behavior(unsigned int page_id);
    void delete_all_pages();

    std::vector<std::unique_ptr<StaticControl>> &get_controls(unsigned int page_id);

    template<typename T = StaticControl>
    T* get_control_by_name(unsigned int page_id, const std::string& name) const {
        if (page_id >= controls.size()){
            return nullptr;
        }
        for (const auto& control: controls[page_id]) {
            if (control->get_name() == name) {
                return dynamic_cast<T*>(control.get());
            }
        }
        return nullptr;
    }


    void run();
    void quit();

    Timer *add_timer(int interval, bool repeat);
    
    template<typename T, typename... Args>
    T* add_control(unsigned int page_id, Args&&... args) {
        static_assert(std::is_base_of<StaticControl, T>::value, "T must derive from StaticControl");
        if (page_id < controls.size()){
            auto control = std::make_unique<T>(this, std::forward<Args>(args)...);
            T* control_ptr = control.get();
            controls[page_id].push_back(std::move(control));
            return control_ptr;
        }else{
            throw std::runtime_error("page id out of range");
        }
        return nullptr;
    }   
    
private:
    bool running = false;
    int screen_height;
    int screen_width;
    int monitor_centerx;
    int monitor_centery;

    HWND hwnd;
    RECT window_rect;

    int environment;

    std::array<int, 4> ori_rect;
    COORD ori_buffer_size;
    SMALL_RECT ori_client_rect;
    SMALL_RECT current_client_rect;

    LONG_PTR ori_style;

    HANDLE std_in, std_out;
    CONSOLE_CURSOR_INFO cursor_info;
    DWORD default_consolemode;

    unsigned int font_Y = 16;
    unsigned int default_font_Y;
    unsigned int new_font_Y;
    WCHAR default_font_face[LF_FACESIZE];

    unsigned int dt_width;
    unsigned int dt_height;
    int console_centerx;
    int console_centery;
    
    std::vector<std::vector<Pixel>> background;
    std::vector<std::vector<Pixel>> screen;
    unsigned int page_id = 0;
    
    std::vector<std::unique_ptr<Timer>> timers;
    void update_timers();
    void update_controls();

    std::vector<OnOpenPage> openpage_behaviors{};
    OnOpenPage default_openpage_behavior = [&](){return;};
    std::vector<PageBehavior> page_behaviors{};
    PageBehavior default_behavior = [&](){
        cls();
        //cout << controls.size() << std::endl;
        update_timers();
        update_controls();
        flash_screen();
        Sleep(50);
    };

    POINT mouse_pos{};
    //POINT *mouse_ptr = &mouse_pos;
    POINT mouse_pixel_pos{};
    HCURSOR invisible_cursor;

    std::vector<std::vector<std::unique_ptr<StaticControl>>> controls;
    //std::vector<Label> labels{};
    //std::vector<Button> buttons{};
    //std::vector<HorizontalBar> bars{};

    std::string construct_string_stream(const Pixel &pixel, const std::string &end);
    static void static_cleanup();
    static BOOL WINAPI console_handler(DWORD ctrl_type);
};


class LayoutHelper{
public:
    using Pixel = BasicStructs::Pixel;
    using Color = BasicStructs::Color;
    LayoutHelper(UI *ui);
    LayoutHelper &set_page(unsigned int page_id);
    //将x偏移dx
    LayoutHelper &moveX(int dx);
    //将y偏移dy
    LayoutHelper &moveY(int dy);
    //将x移动到nx
    LayoutHelper &movetoX(int nx);
    //将y移动到ny
    LayoutHelper &movetoY(int ny);
    //将x移动至横向第m个n等分点
    LayoutHelper &equalX(unsigned int n, unsigned int m);
    //将y移动至纵向第m个n等分点
    LayoutHelper &equalY(unsigned int n, unsigned int m);
    //移动x到最左侧
    LayoutHelper &moveXl();
    //移动x到最右侧
    LayoutHelper &moveXr();
    //移动y到最上侧
    LayoutHelper &moveYt();
    //移动y到最下侧
    LayoutHelper &moveYb();
    //在左侧放置控件
    LayoutHelper &putXl();
    //在右侧放置控件(默认)
    LayoutHelper &putXr();
    //在上侧放置控件
    LayoutHelper &putYt();
    //在下侧放置控件(默认)
    LayoutHelper &putYb();
    //添加控件时自动移动x
    LayoutHelper &autoX(bool a=false);
    //添加控件时自动移动y
    LayoutHelper &autoY(bool a=false);
    //LayoutHelper &add_control(std::string name, unsigne);
    Label *addLabel(std::string name, int width, int height, std::vector<std::vector<Pixel>> data={{{" ",{255,255,255},{0,0,0}}}}, Color ff_color={255,255,255}, Color fb_color={0,0,0});
    LabelNoFrame *addLabelNoFrame(std::string name, int width, int height, std::vector<std::vector<Pixel>> data={{{" ",{255,255,255},{0,0,0}}}});
    Button *addButton(std::string name, int width, int height=1, std::vector<std::vector<std::string>> text={{" "}}, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0}, Color on_color={0,255,0}, Color tx_color={255,255,255});
    ButtonNoFrame *addButtonNoFrame(std::string name, int width, int height=1, std::vector<std::vector<std::string>> text={{" "}}, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color on_color={0,255,0}, Color tx_color={255,255,255});
    Inputbox *addInputbox(std::string name, int width, std::vector<std::string> default_txt={""}, int max_text_lenth=10, Color ft_color={0,0,255}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0}, Color on_color={100,100,100}, Color cs_color={0,255,0});
    HorizontalBar *addHorizontalBar(std::string name, int width, int height=1, double default_value=0, Color ft_color={255,0,0}, Color bg_color={0,0,0}, Color fm_color={255,255,255}, Color fb_color={0,0,0});

    unsigned int getX() const;
    unsigned int getY() const;
private:
    UI *ui;
    unsigned int page_id = 0;
    unsigned int x = 1;
    unsigned int y = 1;
    const int maxx;
    const int maxy;
    bool put_at_right = true;
    bool put_at_bottom = true;
    bool auto_moveX = false;
    bool auto_moveY = false;

    void process_pos(int width, int height, int &x0, int &y0);
    void process_pos_noframe(int width, int height, int &x0, int &y0);
};

}

#endif