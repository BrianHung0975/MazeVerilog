#include <SDL.h>
#include <verilated.h>
#include <verilated_vcd_c.h>

#include "Vmaze_32x32_top.h"
#include "Vmaze_32x32_top___024root.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

namespace {

constexpr int CYCLES_PER_FRAME = 781;
constexpr int PANEL_W = 600;
constexpr int MINIMAP_W = 380;
constexpr int WIN_H = 740;

struct Glyph {
    char ch;
    uint8_t rows[7];
};

constexpr Glyph FONT_5X7[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {',', {0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x04}},
    {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'/', {0x01, 0x02, 0x04, 0x04, 0x08, 0x10, 0x00}},
    {'(', {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}},
    {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}},
    {'[', {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E}},
    {']', {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E}},
    {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
};

const uint8_t* find_glyph(char c) {
    char uc = (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
    for (const auto& g : FONT_5X7) {
        if (g.ch == uc) return g.rows;
    }
    return FONT_5X7[0].rows;
}

void draw_text(SDL_Renderer* ren, int x, int y, const std::string& text, int scale, SDL_Color col, int pitch_override = 0) {
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, col.a);
    int cx = x;
    int step = (pitch_override > 0) ? pitch_override : (6 * scale);
    for (char c : text) {
        const uint8_t* rows = find_glyph(c);
        for (int r = 0; r < 7; ++r) {
            for (int bit = 0; bit < 5; ++bit) {
                if (rows[r] & (1 << (4 - bit))) {
                    SDL_Rect px{cx + bit * scale, y + r * scale, scale, scale};
                    SDL_RenderFillRect(ren, &px);
                }
            }
        }
        cx += step;
    }
}

void draw_filled_circle(SDL_Renderer* ren, int cx, int cy, int r) {
    for (int dy = -r; dy <= r; ++dy) {
        int dx = static_cast<int>(std::sqrt(static_cast<double>(r * r - dy * dy)));
        SDL_RenderDrawLine(ren, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

void draw_7seg(SDL_Renderer* ren, int x, int y, int w, int h, uint8_t seg_bits) {
    SDL_Rect bg{x, y, w, h};
    SDL_SetRenderDrawColor(ren, 16, 20, 26, 255);
    SDL_RenderFillRect(ren, &bg);
    SDL_SetRenderDrawColor(ren, 55, 65, 81, 255);
    SDL_RenderDrawRect(ren, &bg);

    int t = std::max(4, w / 7);
    int pad = 6;
    int inner_w = w - 2 * pad;
    int mid_y = y + h / 2;

    SDL_Rect segs[7] = {
        {x + pad + t / 2, y + pad, inner_w - t, t},                               // a
        {x + w - pad - t, y + pad + t / 2, t, h / 2 - pad - t / 2},               // b
        {x + w - pad - t, mid_y + t / 2, t, h / 2 - pad - t / 2},                 // c
        {x + pad + t / 2, y + h - pad - t, inner_w - t, t},                       // d
        {x + pad, mid_y + t / 2, t, h / 2 - pad - t / 2},                         // e
        {x + pad, y + pad + t / 2, t, h / 2 - pad - t / 2},                       // f
        {x + pad + t / 2, mid_y - t / 2, inner_w - t, t},                         // g
    };

    for (int i = 0; i < 7; ++i) {
        if ((seg_bits >> i) & 1) {
            SDL_SetRenderDrawColor(ren, 239, 68, 68, 255);
        } else {
            SDL_SetRenderDrawColor(ren, 42, 24, 28, 255);
        }
        SDL_RenderFillRect(ren, &segs[i]);
    }
}

class Lcd1602Receiver {
public:
    std::string line1 = std::string(16, ' ');
    std::string line2 = std::string(16, ' ');

    void sample(uint8_t rs, uint8_t rw, uint8_t e, uint8_t db) {
        if (prev_e_ == 1 && e == 0 && rw == 0) {
            if (rs == 0) {
                if (db == 0x01) {
                    line1.assign(16, ' ');
                    line2.assign(16, ' ');
                    cursor_row_ = 0;
                    cursor_col_ = 0;
                } else if (db >= 0x80 && db <= 0x8F) {
                    cursor_row_ = 0;
                    cursor_col_ = db - 0x80;
                } else if (db >= 0xC0 && db <= 0xCF) {
                    cursor_row_ = 1;
                    cursor_col_ = db - 0xC0;
                } else if (db == 0x0C || db == 0x06 || db == 0x38) {
                    display_on_ = true;
                }
            } else {
                char ch = (db >= 0x20 && db <= 0x7E) ? static_cast<char>(db) : ' ';
                if (cursor_col_ >= 0 && cursor_col_ < 16) {
                    if (cursor_row_ == 0) line1[cursor_col_] = ch;
                    else line2[cursor_col_] = ch;
                }
                if (cursor_col_ < 16) cursor_col_++;
            }
        }
        prev_e_ = e;
    }

    bool is_display_on() const { return display_on_; }

private:
    uint8_t prev_e_ = 0;
    int cursor_row_ = 0;
    int cursor_col_ = 0;
    bool display_on_ = false;
};

void draw_lcd1602(SDL_Renderer* ren, int x, int y, int w, int h, const Lcd1602Receiver& lcd) {
    SDL_Rect frame{x, y, w, h};
    SDL_SetRenderDrawColor(ren, 22, 28, 36, 255);
    SDL_RenderFillRect(ren, &frame);
    SDL_SetRenderDrawColor(ren, 71, 85, 105, 255);
    SDL_RenderDrawRect(ren, &frame);

    SDL_Rect glass{x + 8, y + 8, w - 16, h - 16};
    if (lcd.is_display_on()) {
        SDL_SetRenderDrawColor(ren, 134, 194, 50, 255);
    } else {
        SDL_SetRenderDrawColor(ren, 52, 74, 34, 255);
    }
    SDL_RenderFillRect(ren, &glass);

    if (lcd.is_display_on()) {
        SDL_SetRenderDrawColor(ren, 120, 178, 42, 255);
        for (int row = 0; row < 2; ++row) {
            for (int col = 0; col < 16; ++col) {
                SDL_Rect cell{x + 14 + col * 13, y + 14 + row * 24, 11, 18};
                SDL_RenderFillRect(ren, &cell);
            }
        }
        SDL_Color ink{18, 38, 12, 255};
        draw_text(ren, x + 15, y + 16, lcd.line1, 2, ink, 13);
        draw_text(ren, x + 15, y + 40, lcd.line2, 2, ink, 13);
    }
}

bool is_boss_obs(int x, int y) {
    return (x == 3 && y == 3) || (x == 12 && y == 3) ||
           (x == 3 && y == 12) || (x == 12 && y == 12);
}

bool is_in_ring(int x, int y, int bx, int by, int r) {
    if (r <= 0) return false;
    int rx = (x < bx) ? (bx - x) : ((x > bx + 1) ? (x - (bx + 1)) : 0);
    int ry = (y < by) ? (by - y) : ((y > by + 1) ? (y - (by + 1)) : 0);
    int max_d = std::max(rx, ry);
    return (max_d == r) && ((rx + ry) <= (2 * r - 1));
}

struct ButtonRect {
    SDL_Rect rect;
    const char* label;
};

bool point_in_rect(int mx, int my, const SDL_Rect& r) {
    return mx >= r.x && mx < (r.x + r.w) && my >= r.y && my < (r.y + r.h);
}

void draw_button(SDL_Renderer* ren, const ButtonRect& btn, bool active, SDL_Color active_bg) {
    SDL_Color bg = active ? active_bg : SDL_Color{38, 46, 58, 255};
    SDL_Color border = active ? SDL_Color{226, 232, 240, 255} : SDL_Color{71, 85, 105, 255};
    SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(ren, &btn.rect);
    SDL_SetRenderDrawColor(ren, border.r, border.g, border.b, 255);
    SDL_RenderDrawRect(ren, &btn.rect);

    int scale = 2;
    int tw = static_cast<int>(std::strlen(btn.label)) * 6 * scale - scale;
    int th = 7 * scale;
    int tx = btn.rect.x + (btn.rect.w - tw) / 2;
    int ty = btn.rect.y + (btn.rect.h - th) / 2;
    draw_text(ren, tx, ty, btn.label, scale, SDL_Color{241, 245, 249, 255});
}

} // namespace

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);

    std::string vcd_path;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--vcd" && i + 1 < argc) {
            vcd_path = argv[++i];
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    bool show_minimap = true;
    int win_w = PANEL_W + (show_minimap ? MINIMAP_W : 0);
    SDL_Window* window = SDL_CreateWindow(
        "MazeVerilog - 32x32 Maze + 16x16 Boss Room + LCD/7-Seg",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        win_w, WIN_H, SDL_WINDOW_SHOWN
    );
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* ren = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!ren) {
        ren = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!ren) {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    auto* top = new Vmaze_32x32_top;
    VerilatedVcdC* tfp = nullptr;
    uint64_t sim_time = 0;

    if (!vcd_path.empty()) {
        Verilated::traceEverOn(true);
        tfp = new VerilatedVcdC;
        top->trace(tfp, 99);
        tfp->open(vcd_path.c_str());
    }

    Lcd1602Receiver lcd;

    auto eval_step = [&]() {
        top->clk = 0;
        top->eval();
        if (tfp) tfp->dump(sim_time++);
        top->clk = 1;
        top->eval();
        lcd.sample(top->lcd_rs, top->lcd_rw, top->lcd_e, top->lcd_db);
        if (tfp) tfp->dump(sim_time++);
    };

    top->rst_n = 0;
    top->sw_row_inv = 0;
    top->btn_up = 0;
    top->btn_down = 0;
    top->btn_left = 0;
    top->btn_right = 0;
    top->btn_action = 0;
    for (int i = 0; i < 8; ++i) eval_step();
    top->rst_n = 1;

    const ButtonRect btn_up_ui  {{388, 552, 48, 36}, "UP"};
    const ButtonRect btn_lt_ui  {{336, 594, 48, 36}, "LT"};
    const ButtonRect btn_act_ui {{388, 594, 48, 36}, "ACT"};
    const ButtonRect btn_rt_ui  {{440, 594, 48, 36}, "RT"};
    const ButtonRect btn_dn_ui  {{388, 636, 48, 36}, "DN"};
    const ButtonRect btn_rst_ui {{498, 552, 82, 36}, "BT0 RST"};
    const ButtonRect btn_inv_ui {{498, 594, 82, 36}, "SW0 INV"};
    const ButtonRect btn_map_ui {{498, 636, 82, 36}, "MAP DBG"};

    bool sw_row_inv = false;
    bool mouse_down = false;
    int mouse_x = 0, mouse_y = 0;
    std::array<std::array<float, 16>, 16> led_bright{};

    bool running = true;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            } else if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
                switch (ev.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_i:
                        sw_row_inv = !sw_row_inv;
                        break;
                    case SDLK_m:
                        show_minimap = !show_minimap;
                        SDL_SetWindowSize(window, PANEL_W + (show_minimap ? MINIMAP_W : 0), WIN_H);
                        break;
                    default:
                        break;
                }
            } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                mouse_down = true;
                mouse_x = ev.button.x;
                mouse_y = ev.button.y;
                if (point_in_rect(mouse_x, mouse_y, btn_inv_ui.rect)) {
                    sw_row_inv = !sw_row_inv;
                } else if (point_in_rect(mouse_x, mouse_y, btn_map_ui.rect)) {
                    show_minimap = !show_minimap;
                    SDL_SetWindowSize(window, PANEL_W + (show_minimap ? MINIMAP_W : 0), WIN_H);
                }
            } else if (ev.type == SDL_MOUSEBUTTONUP && ev.button.button == SDL_BUTTON_LEFT) {
                mouse_down = false;
            } else if (ev.type == SDL_MOUSEMOTION) {
                mouse_x = ev.motion.x;
                mouse_y = ev.motion.y;
            }
        }

        const uint8_t* keys = SDL_GetKeyboardState(nullptr);
        bool up_pressed = keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W] ||
                          (mouse_down && point_in_rect(mouse_x, mouse_y, btn_up_ui.rect));
        bool dn_pressed = keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S] ||
                          (mouse_down && point_in_rect(mouse_x, mouse_y, btn_dn_ui.rect));
        bool lt_pressed = keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A] ||
                          (mouse_down && point_in_rect(mouse_x, mouse_y, btn_lt_ui.rect));
        bool rt_pressed = keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D] ||
                          (mouse_down && point_in_rect(mouse_x, mouse_y, btn_rt_ui.rect));
        bool act_pressed = keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_J] ||
                           (mouse_down && point_in_rect(mouse_x, mouse_y, btn_act_ui.rect));
        bool rst_pressed = keys[SDL_SCANCODE_R] ||
                           (mouse_down && point_in_rect(mouse_x, mouse_y, btn_rst_ui.rect));

        top->btn_up = up_pressed ? 1 : 0;
        top->btn_down = dn_pressed ? 1 : 0;
        top->btn_left = lt_pressed ? 1 : 0;
        top->btn_right = rt_pressed ? 1 : 0;
        top->btn_action = act_pressed ? 1 : 0;
        top->rst_n = rst_pressed ? 0 : 1;
        top->sw_row_inv = sw_row_inv ? 1 : 0;

        int hits[16][16] = {};
        for (int cyc = 0; cyc < CYCLES_PER_FRAME; ++cyc) {
            eval_step();
            uint16_t row_mask = top->mat_row;
            uint16_t col_mask = top->mat_col;
            for (int r = 0; r < 16; ++r) {
                if ((row_mask >> r) & 1) {
                    for (int c = 0; c < 16; ++c) {
                        if ((col_mask >> c) & 1) {
                            hits[r][c] += 1;
                        }
                    }
                }
            }
        }

        for (int r = 0; r < 16; ++r) {
            for (int c = 0; c < 16; ++c) {
                float duty = static_cast<float>(hits[r][c]) * 16.0f / static_cast<float>(CYCLES_PER_FRAME);
                duty = std::min(1.0f, duty);
                led_bright[r][c] = led_bright[r][c] * 0.25f + duty * 0.75f;
            }
        }

        SDL_SetRenderDrawColor(ren, 15, 23, 42, 255);
        SDL_RenderClear(ren);

        draw_text(ren, 54, 18, "VERIINSTRUMENT // MAZE + BOSS", 2, SDL_Color{226, 232, 240, 255});
        draw_text(ren, 420, 20, "46.9KHZ SIM", 2, SDL_Color{148, 163, 184, 255});

        // 16x16 Matrix LED centered
        SDL_Rect mat_bg{54, 46, 492, 492};
        SDL_SetRenderDrawColor(ren, 9, 13, 22, 255);
        SDL_RenderFillRect(ren, &mat_bg);
        SDL_SetRenderDrawColor(ren, 51, 65, 85, 255);
        SDL_RenderDrawRect(ren, &mat_bg);

        for (int r = 0; r < 16; ++r) {
            for (int c = 0; c < 16; ++c) {
                float b = led_bright[r][c];
                uint8_t cr = static_cast<uint8_t>(28 + b * 227);
                uint8_t cg = static_cast<uint8_t>(20 + b * 60);
                uint8_t cb = static_cast<uint8_t>(22 + b * 24);
                int cx = 60 + c * 30 + 15;
                int cy = 52 + r * 30 + 15;
                SDL_SetRenderDrawColor(ren, cr, cg, cb, 255);
                draw_filled_circle(ren, cx, cy, 11);
            }
        }

        // 16x2 Character LCD
        draw_lcd1602(ren, 34, 552, 232, 72, lcd);

        // Static 7-Segment Display (Boss HP)
        draw_7seg(ren, 276, 552, 48, 72, static_cast<uint8_t>(top->seg_boss));
        draw_text(ren, 276, 632, "BOSS", 2, SDL_Color{248, 113, 113, 255});

        // Onboard LEDs D0 & D1 (Active-Low)
        bool d0_on = (top->led_alive == 0);
        bool d1_on = (top->led_win == 0);

        SDL_SetRenderDrawColor(ren, d0_on ? 34 : 24, d0_on ? 197 : 42, d0_on ? 94 : 32, 255);
        draw_filled_circle(ren, 44, 646, 8);
        draw_text(ren, 58, 640, "D0 ALIVE", 2, SDL_Color{203, 213, 225, 255});

        SDL_SetRenderDrawColor(ren, d1_on ? 250 : 40, d1_on ? 204 : 38, d1_on ? 21 : 24, 255);
        draw_filled_circle(ren, 174, 646, 8);
        draw_text(ren, 188, 640, "D1 WIN", 2, SDL_Color{203, 213, 225, 255});

        draw_text(ren, 34, 682, "SPACE: SLASH / SECRET", 2, SDL_Color{148, 163, 184, 255});

        // Virtual Push Buttons & Switches
        draw_button(ren, btn_up_ui, up_pressed, SDL_Color{37, 99, 235, 255});
        draw_button(ren, btn_dn_ui, dn_pressed, SDL_Color{37, 99, 235, 255});
        draw_button(ren, btn_lt_ui, lt_pressed, SDL_Color{37, 99, 235, 255});
        draw_button(ren, btn_rt_ui, rt_pressed, SDL_Color{37, 99, 235, 255});
        draw_button(ren, btn_act_ui, act_pressed, SDL_Color{168, 85, 247, 255});
        draw_button(ren, btn_rst_ui, rst_pressed, SDL_Color{220, 38, 38, 255});
        draw_button(ren, btn_inv_ui, sw_row_inv, SDL_Color{217, 119, 6, 255});
        draw_button(ren, btn_map_ui, show_minimap, SDL_Color{13, 148, 136, 255});

        // Debug Minimap Panel
        if (show_minimap) {
            SDL_SetRenderDrawColor(ren, 30, 41, 59, 255);
            SDL_RenderDrawLine(ren, PANEL_W, 16, PANEL_W, WIN_H - 16);

            const auto* r = top->rootp;
            const bool in_boss = (r->maze_32x32_top__DOT__in_boss_room != 0);
            const int px_pos = r->maze_32x32_top__DOT__px;
            const int py_pos = r->maze_32x32_top__DOT__py;
            const int cam_x = r->maze_32x32_top__DOT__cam_x;
            const int cam_y = r->maze_32x32_top__DOT__cam_y;
            const int hp = r->maze_32x32_top__DOT__player_hp;
            const int has_key = r->maze_32x32_top__DOT__has_key;
            const bool sword = (r->maze_32x32_top__DOT__has_sword != 0);
            const int boss_x = r->maze_32x32_top__DOT__boss_x;
            const int boss_y = r->maze_32x32_top__DOT__boss_y;
            const int boss_hp = r->maze_32x32_top__DOT__boss_hp;
            const int ring_rad = r->maze_32x32_top__DOT__ring_r;
            const bool cross_warn = (r->maze_32x32_top__DOT__boss_cross_warn != 0);
            const bool cross_fire = (r->maze_32x32_top__DOT__boss_cross_fire != 0);
            const bool ring_warn = (r->maze_32x32_top__DOT__boss_ring_warn != 0);
            const bool ring_fire = (r->maze_32x32_top__DOT__boss_ring_fire != 0);
            const int huns = r->maze_32x32_top__DOT__step_hundreds;
            const int tens = r->maze_32x32_top__DOT__step_tens;
            const int ones = r->maze_32x32_top__DOT__step_ones;
            const bool won = (r->maze_32x32_top__DOT__game_won != 0);
            const bool over = (r->maze_32x32_top__DOT__game_over != 0);

            draw_text(ren, PANEL_W + 30, 18,
                      in_boss ? "16X16 BOSS ROOM MINIMAP" : "32X32 MAZE MINIMAP",
                      2, SDL_Color{56, 189, 248, 255});

            const int map_x0 = PANEL_W + 30;
            const int map_y0 = 46;
            SDL_Rect map_bg{map_x0 - 2, map_y0 - 2, 324, 324};
            SDL_SetRenderDrawColor(ren, 9, 13, 22, 255);
            SDL_RenderFillRect(ren, &map_bg);
            SDL_SetRenderDrawColor(ren, 51, 65, 85, 255);
            SDL_RenderDrawRect(ren, &map_bg);

            if (!in_boss) {
                const int cell_sz = 10;
                for (int y = 0; y < 32; ++y) {
                    uint32_t row_bits = r->maze_32x32_top__DOT__maze[y];
                    for (int x = 0; x < 32; ++x) {
                        bool rom_wall = ((row_bits >> (31 - x)) & 1) != 0;
                        SDL_Rect cell{map_x0 + x * cell_sz, map_y0 + y * cell_sz, cell_sz - 1, cell_sz - 1};

                        bool is_sec1 = (x == 8 && y == 7 && !r->maze_32x32_top__DOT__sec1_open);
                        bool is_sec2 = (x == 7 && y == 20 && !r->maze_32x32_top__DOT__sec2_open);
                        bool is_sec_open = (x == 8 && y == 7 && r->maze_32x32_top__DOT__sec1_open) ||
                                           (x == 7 && y == 20 && r->maze_32x32_top__DOT__sec2_open);
                        bool is_door = (x == 28 && y == 29 && !r->maze_32x32_top__DOT__boss_door_open);
                        bool is_g0 = (r->maze_32x32_top__DOT__g0_hp > 0 && x == 9 && y == r->maze_32x32_top__DOT__g0_y);
                        bool is_g1 = (r->maze_32x32_top__DOT__g1_hp > 0 && x == r->maze_32x32_top__DOT__g1_x && y == 21);
                        bool is_g2 = (r->maze_32x32_top__DOT__g2_hp > 0 && x == r->maze_32x32_top__DOT__g2_x && y == 5);
                        bool g_fast = (is_g0 && r->maze_32x32_top__DOT__g0_near) ||
                                      (is_g1 && r->maze_32x32_top__DOT__g1_near) ||
                                      (is_g2 && r->maze_32x32_top__DOT__g2_near);

                        if (x == px_pos && y == py_pos) {
                            SDL_SetRenderDrawColor(ren, 34, 197, 94, 255);
                        } else if (is_g0 || is_g1 || is_g2) {
                            if (g_fast) SDL_SetRenderDrawColor(ren, 239, 68, 68, 255);
                            else SDL_SetRenderDrawColor(ren, 248, 113, 113, 255);
                        } else if (!r->maze_32x32_top__DOT__key_taken && x == 29 && y == 5) {
                            SDL_SetRenderDrawColor(ren, 250, 204, 21, 255);
                        } else if (!sword && x == 6 && y == 8) {
                            SDL_SetRenderDrawColor(ren, 56, 189, 248, 255);
                        } else if (!r->maze_32x32_top__DOT__potion_taken && x == 8 && y == 18) {
                            SDL_SetRenderDrawColor(ren, 244, 114, 182, 255);
                        } else if (x == 30 && y == 30) {
                            SDL_SetRenderDrawColor(ren, 250, 204, 21, 255);
                        } else if (is_door) {
                            SDL_SetRenderDrawColor(ren, 249, 115, 22, 255);
                        } else if (is_sec1 || is_sec2) {
                            SDL_SetRenderDrawColor(ren, 168, 85, 247, 255);
                        } else if (rom_wall && !is_sec_open) {
                            SDL_SetRenderDrawColor(ren, 100, 116, 139, 255);
                        } else {
                            SDL_SetRenderDrawColor(ren, 15, 23, 42, 255);
                        }
                        SDL_RenderFillRect(ren, &cell);
                    }
                }

                SDL_Rect vp{
                    map_x0 + cam_x * cell_sz - 1,
                    map_y0 + cam_y * cell_sz - 1,
                    16 * cell_sz + 1,
                    16 * cell_sz + 1
                };
                SDL_SetRenderDrawColor(ren, 56, 189, 248, 255);
                SDL_RenderDrawRect(ren, &vp);
                SDL_Rect vp2{vp.x + 1, vp.y + 1, vp.w - 2, vp.h - 2};
                SDL_RenderDrawRect(ren, &vp2);
            } else {
                const int cell_sz = 20;
                for (int y = 0; y < 16; ++y) {
                    for (int x = 0; x < 16; ++x) {
                        SDL_Rect cell{map_x0 + x * cell_sz, map_y0 + y * cell_sz, cell_sz - 1, cell_sz - 1};
                        bool obs = is_boss_obs(x, y);
                        bool is_boss_cell = (boss_hp > 0) && (x >= boss_x && x <= boss_x + 1 && y >= boss_y && y <= boss_y + 1);
                        bool on_cross = (boss_hp > 0) && (cross_warn || cross_fire) && !obs &&
                                        (x == boss_x || x == boss_x + 1 || y == boss_y || y == boss_y + 1);
                        bool on_ring = (boss_hp > 0) && (ring_warn || ring_fire) && !obs &&
                                       is_in_ring(x, y, boss_x, boss_y, ring_rad);

                        if (x == px_pos && y == py_pos) {
                            SDL_SetRenderDrawColor(ren, 34, 197, 94, 255);
                        } else if (is_boss_cell) {
                            SDL_SetRenderDrawColor(ren, 239, 68, 68, 255);
                        } else if (obs) {
                            SDL_SetRenderDrawColor(ren, 100, 116, 139, 255);
                        } else if (on_cross || on_ring) {
                            if (cross_fire || ring_fire) SDL_SetRenderDrawColor(ren, 249, 115, 22, 255);
                            else SDL_SetRenderDrawColor(ren, 234, 179, 8, 255);
                        } else if (x == 0 && y == 0) {
                            SDL_SetRenderDrawColor(ren, 45, 212, 191, 255); // Return portal
                        } else if (x == 15 && y == 15) {
                            SDL_SetRenderDrawColor(ren, boss_hp == 0 ? 250 : 60, boss_hp == 0 ? 204 : 60, 21, 255);
                        } else {
                            SDL_SetRenderDrawColor(ren, 15, 23, 42, 255);
                        }
                        SDL_RenderFillRect(ren, &cell);
                    }
                }
            }

            auto fmt2 = [](int v) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "%02d", v);
                return std::string(buf);
            };
            int ty = 384;
            draw_text(ren, map_x0, ty,       "ROOM  : " + std::string(in_boss ? "BOSS 16X16" : "MAZE 32X32"), 2, SDL_Color{56, 189, 248, 255});
            draw_text(ren, map_x0, ty + 24,  "POS   : (" + fmt2(px_pos) + ", " + fmt2(py_pos) + ") STEPS:" + std::to_string(huns) + std::to_string(tens) + std::to_string(ones), 2, SDL_Color{226, 232, 240, 255});
            draw_text(ren, map_x0, ty + 48,  "HP    : " + std::to_string(hp) + " (MAX 5+)  KEY:" + std::to_string(has_key), 2, SDL_Color{74, 222, 128, 255});
            draw_text(ren, map_x0, ty + 72,  std::string("SWORD : ") + (sword ? "HOLY (DMG 2)" : "IRON (DMG 1)"), 2, SDL_Color{56, 189, 248, 255});
            draw_text(ren, map_x0, ty + 96,  "BOSS  : " + std::to_string(boss_hp) + "/5   " + (won ? "VICTORY" : (over ? "GAME OVER" : "")), 2, SDL_Color{248, 113, 113, 255});

            draw_text(ren, map_x0, ty + 136, "MINIMAP LEGEND:", 2, SDL_Color{148, 163, 184, 255});
            draw_text(ren, map_x0, ty + 160, "PURPLE: 4X4 SECRET WALL", 2, SDL_Color{192, 132, 252, 255});
            draw_text(ren, map_x0, ty + 184, "ORANGE: BOSS DOOR", 2, SDL_Color{251, 146, 60, 255});
            draw_text(ren, map_x0, ty + 208, "YELLOW: KEY / BOSS PORTAL", 2, SDL_Color{250, 204, 21, 255});
            draw_text(ren, map_x0, ty + 232, "BLUE  : HOLY SWORD", 2, SDL_Color{56, 189, 248, 255});
            draw_text(ren, map_x0, ty + 256, "PINK  : +2 HP POTION", 2, SDL_Color{244, 114, 182, 255});
            draw_text(ren, map_x0, ty + 280, "RED   : GUARD / 2X2 BOSS", 2, SDL_Color{248, 113, 113, 255});
            draw_text(ren, map_x0, ty + 308, "R:RST  I:SW0  M:MAP  ESC:QUIT", 2, SDL_Color{148, 163, 184, 255});
        }

        SDL_RenderPresent(ren);
    }

    if (tfp) {
        tfp->close();
        delete tfp;
    }
    top->final();
    delete top;

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
