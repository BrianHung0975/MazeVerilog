#include <verilated.h>
#include <verilated_vcd_c.h>

#include "Vmaze_32x32_top.h"
#include "Vmaze_32x32_top___024root.h"

#include <array>
#include <cstdint>
#include <iostream>
#include <queue>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// SIM_SHIFT=12 -> DB_MAX = 58, FAST_TICK_MAX = 732, GAME_TICK = 2 * 733 = 1466
constexpr int DB_WAIT_CYCLES = 64;
constexpr int FAST_TICK_CYCLES = 740;
constexpr int GAME_TICK_CYCLES = 1480;
constexpr int LCD_REFRESH_CYCLES = 260;

constexpr uint8_t SEG_LUT[6] = {
    0b0111111, // 0
    0b0000110, // 1
    0b1011011, // 2
    0b1001111, // 3
    0b1100110, // 4
    0b1101101  // 5
};

class LcdObserver {
public:
    std::string line1 = std::string(16, ' ');
    std::string line2 = std::string(16, ' ');
    bool initialized = false;

    void sample(uint8_t rs, uint8_t rw, uint8_t e, uint8_t db) {
        if (prev_e_ == 1 && e == 0 && rw == 0) {
            if (rs == 0) {
                if (db == 0x01) {
                    line1.assign(16, ' ');
                    line2.assign(16, ' ');
                    row_ = 0;
                    col_ = 0;
                } else if (db >= 0x80 && db <= 0x8F) {
                    row_ = 0;
                    col_ = db - 0x80;
                } else if (db >= 0xC0 && db <= 0xCF) {
                    row_ = 1;
                    col_ = db - 0xC0;
                } else if (db == 0x0C) {
                    initialized = true;
                }
            } else {
                char ch = (db >= 0x20 && db <= 0x7E) ? static_cast<char>(db) : ' ';
                if (col_ >= 0 && col_ < 16) {
                    if (row_ == 0) line1[col_] = ch;
                    else line2[col_] = ch;
                }
                if (col_ < 16) col_++;
            }
        }
        prev_e_ = e;
    }

private:
    uint8_t prev_e_ = 0;
    int row_ = 0;
    int col_ = 0;
};

struct SimHarness {
    Vmaze_32x32_top* top = nullptr;
    VerilatedVcdC* tfp = nullptr;
    uint64_t sim_time = 0;
    LcdObserver lcd;

    explicit SimHarness(const char* vcd_path) {
        Verilated::traceEverOn(true);
        top = new Vmaze_32x32_top;
        tfp = new VerilatedVcdC;
        top->trace(tfp, 99);
        tfp->open(vcd_path);

        top->clk = 0;
        top->rst_n = 1;
        top->sw_row_inv = 0;
        top->btn_up = 0;
        top->btn_down = 0;
        top->btn_left = 0;
        top->btn_right = 0;
        top->btn_action = 0;
        top->eval();
    }

    ~SimHarness() {
        if (tfp) {
            tfp->close();
            delete tfp;
        }
        if (top) {
            top->final();
            delete top;
        }
    }

    void tick() {
        top->clk = 0;
        top->eval();
        tfp->dump(sim_time++);
        top->clk = 1;
        top->eval();
        lcd.sample(top->lcd_rs, top->lcd_rw, top->lcd_e, top->lcd_db);
        tfp->dump(sim_time++);
    }

    void step_cycles(int n) {
        for (int i = 0; i < n; ++i) tick();
    }

    void reset() {
        clear_buttons();
        top->sw_row_inv = 0;
        top->rst_n = 0;
        step_cycles(4);
        top->rst_n = 1;
        step_cycles(LCD_REFRESH_CYCLES);
    }

    void clear_buttons() {
        top->btn_up = 0;
        top->btn_down = 0;
        top->btn_left = 0;
        top->btn_right = 0;
        top->btn_action = 0;
    }

    void press_dir(int dx, int dy) {
        clear_buttons();
        if (dy < 0) top->btn_up = 1;
        else if (dy > 0) top->btn_down = 1;
        else if (dx < 0) top->btn_left = 1;
        else if (dx > 0) top->btn_right = 1;
        step_cycles(DB_WAIT_CYCLES);
        clear_buttons();
        step_cycles(DB_WAIT_CYCLES);
    }

    void press_action() {
        clear_buttons();
        top->btn_action = 1;
        step_cycles(DB_WAIT_CYCLES);
        clear_buttons();
        step_cycles(DB_WAIT_CYCLES);
    }

    void wait_lcd() {
        step_cycles(LCD_REFRESH_CYCLES);
    }

    const Vmaze_32x32_top___024root* r() const { return top->rootp; }
};

void check(bool cond, const std::string& msg) {
    if (!cond) {
        throw std::runtime_error(msg);
    }
}

std::vector<std::pair<int, int>> find_maze_path(
    const Vmaze_32x32_top___024root* r,
    std::pair<int, int> src,
    std::pair<int, int> dst,
    const std::set<std::pair<int, int>>& blocked = {},
    const std::set<std::pair<int, int>>& extra_open = {}
) {
    auto is_wall = [&](int x, int y) -> bool {
        if (extra_open.count({x, y})) return false;
        if (blocked.count({x, y})) return true;
        return ((r->maze_32x32_top__DOT__maze[y] >> (31 - x)) & 1) != 0;
    };

    std::array<std::array<bool, 32>, 32> vis{};
    std::array<std::array<std::pair<int, int>, 32>, 32> parent{};
    std::queue<std::pair<int, int>> q;
    vis[src.second][src.first] = true;
    parent[src.second][src.first] = {-1, -1};
    q.push(src);

    const int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    bool found = false;
    while (!q.empty()) {
        auto [x, y] = q.front();
        q.pop();
        if (x == dst.first && y == dst.second) {
            found = true;
            break;
        }
        for (const auto& d : dirs) {
            int nx = x + d[0];
            int ny = y + d[1];
            if (nx >= 0 && nx < 32 && ny >= 0 && ny < 32 && !vis[ny][nx] && !is_wall(nx, ny)) {
                vis[ny][nx] = true;
                parent[ny][nx] = {x, y};
                q.push({nx, ny});
            }
        }
    }
    check(found, "Path not found in 32x32 maze BFS");

    std::vector<std::pair<int, int>> path;
    std::pair<int, int> cur = dst;
    while (cur.first != -1) {
        path.push_back(cur);
        cur = parent[cur.second][cur.first];
    }
    std::reverse(path.begin(), path.end());
    return path;
}

std::vector<std::pair<int, int>> find_boss_room_path(
    std::pair<int, int> src,
    std::pair<int, int> dst,
    const std::set<std::pair<int, int>>& blocked = {}
) {
    auto is_obs = [&](int x, int y) -> bool {
        if (blocked.count({x, y})) return true;
        return (x == 3 && y == 3) || (x == 12 && y == 3) ||
               (x == 3 && y == 12) || (x == 12 && y == 12);
    };
    std::array<std::array<bool, 16>, 16> vis{};
    std::array<std::array<std::pair<int, int>, 16>, 16> parent{};
    std::queue<std::pair<int, int>> q;
    vis[src.second][src.first] = true;
    parent[src.second][src.first] = {-1, -1};
    q.push(src);

    const int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    bool found = false;
    while (!q.empty()) {
        auto [x, y] = q.front();
        q.pop();
        if (x == dst.first && y == dst.second) {
            found = true;
            break;
        }
        for (const auto& d : dirs) {
            int nx = x + d[0];
            int ny = y + d[1];
            if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && !vis[ny][nx] && !is_obs(nx, ny)) {
                vis[ny][nx] = true;
                parent[ny][nx] = {x, y};
                q.push({nx, ny});
            }
        }
    }
    check(found, "Path not found in 16x16 Boss Room BFS");

    std::vector<std::pair<int, int>> path;
    std::pair<int, int> cur = dst;
    while (cur.first != -1) {
        path.push_back(cur);
        cur = parent[cur.second][cur.first];
    }
    std::reverse(path.begin(), path.end());
    return path;
}

void walk_path(SimHarness& sim, const std::vector<std::pair<int, int>>& path) {
    for (size_t i = 1; i < path.size(); ++i) {
        int dx = path[i].first - path[i - 1].first;
        int dy = path[i].second - path[i - 1].second;
        sim.press_dir(dx, dy);
    }
}

void test_reset_and_seg_boss(SimHarness& sim) {
    sim.reset();
    const auto* r = sim.r();
    check(r->maze_32x32_top__DOT__px == 1 && r->maze_32x32_top__DOT__py == 1,
          "Reset must place player at (1,1)");
    check(r->maze_32x32_top__DOT__player_hp == 3, "Initial HP must be 3");
    check(r->maze_32x32_top__DOT__boss_hp == 5, "Initial Boss HP must be 5");
    check(sim.top->seg_boss == SEG_LUT[5], "7-seg Boss HP must show 5 on reset");
    check(sim.top->led_win == 1, "D1 led_win must be OFF on reset");
    check(sim.lcd.initialized, "LCD must initialize");
    check(sim.lcd.line1 == "HP:3 K:0 A:1 000", "LCD Line 1 mismatch: '" + sim.lcd.line1 + "'");
    check(sim.lcd.line2 == "EXPLORE THE MAZE", "LCD Line 2 mismatch: '" + sim.lcd.line2 + "'");

    bool saw_low = false, saw_high = false;
    for (int i = 0; i < 2048; ++i) {
        sim.tick();
        if (sim.top->led_alive == 0) saw_low = true;
        if (sim.top->led_alive == 1) saw_high = true;
    }
    check(saw_low && saw_high, "D0 led_alive must toggle");
    std::cout << "[PASS] Test 1: Reset, Heartbeat, 7-Seg Boss HP=5 & LCD Init\n";
}

void test_secret_room1_and_proximity_radar(SimHarness& sim) {
    sim.reset();
    const auto* r = sim.r();

    // Walk to (9,7), right outside Secret Room 1 RIGHT opening (8,7)
    walk_path(sim, find_maze_path(r, {1, 1}, {9, 7}));
    while (r->maze_32x32_top__DOT__msg_timer > 0) {
        sim.step_cycles(GAME_TICK_CYCLES);
    }
    sim.wait_lcd();
    check(sim.lcd.line2 == "NEAR: GRD+SWORD " || sim.lcd.line2 == "NEAR: HOLY SWORD",
          "LCD Line 2 must report nearby Holy Sword / Guard: '" + sim.lcd.line2 + "'");

    // Break secret passage (8,7) by facing LEFT and pressing btn_action
    sim.press_dir(-1, 0);
    check(r->maze_32x32_top__DOT__px == 9, "Secret wall (8,7) must block before breaking");
    sim.press_action();
    sim.wait_lcd();
    check(r->maze_32x32_top__DOT__sec1_open == 1, "btn_action must open Secret Room 1 passage");
    check(sim.lcd.line2 == "SECRET FOUND!   ", "LCD Line 2 must announce SECRET FOUND!");

    // Collect Holy Sword at (6,8)
    walk_path(sim, find_maze_path(r, {9, 7}, {6, 8}, {}, {{8, 7}}));
    sim.wait_lcd();
    check(r->maze_32x32_top__DOT__has_sword == 1, "Must collect Holy Sword at (6,8)");
    check(sim.lcd.line1.find("A:2") != std::string::npos, "LCD Line 1 must show A:2");
    check(sim.lcd.line2 == "GOT HOLY SWORD! ", "LCD Line 2 must show GOT HOLY SWORD!");
    std::cout << "[PASS] Test 2: 4x4 Secret Room 1 (Opens Right), Proximity Radar & Holy Sword\n";
}

void test_accelerating_guards_and_combat(SimHarness& sim) {
    sim.reset();
    const auto* r = sim.r();

    auto step_one_fast_tick = [&]() {
        int guard_cyc = 0;
        while (!r->maze_32x32_top__DOT__fast_tick && guard_cyc++ < FAST_TICK_CYCLES + 10) {
            sim.tick();
        }
        check(r->maze_32x32_top__DOT__fast_tick == 1, "fast_tick did not assert");
        sim.tick();
    };

    // Player at (1,1): Guard 1 at (7,21) is far -> moves only every 2 fast_ticks
    check(r->maze_32x32_top__DOT__g1_near == 0, "Guard 1 must be far at start");
    int g1_before = r->maze_32x32_top__DOT__g1_x;
    step_one_fast_tick();
    int g1_after_1 = r->maze_32x32_top__DOT__g1_x;
    step_one_fast_tick();
    int g1_after_2 = r->maze_32x32_top__DOT__g1_x;
    int far_moves = (g1_after_1 != g1_before ? 1 : 0) + (g1_after_2 != g1_after_1 ? 1 : 0);
    check(far_moves == 1, "Far guard must move at 1x speed (1 move per 2 fast_ticks)");

    // Walk near vertical Guard 0 at x=9, y=3..11 and confirm g0_near == 1 -> moves every fast_tick (2x speed)
    walk_path(sim, find_maze_path(r, {1, 1}, {9, 11}));
    while (r->maze_32x32_top__DOT__g0_near == 0 && r->maze_32x32_top__DOT__py > 3) {
        sim.press_dir(0, -1);
    }
    check(r->maze_32x32_top__DOT__g0_near == 1, "Guard 0 must detect player within 5 tiles");
    int g0_a = r->maze_32x32_top__DOT__g0_y;
    step_one_fast_tick();
    int g0_b = r->maze_32x32_top__DOT__g0_y;
    step_one_fast_tick();
    int g0_c = r->maze_32x32_top__DOT__g0_y;
    check(g0_b != g0_a && g0_c != g0_b, "Near guard must accelerate to 2x speed (move every fast_tick)");

    // Defeat vertical Guard 0 with sword
    int safety = 0;
    while (r->maze_32x32_top__DOT__g0_hp > 0 && safety++ < 30) {
        if (r->maze_32x32_top__DOT__py < r->maze_32x32_top__DOT__g0_y) sim.press_dir(0, 1);
        else if (r->maze_32x32_top__DOT__py > r->maze_32x32_top__DOT__g0_y) sim.press_dir(0, -1);
        sim.press_action();
    }
    check(r->maze_32x32_top__DOT__g0_hp == 0, "Player must defeat Guard 0");
    std::cout << "[PASS] Test 3: Guard Proximity Acceleration (1x -> 2x) & Combat\n";
}

void test_secret_room2_uncapped_hp_potion(SimHarness& sim) {
    sim.reset();
    const auto* r = sim.r();

    check(r->maze_32x32_top__DOT__player_hp == 3, "Player starts at full 3 HP");

    // Walk to (9,2), wait cycle-accurate for Guard 0 at (9,3), defeat it cleanly with 2 slashes
    walk_path(sim, find_maze_path(r, {1, 1}, {9, 2}));
    int wait_g0 = 0;
    while (r->maze_32x32_top__DOT__g0_y != 3 && wait_g0++ < 20000) {
        sim.tick();
    }
    check(r->maze_32x32_top__DOT__g0_y == 3, "Guard 0 must reach y=3");
    // Ensure Guard 0 just arrived at y=3 (or wait until it's at y=3 with full tick window):
    sim.press_action();
    if (r->maze_32x32_top__DOT__g0_hp > 0) sim.press_action();
    check(r->maze_32x32_top__DOT__g0_hp == 0, "Guard 0 must be defeated cleanly at (9,3)");
    walk_path(sim, find_maze_path(r, {9, 2}, {1, 21}));
    int wait_g1 = 0;
    while (r->maze_32x32_top__DOT__g1_x != 11 && wait_g1++ < 60) {
        sim.step_cycles(FAST_TICK_CYCLES);
    }
    check(r->maze_32x32_top__DOT__player_hp == 3,
          "Player HP should still be 3 at (1,21) (got " + std::to_string(r->maze_32x32_top__DOT__player_hp) + ")");

    // Walk to (7,21) below Secret Room 2 DOWN opening (7,20)
    walk_path(sim, find_maze_path(r, {1, 21}, {7, 21}));
    sim.wait_lcd();
    check(sim.lcd.line2 == "NEAR: GRD+POTION" || sim.lcd.line2 == "NEAR: HP POTION ",
          "LCD Line 2 must report nearby HP Potion / Guard: '" + sim.lcd.line2 + "'");

    // Face UP toward (7,20), break it, and pick up Potion at (8,18) while still at 3 HP -> 5 HP!
    sim.press_dir(0, -1);
    sim.press_action();
    check(r->maze_32x32_top__DOT__sec2_open == 1, "Secret Room 2 passage must open");

    walk_path(sim, find_maze_path(r, {7, 21}, {8, 18}, {}, {{7, 20}}));
    sim.wait_lcd();
    check(r->maze_32x32_top__DOT__potion_taken == 1, "Must collect HP Potion at (8,18)");
    check(r->maze_32x32_top__DOT__player_hp == 5,
          "Potion must boost full 3 HP to 5 HP (got hp=" + std::to_string(r->maze_32x32_top__DOT__player_hp) + ")");
    check(sim.lcd.line1.find("HP:5") != std::string::npos,
          "LCD Line 1 must display HP:5: '" + sim.lcd.line1 + "'");
    std::cout << "[PASS] Test 4: 4x4 Secret Room 2 (Opens Down) & Uncapped HP Potion (3 -> 5 HP)\n";
}

void test_boss_room_retreat_and_concentric_ring(SimHarness& sim) {
    sim.reset();
    const auto* r = sim.r();

    // Try opening Boss Door (28,29) WITHOUT Boss Key -> must stay locked and show NEED BOSS KEY!
    walk_path(sim, find_maze_path(r, {1, 1}, {27, 29}, {{28, 29}}));
    while (r->maze_32x32_top__DOT__msg_timer > 0) {
        sim.step_cycles(GAME_TICK_CYCLES);
    }
    sim.wait_lcd();
    check(sim.lcd.line2 == "NEAR: BOSS ROOM ",
          "LCD Line 2 must report NEAR: BOSS ROOM: '" + sim.lcd.line2 + "'");

    sim.press_dir(1, 0); // bump Boss Door without key
    sim.wait_lcd();
    check(r->maze_32x32_top__DOT__boss_door_open == 0 && r->maze_32x32_top__DOT__px == 27,
          "Boss Door must remain locked without Boss Key");
    check(sim.lcd.line2 == "NEED BOSS KEY!  ",
          "Bumping Boss Door without key must display NEED BOSS KEY!: '" + sim.lcd.line2 + "'");

    // Pick up Boss Key at (29,5)
    walk_path(sim, find_maze_path(r, {27, 29}, {29, 5}, {{28, 29}}));
    check(r->maze_32x32_top__DOT__has_key == 1, "Must pick up Boss Key at (29,5)");

    // Unlock Boss Door (28,29) and enter Boss Room portal (30,30)
    walk_path(sim, find_maze_path(r, {29, 5}, {30, 30}));
    check(r->maze_32x32_top__DOT__boss_door_open == 1, "Boss Door must open");
    check(r->maze_32x32_top__DOT__in_boss_room == 1, "Must enter 16x16 Boss Room");
    check(r->maze_32x32_top__DOT__px == 1 && r->maze_32x32_top__DOT__py == 1,
          "Entering Boss Room spawns at (1,1)");

    // Strike Boss once (5 -> 4 HP) dynamically tracking boss_x/boss_y, then test retreat via (0,0)
    int hit_loop = 0;
    while (r->maze_32x32_top__DOT__boss_hp == 5 && hit_loop++ < 40) {
        int bx = r->maze_32x32_top__DOT__boss_x;
        int by = r->maze_32x32_top__DOT__boss_y;
        int px = r->maze_32x32_top__DOT__px;
        int py = r->maze_32x32_top__DOT__py;
        if (px == bx - 1 && py >= by && py <= by + 1) {
            if (r->maze_32x32_top__DOT__facing != 3) sim.press_dir(1, 0);
            sim.press_action();
        } else {
            auto p = find_boss_room_path({px, py}, {bx - 1, by},
                {{bx, by}, {bx + 1, by}, {bx, by + 1}, {bx + 1, by + 1}});
            if (p.size() > 1) sim.press_dir(p[1].first - p[0].first, p[1].second - p[0].second);
        }
    }
    check(r->maze_32x32_top__DOT__boss_hp == 4, "Boss HP must decrease from 5 to 4");
    check(sim.top->seg_boss == SEG_LUT[4], "7-seg Boss HP must update to 4");

    // Retreat via (0,0)
    int bx = r->maze_32x32_top__DOT__boss_x;
    int by = r->maze_32x32_top__DOT__boss_y;
    walk_path(sim, find_boss_room_path(
        {r->maze_32x32_top__DOT__px, r->maze_32x32_top__DOT__py}, {0, 0},
        {{bx, by}, {bx + 1, by}, {bx, by + 1}, {bx + 1, by + 1}}));
    check(r->maze_32x32_top__DOT__in_boss_room == 0, "Stepping on (0,0) returns to Main Maze");
    check(r->maze_32x32_top__DOT__px == 29 && r->maze_32x32_top__DOT__py == 29,
          "Retreat places player at (29,29)");
    check(r->maze_32x32_top__DOT__boss_hp == 4, "Boss HP must remain 4 after retreating");

    // Re-enter via (30,30) and verify 3-digit step counter & standard LCD Line 1 format
    walk_path(sim, find_maze_path(r, {29, 29}, {30, 30}));
    check(r->maze_32x32_top__DOT__in_boss_room == 1, "Must re-enter 16x16 Boss Room");
    while ((r->maze_32x32_top__DOT__step_hundreds * 100 +
            r->maze_32x32_top__DOT__step_tens * 10 +
            r->maze_32x32_top__DOT__step_ones) < 102) {
        sim.press_dir(1, 0);
        sim.press_dir(-1, 0);
    }
    sim.wait_lcd();
    int steps = r->maze_32x32_top__DOT__step_hundreds * 100 +
                r->maze_32x32_top__DOT__step_tens * 10 +
                r->maze_32x32_top__DOT__step_ones;
    check(steps >= 100, "3-digit BCD step counter must handle > 99 steps");
    check(sim.lcd.line1.find("BOSS:") == std::string::npos &&
          sim.lcd.line1.find("A:1") != std::string::npos &&
          sim.lcd.line1.find(std::to_string(steps)) != std::string::npos,
          "LCD Line 1 must keep standard format & 3-digit steps inside Boss Room: '" + sim.lcd.line1 + "'");

    bool saw_cross_warn = false, saw_cross_fire = false;
    bool saw_ring_warn = false;
    std::set<int> ring_radii;
    for (int i = 0; i < 16; ++i) {
        sim.step_cycles(GAME_TICK_CYCLES);
        if (r->maze_32x32_top__DOT__boss_cross_warn) saw_cross_warn = true;
        if (r->maze_32x32_top__DOT__boss_cross_fire) saw_cross_fire = true;
        if (r->maze_32x32_top__DOT__boss_ring_warn) saw_ring_warn = true;
        if (r->maze_32x32_top__DOT__boss_ring_fire) ring_radii.insert(r->maze_32x32_top__DOT__ring_r);
    }
    check(saw_cross_warn && saw_cross_fire, "Boss must execute Cross Shockwave attack");
    check(saw_ring_warn && ring_radii.count(2) && ring_radii.count(3) && ring_radii.count(4) && ring_radii.count(5),
          "Boss must execute expanding Concentric Ring Shockwave (r=2,3,4,5)");
    std::cout << "[PASS] Test 5: NEED BOSS KEY Prompt, Boss Room Retreat & Concentric Ring\n";
}

void test_boss_defeat_victory_and_gameover(SimHarness& sim) {
    sim.reset();
    const auto* r = sim.r();

    // Get Holy Sword (6,8) + Boss Key (29,5) + Enter Boss Room (30,30)
    walk_path(sim, find_maze_path(r, {1, 1}, {9, 7}));
    sim.press_dir(-1, 0);
    sim.press_action();
    walk_path(sim, find_maze_path(r, {9, 7}, {6, 8}, {}, {{8, 7}}));
    walk_path(sim, find_maze_path(r, {6, 8}, {29, 5}, {{28, 29}}, {{8, 7}}));
    walk_path(sim, find_maze_path(r, {29, 5}, {30, 30}, {}, {{8, 7}}));
    check(r->maze_32x32_top__DOT__in_boss_room == 1, "Must enter Boss Room");

    // Fight Boss to 0 HP
    int loop = 0;
    while (r->maze_32x32_top__DOT__boss_hp > 0 && loop++ < 80) {
        int bx = r->maze_32x32_top__DOT__boss_x;
        int by = r->maze_32x32_top__DOT__boss_y;
        int px = r->maze_32x32_top__DOT__px;
        int py = r->maze_32x32_top__DOT__py;

        if (px == bx - 1 && py >= by && py <= by + 1) {
            if (r->maze_32x32_top__DOT__facing != 3) sim.press_dir(1, 0);
            sim.press_action();
        } else {
            std::set<std::pair<int, int>> boss_body = {
                {bx, by}, {bx + 1, by}, {bx, by + 1}, {bx + 1, by + 1}
            };
            auto p = find_boss_room_path({px, py}, {bx - 1, by}, boss_body);
            if (p.size() > 1) {
                sim.press_dir(p[1].first - p[0].first, p[1].second - p[0].second);
            }
        }
    }
    sim.wait_lcd();
    check(r->maze_32x32_top__DOT__boss_hp == 0, "Boss HP must reach 0");
    check(sim.top->seg_boss == SEG_LUT[0], "7-seg Boss HP must show 0 after Boss defeat");
    check(sim.lcd.line2 == "BOSS DEFEATED!  ", "LCD must show BOSS DEFEATED!");

    // Walk to bottom-right Boss Room Victory Exit (15,15)
    walk_path(sim, find_boss_room_path(
        {r->maze_32x32_top__DOT__px, r->maze_32x32_top__DOT__py}, {15, 15}));
    sim.wait_lcd();
    check(r->maze_32x32_top__DOT__game_won == 1, "Reaching (15,15) after Boss defeat must win");
    check(sim.top->led_win == 0, "D1 led_win must light up (Active-Low = 0)");
    check(sim.lcd.line2 == "VICTORY! YOU WIN", "LCD must show VICTORY! YOU WIN");

    // Verify Game Over on 3 hits from vertical Guard 0 at x=9, y=3..11
    sim.reset();
    walk_path(sim, find_maze_path(r, {1, 1}, {9, 3}));
    int safety = 0;
    while (r->maze_32x32_top__DOT__game_over == 0 && safety++ < 60) {
        if (r->maze_32x32_top__DOT__py < r->maze_32x32_top__DOT__g0_y) sim.press_dir(0, 1);
        else if (r->maze_32x32_top__DOT__py > r->maze_32x32_top__DOT__g0_y) sim.press_dir(0, -1);
        else sim.step_cycles(GAME_TICK_CYCLES);
    }
    sim.wait_lcd();
    check(r->maze_32x32_top__DOT__player_hp == 0 && r->maze_32x32_top__DOT__game_over == 1,
          "3 hits must trigger game_over");
    check(sim.lcd.line2 == "GAME OVER - RST ", "LCD must show GAME OVER - RST");

    std::cout << "[PASS] Test 6: 5-HP Boss Defeat, (15,15) Victory & Game Over\n";
}

} // namespace

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);

    try {
        SimHarness sim("build/maze_test.vcd");
        test_reset_and_seg_boss(sim);
        test_secret_room1_and_proximity_radar(sim);
        test_accelerating_guards_and_combat(sim);
        test_secret_room2_uncapped_hp_potion(sim);
        test_boss_room_retreat_and_concentric_ring(sim);
        test_boss_defeat_victory_and_gameover(sim);
        std::cout << "ALL 6 VERIFICATION SUITES PASSED (VCD: build/maze_test.vcd)\n";
    } catch (const std::exception& ex) {
        std::cerr << "[FAIL] " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
