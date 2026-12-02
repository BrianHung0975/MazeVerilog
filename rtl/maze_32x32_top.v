module maze_32x32_top #(
    parameter integer SIM_SHIFT = 0
)(
    input  wire        clk,        // PIN_28 (12MHz from VeriInstrument)
    input  wire        rst_n,      // PIN_132 (Onboard BT0, Active-Low)
    input  wire        sw_row_inv, // PIN_134 (Onboard SW0: invert Matrix Row polarity)
    input  wire        btn_up,     // Virtual Push Button (Active-High)
    input  wire        btn_down,   // Virtual Push Button (Active-High)
    input  wire        btn_left,   // Virtual Push Button (Active-High)
    input  wire        btn_right,  // Virtual Push Button (Active-High)
    input  wire        btn_action, // Virtual Action Button (Attack / Break Secret Wall)
    output wire        led_alive,  // PIN_122 (Onboard D0 heartbeat, Active-Low)
    output wire        led_win,    // PIN_123 (Onboard D1: lights up when reaching goal, Active-Low)
    output wire [15:0] mat_row,    // Matrix LED 16x16 Row[15:0]
    output reg  [15:0] mat_col,    // Matrix LED 16x16 Col[15:0]
    output reg  [6:0]  seg_boss,   // Static 7-Seg Boss HP {g,f,e,d,c,b,a} Active-High
    output wire        lcd_rs,     // 16x2 Character LCD Register Select
    output wire        lcd_rw,     // 16x2 Character LCD Read/Write (tied 0)
    output wire        lcd_e,      // 16x2 Character LCD Enable
    output wire [7:0]  lcd_db      // 16x2 Character LCD 8-bit Data Bus
);

    // =========================================================================
    // 0. Simulation / Hardware Timing Parameters
    // =========================================================================
    localparam [17:0] DB_MAX         = (240000 >> SIM_SHIFT);
    localparam [21:0] FAST_TICK_MAX  = (3000000 >> SIM_SHIFT); // ~0.25s fast guard tick at 12MHz
    localparam [20:0] SLASH_MAX      = (1800000 >> SIM_SHIFT); // ~0.15s sword slash flash
    localparam integer SCAN_LSB       = 12 - SIM_SHIFT;
    localparam integer BLINK_MED_BIT  = 21 - SIM_SHIFT;
    localparam integer BLINK_FAST_BIT = 20 - SIM_SHIFT;
    localparam integer BLINK_SLOW_BIT = 22 - SIM_SHIFT;
    localparam integer BLINK_INV_BIT  = 19 - SIM_SHIFT;

    // =========================================================================
    // 1. Clock Dividers, Blink Generators & Synchronized Game Ticks
    // =========================================================================
    reg [23:0] cnt;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            cnt <= 24'd0;
        else
            cnt <= cnt + 24'd1;
    end

    assign led_alive = cnt[BLINK_SLOW_BIT]; // ~1.4 Hz heartbeat on D0
    wire blink_fast  = cnt[BLINK_FAST_BIT]; // ~5.7 Hz
    wire blink_med   = cnt[BLINK_MED_BIT];  // ~2.8 Hz
    wire blink_slow  = cnt[BLINK_SLOW_BIT]; // ~1.4 Hz
    wire blink_rapid = cnt[BLINK_INV_BIT];  // ~11.4 Hz

    reg [21:0] fast_cnt;
    reg        tick_half;
    wire fast_tick /* verilator public_flat_rd */;
    wire game_tick /* verilator public_flat_rd */;
    assign fast_tick = (fast_cnt == FAST_TICK_MAX);
    assign game_tick = fast_tick && tick_half;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            fast_cnt  <= 22'd0;
            tick_half <= 1'b0;
        end else if (fast_tick) begin
            fast_cnt  <= 22'd0;
            tick_half <= ~tick_half;
        end else begin
            fast_cnt <= fast_cnt + 22'd1;
        end
    end

    // =========================================================================
    // 2. 32x32 Main Maze ROM (0: Path, 1: Wall, x=0..31 from left to right)
    // =========================================================================
    /* verilator lint_off ASCRANGE */
    reg [0:31] maze [0:31] /* verilator public_flat_rd */;
    /* verilator lint_on ASCRANGE */
    initial begin
        //        01234567890123456789012345678901
        maze[ 0] = 32'b11111111111111111111111111111111;
        maze[ 1] = 32'b10100010001000100000000000000011; // Start (1,1)
        maze[ 2] = 32'b10101010101010101110111011111011;
        maze[ 3] = 32'b10101010101010001000100010001011;
        maze[ 4] = 32'b10101010101011111011111110101111;
        maze[ 5] = 32'b10001000101000000000000000000011; // Guard2 y=5, Boss Key (29,5)
        maze[ 6] = 32'b11111111101111111010101111111011; // SR1 4x4 box (5..8, 6..9)
        maze[ 7] = 32'b10001100101000001010100010100011; // Secret Wall 1 (8,7) opens RIGHT to x=9
        maze[ 8] = 32'b10111100101011101010111010101011; // Holy Sword at (6,8)
        maze[ 9] = 32'b10001111100010101010001000101011; // Guard0 vertical along x=9, y=3..11
        maze[10] = 32'b11101111101110101011101110101011;
        maze[11] = 32'b10000000001000101010001000101011;
        maze[12] = 32'b10111111111010101110111011101011;
        maze[13] = 32'b10000010001010100010100010101011;
        maze[14] = 32'b10111010101010111010101110101111;
        maze[15] = 32'b10101000100010000010101000100011;
        maze[16] = 32'b10101111111111111110101010111011;
        maze[17] = 32'b10100011111000000000001010001011; // SR2 4x4 box (6..9, 17..20)
        maze[18] = 32'b10101010011011111111111011101011; // HP Potion at (8,18)
        maze[19] = 32'b10100010011000100000000010001011;
        maze[20] = 32'b10111011111110101011111110111011; // Secret Wall 2 (7,20) opens DOWN to y=21
        maze[21] = 32'b10000000000010001010001000000011; // Guard1 horizontal along y=21, x=3..11
        maze[22] = 32'b11101010101011111110101011111111;
        maze[23] = 32'b10001000101000000000101000000011;
        maze[24] = 32'b10111111101111111111101011111011;
        maze[25] = 32'b10100000001000000000101010100011;
        maze[26] = 32'b10101011111010111110101010101011;
        maze[27] = 32'b10001010001010100000101000100011;
        maze[28] = 32'b11101010111010101011101111101111; // Boss Room corner walls
        maze[29] = 32'b10000010000010001000000000000001; // Boss Door at (28,29)
        maze[30] = 32'b11111111111111111111111111111001; // Boss Entrance at (30,30)
        maze[31] = 32'b11111111111111111111111111111111;
    end

    // Main Maze Entity Coordinates
    localparam [4:0]
        SEC1_X   = 5'd8,  SEC1_Y   = 5'd7,  // Opens RIGHT to (9,7)
        SWORD_X  = 5'd6,  SWORD_Y  = 5'd8,
        SEC2_X   = 5'd7,  SEC2_Y   = 5'd20, // Opens DOWN to (7,21)
        POTION_X = 5'd8,  POTION_Y = 5'd18,
        KEY_X    = 5'd29, KEY_Y    = 5'd5,
        DOOR_X   = 5'd28, DOOR_Y   = 5'd29,
        PORTAL_X = 5'd30, PORTAL_Y = 5'd30;

    // 16x16 Boss Room Entity Coordinates
    localparam [4:0]
        B_RET_X  = 5'd0,  B_RET_Y  = 5'd0,
        B_GOAL_X = 5'd15, B_GOAL_Y = 5'd15;

    // =========================================================================
    // 3. Button Debounce & Single-Step Edge Detection (~20ms sample interval)
    // =========================================================================
    reg [17:0] db_cnt;
    wire db_tick /* verilator public_flat_rd */;
    assign db_tick = (db_cnt == DB_MAX);

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            db_cnt <= 18'd0;
        else if (db_tick)
            db_cnt <= 18'd0;
        else
            db_cnt <= db_cnt + 18'd1;
    end

    reg [4:0] btn_sync, btn_prev;
    wire [4:0] btn_raw   = {btn_action, btn_up, btn_down, btn_left, btn_right};
    wire [4:0] btn_pulse = btn_sync & ~btn_prev;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            btn_sync <= 5'd0;
            btn_prev <= 5'd0;
        end else begin
            btn_prev <= btn_sync;
            if (db_tick)
                btn_sync <= btn_raw;
        end
    end

    // =========================================================================
    // 4. Dungeon & 16x16 Boss Room State Machine
    // =========================================================================
    reg       in_boss_room /* verilator public_flat_rd */;
    reg [4:0] px /* verilator public_flat_rd */;
    reg [4:0] py /* verilator public_flat_rd */;
    reg [1:0] facing /* verilator public_flat_rd */;     // 0:U, 1:D, 2:L, 3:R
    reg [3:0] player_hp /* verilator public_flat_rd */;  // Starts 3, uncapped potion -> 5
    reg [1:0] invuln_cnt /* verilator public_flat_rd */;
    reg [3:0] step_hundreds /* verilator public_flat_rd */;
    reg [3:0] step_tens /* verilator public_flat_rd */;
    reg [3:0] step_ones /* verilator public_flat_rd */;

    reg       key_taken /* verilator public_flat_rd */;
    reg       has_key /* verilator public_flat_rd */;
    reg       boss_door_open /* verilator public_flat_rd */;
    reg       sec1_open /* verilator public_flat_rd */;
    reg       sec2_open /* verilator public_flat_rd */;
    reg       has_sword /* verilator public_flat_rd */;
    reg       potion_taken /* verilator public_flat_rd */;

    // 3 Accelerating Patrol Guards (2 HP each)
    reg [4:0] g0_y /* verilator public_flat_rd */; // Vertical guard at x=9, y=3..11
    reg       g0_dir;
    reg [1:0] g0_hp /* verilator public_flat_rd */;

    reg [4:0] g1_x /* verilator public_flat_rd */; // Horizontal guard at y=21, x=3..11
    reg       g1_dir;
    reg [1:0] g1_hp /* verilator public_flat_rd */;

    reg [4:0] g2_x /* verilator public_flat_rd */; // Horizontal guard at y=5, x=19..27
    reg       g2_dir;
    reg [1:0] g2_hp /* verilator public_flat_rd */;

    // 2x2 Boss in 16x16 Boss Room (5 HP, Cross + Concentric Ring Attacks)
    reg [4:0] boss_x /* verilator public_flat_rd */;
    reg [4:0] boss_y /* verilator public_flat_rd */;
    reg [2:0] boss_hp /* verilator public_flat_rd */;
    reg [2:0] boss_phase /* verilator public_flat_rd */;
    reg       boss_atk_type /* verilator public_flat_rd */; // 0: Cross, 1: Concentric Ring
    reg       boss_dir;

    // Sword slash visual timer
    reg [20:0] slash_cnt;
    reg [4:0]  slash_vis_x, slash_vis_y;

    // Event LCD Message Timer
    localparam [3:0]
        MSG_NONE      = 4'd0,
        MSG_KEY       = 4'd1,
        MSG_DOOR      = 4'd2,
        MSG_SECRET    = 4'd3,
        MSG_SWORD     = 4'd4,
        MSG_POTION    = 4'd5,
        MSG_BOSS_DEAD = 4'd6,
        MSG_HIT       = 4'd7,
        MSG_GUARD_KO  = 4'd8,
        MSG_VICTORY   = 4'd9,
        MSG_GAMEOVER  = 4'd10,
        MSG_NEED_KEY  = 4'd11;

    reg [3:0] msg_code /* verilator public_flat_rd */;
    reg [2:0] msg_timer;

    wire game_won /* verilator public_flat_rd */;
    wire game_over /* verilator public_flat_rd */;
    assign game_won  = in_boss_room && (boss_hp == 3'd0) && (px == B_GOAL_X) && (py == B_GOAL_Y);
    assign game_over = (player_hp == 4'd0);
    assign led_win   = ~game_won;

    // Proximity checks (Manhattan distance <= 5 for guards/items, <= 6 for Boss Corner)
    wire [4:0] dx_g0 = (px >= 5'd9) ? (px - 5'd9) : (5'd9 - px);
    wire [4:0] dy_g0 = (py >= g0_y) ? (py - g0_y) : (g0_y - py);
    wire [4:0] dx_g1 = (px >= g1_x) ? (px - g1_x) : (g1_x - px);
    wire [4:0] dy_g1 = (py >= 5'd21) ? (py - 5'd21) : (5'd21 - py);
    wire [4:0] dx_g2 = (px >= g2_x) ? (px - g2_x) : (g2_x - px);
    wire [4:0] dy_g2 = (py >= 5'd5) ? (py - 5'd5) : (5'd5 - py);

    wire g0_near /* verilator public_flat_rd */;
    wire g1_near /* verilator public_flat_rd */;
    wire g2_near /* verilator public_flat_rd */;
    assign g0_near = !in_boss_room && (g0_hp > 2'd0) && (({1'b0, dx_g0} + {1'b0, dy_g0}) <= 6'd5);
    assign g1_near = !in_boss_room && (g1_hp > 2'd0) && (({1'b0, dx_g1} + {1'b0, dy_g1}) <= 6'd5);
    assign g2_near = !in_boss_room && (g2_hp > 2'd0) && (({1'b0, dx_g2} + {1'b0, dy_g2}) <= 6'd5);

    wire [4:0] dx_sw = (px >= SWORD_X) ? (px - SWORD_X) : (SWORD_X - px);
    wire [4:0] dy_sw = (py >= SWORD_Y) ? (py - SWORD_Y) : (SWORD_Y - py);
    wire [4:0] dx_pt = (px >= POTION_X) ? (px - POTION_X) : (POTION_X - px);
    wire [4:0] dy_pt = (py >= POTION_Y) ? (py - POTION_Y) : (POTION_Y - py);
    wire [4:0] dx_br = (px >= 5'd29) ? (px - 5'd29) : (5'd29 - px);
    wire [4:0] dy_br = (py >= 5'd29) ? (py - 5'd29) : (5'd29 - py);

    wire near_guard     = g0_near || g1_near || g2_near;
    wire near_sword     = !in_boss_room && !has_sword && (({1'b0, dx_sw} + {1'b0, dy_sw}) <= 6'd5);
    wire near_potion    = !in_boss_room && !potion_taken && (({1'b0, dx_pt} + {1'b0, dy_pt}) <= 6'd5);
    wire near_boss_room = !in_boss_room && (({1'b0, dx_br} + {1'b0, dy_br}) <= 6'd6);

    // Boss attack state wires
    wire boss_active     = in_boss_room && !game_won && !game_over && (boss_hp > 3'd0);
    wire boss_cross_warn /* verilator public_flat_rd */;
    wire boss_cross_fire /* verilator public_flat_rd */;
    wire boss_ring_warn  /* verilator public_flat_rd */;
    wire boss_ring_fire  /* verilator public_flat_rd */;
    wire [2:0] ring_r    /* verilator public_flat_rd */;

    assign boss_cross_warn = boss_active && !boss_atk_type && ((boss_phase == 3'd3) || (boss_phase == 3'd4));
    assign boss_cross_fire = boss_active && !boss_atk_type && (boss_phase == 3'd5);
    assign boss_ring_warn  = boss_active && boss_atk_type && (boss_phase == 3'd2);
    assign boss_ring_fire  = boss_active && boss_atk_type && (boss_phase >= 3'd3) && (boss_phase <= 3'd6);
    assign ring_r          = boss_ring_warn ? 3'd2 : (boss_ring_fire ? (boss_phase - 3'd1) : 3'd0);

    // Helper functions for Boss Room 4 obstacles & concentric ring geometry
    function is_boss_obs;
        input [4:0] x;
        input [4:0] y;
        begin
            is_boss_obs = ((x == 5'd3)  && (y == 5'd3))  ||
                          ((x == 5'd12) && (y == 5'd3))  ||
                          ((x == 5'd3)  && (y == 5'd12)) ||
                          ((x == 5'd12) && (y == 5'd12));
        end
    endfunction

    function is_in_ring;
        input [4:0] x;
        input [4:0] y;
        input [4:0] bx;
        input [4:0] by;
        input [2:0] r;
        reg [4:0] rx, ry, max_d;
        reg [5:0] sum_d, r2m1;
        begin
            rx = (x < bx) ? (bx - x) : ((x > (bx + 5'd1)) ? (x - (bx + 5'd1)) : 5'd0);
            ry = (y < by) ? (by - y) : ((y > (by + 5'd1)) ? (y - (by + 5'd1)) : 5'd0);
            max_d = (rx > ry) ? rx : ry;
            sum_d = {1'b0, rx} + {1'b0, ry};
            r2m1  = {3'd0, r} + {3'd0, r} - 6'd1;
            is_in_ring = (r > 3'd0) && (max_d == {2'd0, r}) && (sum_d <= r2m1);
        end
    endfunction

    // Next position & facing calculation
    reg [4:0] next_x, next_y;
    reg [1:0] next_facing;
    reg       move_req;
    reg       out_of_bounds;

    always @(*) begin
        next_x        = px;
        next_y        = py;
        next_facing   = facing;
        move_req      = 1'b0;
        out_of_bounds = 1'b0;
        if (!game_won && !game_over) begin
            if (btn_pulse[3]) begin          // UP
                next_facing = 2'd0;
                move_req    = 1'b1;
                if (py == 5'd0) out_of_bounds = 1'b1;
                else next_y = py - 5'd1;
            end else if (btn_pulse[2]) begin // DOWN
                next_facing = 2'd1;
                move_req    = 1'b1;
                if (in_boss_room ? (py >= 5'd15) : (py >= 5'd31)) out_of_bounds = 1'b1;
                else next_y = py + 5'd1;
            end else if (btn_pulse[1]) begin // LEFT
                next_facing = 2'd2;
                move_req    = 1'b1;
                if (px == 5'd0) out_of_bounds = 1'b1;
                else next_x = px - 5'd1;
            end else if (btn_pulse[0]) begin // RIGHT
                next_facing = 2'd3;
                move_req    = 1'b1;
                if (in_boss_room ? (px >= 5'd15) : (px >= 5'd31)) out_of_bounds = 1'b1;
                else next_x = px + 5'd1;
            end
        end
    end

    // Target tile in front of player for btn_action
    reg [4:0] slash_x, slash_y;
    always @(*) begin
        slash_x = px;
        slash_y = py;
        case (facing)
            2'd0: slash_y = (py > 5'd0) ? (py - 5'd1) : 5'd0;
            2'd1: slash_y = (in_boss_room ? (py < 5'd15) : (py < 5'd31)) ? (py + 5'd1) : py;
            2'd2: slash_x = (px > 5'd0) ? (px - 5'd1) : 5'd0;
            2'd3: slash_x = (in_boss_room ? (px < 5'd15) : (px < 5'd31)) ? (px + 5'd1) : px;
        endcase
    end

    // Walkability check
    wire next_is_sec1    = !in_boss_room && (next_x == SEC1_X) && (next_y == SEC1_Y);
    wire next_is_sec2    = !in_boss_room && (next_x == SEC2_X) && (next_y == SEC2_Y);
    wire next_is_door    = !in_boss_room && (next_x == DOOR_X) && (next_y == DOOR_Y);
    wire next_door_lock  = next_is_door && !boss_door_open && !has_key;
    wire next_is_boss    = in_boss_room && (boss_hp > 3'd0) &&
                           (next_x >= boss_x) && (next_x <= (boss_x + 5'd1)) &&
                           (next_y >= boss_y) && (next_y <= (boss_y + 5'd1));
    wire next_maze_wall  = next_is_sec1 ? !sec1_open :
                           (next_is_sec2 ? !sec2_open : maze[next_y][next_x]);
    wire next_boss_wall  = is_boss_obs(next_x, next_y) || next_is_boss;
    wire next_wall_eff   = out_of_bounds ||
                           (in_boss_room ? next_boss_wall : (next_maze_wall || next_door_lock));

    wire [2:0] sword_dmg = has_sword ? 3'd2 : 3'd1;
    wire [1:0] guard_dmg = has_sword ? 2'd2 : 2'd1;

    // Hazard contact checks
    wire hit_g0 = !in_boss_room && (g0_hp > 2'd0) && (px == 5'd9) && (py == g0_y);
    wire hit_g1 = !in_boss_room && (g1_hp > 2'd0) && (px == g1_x) && (py == 5'd21);
    wire hit_g2 = !in_boss_room && (g2_hp > 2'd0) && (px == g2_x) && (py == 5'd5);
    wire hit_boss_body = boss_active &&
                         (px >= boss_x) && (px <= (boss_x + 5'd1)) &&
                         (py >= boss_y) && (py <= (boss_y + 5'd1));
    wire hit_boss_cross = boss_cross_fire && !is_boss_obs(px, py) &&
                          ((px == boss_x) || (px == (boss_x + 5'd1)) ||
                           (py == boss_y) || (py == (boss_y + 5'd1)));
    wire hit_boss_ring = boss_ring_fire && !is_boss_obs(px, py) &&
                         is_in_ring(px, py, boss_x, boss_y, ring_r);
    wire hazard_hit = hit_g0 || hit_g1 || hit_g2 || hit_boss_body || hit_boss_cross || hit_boss_ring;

    wire act_pressed = btn_pulse[4] && !game_won && !game_over;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            in_boss_room   <= 1'b0;
            px             <= 5'd1;
            py             <= 5'd1;
            facing         <= 2'd3;
            player_hp      <= 4'd3;
            invuln_cnt     <= 2'd0;
            step_hundreds  <= 4'd0;
            step_tens      <= 4'd0;
            step_ones      <= 4'd0;
            key_taken      <= 1'b0;
            has_key        <= 1'b0;
            boss_door_open <= 1'b0;
            sec1_open      <= 1'b0;
            sec2_open      <= 1'b0;
            has_sword      <= 1'b0;
            potion_taken   <= 1'b0;
            g0_y           <= 5'd7;  g0_dir <= 1'b1; g0_hp <= 2'd2;
            g1_x           <= 5'd7;  g1_dir <= 1'b0; g1_hp <= 2'd2;
            g2_x           <= 5'd23; g2_dir <= 1'b1; g2_hp <= 2'd2;
            boss_x         <= 5'd7;  boss_y <= 5'd7;
            boss_hp        <= 3'd5;  boss_phase <= 3'd0;
            boss_atk_type  <= 1'b0;  boss_dir <= 1'b0;
            slash_cnt      <= 21'd0;
            slash_vis_x    <= 5'd1;
            slash_vis_y    <= 5'd1;
            msg_code       <= MSG_NONE;
            msg_timer      <= 3'd0;
        end else begin
            if (slash_cnt > 21'd0)
                slash_cnt <= slash_cnt - 21'd1;

            // --- Accelerating Patrol Guards (2x on fast_tick when player near) ---
            if (fast_tick && !game_won && !game_over) begin
                if (!in_boss_room) begin
                    if ((g0_hp > 2'd0) && (g0_near || tick_half)) begin
                        if (g0_dir) begin
                            if (g0_y >= 5'd11) begin g0_y <= 5'd10; g0_dir <= 1'b0; end
                            else g0_y <= g0_y + 5'd1;
                        end else begin
                            if (g0_y <= 5'd3) begin g0_y <= 5'd4; g0_dir <= 1'b1; end
                            else g0_y <= g0_y - 5'd1;
                        end
                    end

                    if ((g1_hp > 2'd0) && (g1_near || tick_half)) begin
                        if (g1_dir) begin
                            if (g1_x >= 5'd11) begin g1_x <= 5'd10; g1_dir <= 1'b0; end
                            else g1_x <= g1_x + 5'd1;
                        end else begin
                            if (g1_x <= 5'd3) begin g1_x <= 5'd4; g1_dir <= 1'b1; end
                            else g1_x <= g1_x - 5'd1;
                        end
                    end

                    if ((g2_hp > 2'd0) && (g2_near || tick_half)) begin
                        if (g2_dir) begin
                            if (g2_x >= 5'd27) begin g2_x <= 5'd26; g2_dir <= 1'b0; end
                            else g2_x <= g2_x + 5'd1;
                        end else begin
                            if (g2_x <= 5'd19) begin g2_x <= 5'd20; g2_dir <= 1'b1; end
                            else g2_x <= g2_x - 5'd1;
                        end
                    end
                end
            end

            // --- Boss AI, Invuln & Event Timer on game_tick ---
            if (game_tick && !game_won && !game_over) begin
                if (invuln_cnt > 2'd0)
                    invuln_cnt <= invuln_cnt - 2'd1;

                if (msg_timer > 3'd0)
                    msg_timer <= msg_timer - 3'd1;

                if (boss_active) begin
                    if (!boss_atk_type) begin
                        // Cross Shockwave Cycle (0..5)
                        if (boss_phase >= 3'd5) begin
                            boss_phase    <= 3'd0;
                            boss_atk_type <= 1'b1;
                        end else begin
                            boss_phase <= boss_phase + 3'd1;
                        end
                    end else begin
                        // Concentric Ring Shockwave Cycle (0..6)
                        if (boss_phase >= 3'd6) begin
                            boss_phase    <= 3'd0;
                            boss_atk_type <= 1'b0;
                        end else begin
                            boss_phase <= boss_phase + 3'd1;
                        end
                    end

                    // Boss patrol inside 5..9 during early phase
                    if ((!boss_atk_type && (boss_phase <= 3'd2)) ||
                        (boss_atk_type && (boss_phase <= 3'd1))) begin
                        if (boss_dir) begin
                            if (boss_x >= 5'd9) begin
                                boss_x   <= 5'd8;
                                boss_y   <= 5'd7;
                                boss_dir <= 1'b0;
                            end else begin
                                boss_x <= boss_x + 5'd1;
                                boss_y <= (boss_y == 5'd7) ? 5'd8 : 5'd7;
                            end
                        end else begin
                            if (boss_x <= 5'd5) begin
                                boss_x   <= 5'd6;
                                boss_y   <= 5'd8;
                                boss_dir <= 1'b1;
                            end else begin
                                boss_x <= boss_x - 5'd1;
                                boss_y <= (boss_y == 5'd7) ? 5'd8 : 5'd7;
                            end
                        end
                    end
                end
            end

            // --- Player Movement, Transitions & Pickups ---
            if (move_req) begin
                facing <= next_facing;
                if (!next_wall_eff) begin
                    // BCD step counter (000..999)
                    if (step_ones == 4'd9) begin
                        if (step_tens == 4'd9) begin
                            if (step_hundreds < 4'd9) begin
                                step_ones     <= 4'd0;
                                step_tens     <= 4'd0;
                                step_hundreds <= step_hundreds + 4'd1;
                            end
                        end else begin
                            step_ones <= 4'd0;
                            step_tens <= step_tens + 4'd1;
                        end
                    end else begin
                        step_ones <= step_ones + 4'd1;
                    end

                    if (!in_boss_room && (next_x == PORTAL_X) && (next_y == PORTAL_Y)) begin
                        // Enter 16x16 Boss Room
                        in_boss_room <= 1'b1;
                        px           <= 5'd1;
                        py           <= 5'd1;
                        facing       <= 2'd3;
                        boss_phase   <= 3'd0;
                    end else if (in_boss_room && (next_x == B_RET_X) && (next_y == B_RET_Y)) begin
                        // Return to Main Maze at (29, 29), preserving Boss HP
                        in_boss_room <= 1'b0;
                        px           <= 5'd29;
                        py           <= 5'd29;
                        facing       <= 2'd2;
                    end else begin
                        px <= next_x;
                        py <= next_y;

                        if (!in_boss_room) begin
                            if (next_is_door && !boss_door_open && has_key) begin
                                boss_door_open <= 1'b1;
                                has_key        <= 1'b0;
                                msg_code       <= MSG_DOOR;
                                msg_timer      <= 3'd3;
                            end else if (!key_taken && (next_x == KEY_X) && (next_y == KEY_Y)) begin
                                key_taken <= 1'b1;
                                has_key   <= 1'b1;
                                msg_code  <= MSG_KEY;
                                msg_timer <= 3'd3;
                            end else if (!has_sword && (next_x == SWORD_X) && (next_y == SWORD_Y)) begin
                                has_sword <= 1'b1;
                                msg_code  <= MSG_SWORD;
                                msg_timer <= 3'd3;
                            end else if (!potion_taken && (next_x == POTION_X) && (next_y == POTION_Y)) begin
                                potion_taken <= 1'b1;
                                // Uncapped +2 HP (3 -> 5, max single digit 9)
                                if (player_hp <= 4'd7)
                                    player_hp <= player_hp + 4'd2;
                                else
                                    player_hp <= 4'd9;
                                msg_code  <= MSG_POTION;
                                msg_timer <= 3'd3;
                            end
                        end else if ((boss_hp == 3'd0) && (next_x == B_GOAL_X) && (next_y == B_GOAL_Y)) begin
                            msg_code <= MSG_VICTORY;
                        end
                    end
                end else if (!in_boss_room && next_door_lock) begin
                    msg_code  <= MSG_NEED_KEY;
                    msg_timer <= 3'd3;
                end
            end

            // --- Action Button: Sword Slash, Secret Walls, Boss Door ---
            if (act_pressed) begin
                slash_cnt   <= SLASH_MAX;
                slash_vis_x <= slash_x;
                slash_vis_y <= slash_y;

                if (!in_boss_room) begin
                    if ((slash_x == SEC1_X) && (slash_y == SEC1_Y) && !sec1_open) begin
                        sec1_open <= 1'b1;
                        msg_code  <= MSG_SECRET;
                        msg_timer <= 3'd3;
                    end else if ((slash_x == SEC2_X) && (slash_y == SEC2_Y) && !sec2_open) begin
                        sec2_open <= 1'b1;
                        msg_code  <= MSG_SECRET;
                        msg_timer <= 3'd3;
                    end else if ((slash_x == DOOR_X) && (slash_y == DOOR_Y) && !boss_door_open) begin
                        if (has_key) begin
                            boss_door_open <= 1'b1;
                            has_key        <= 1'b0;
                            msg_code       <= MSG_DOOR;
                            msg_timer      <= 3'd3;
                        end else begin
                            msg_code  <= MSG_NEED_KEY;
                            msg_timer <= 3'd3;
                        end
                    end

                    if ((g0_hp > 2'd0) && (((slash_x == 5'd9) && (slash_y == g0_y)) || ((px == 5'd9) && (py == g0_y)))) begin
                        if (g0_hp <= guard_dmg) begin g0_hp <= 2'd0; msg_code <= MSG_GUARD_KO; msg_timer <= 3'd3; end
                        else g0_hp <= g0_hp - guard_dmg;
                    end
                    if ((g1_hp > 2'd0) && (((slash_x == g1_x) && (slash_y == 5'd21)) || ((px == g1_x) && (py == 5'd21)))) begin
                        if (g1_hp <= guard_dmg) begin g1_hp <= 2'd0; msg_code <= MSG_GUARD_KO; msg_timer <= 3'd3; end
                        else g1_hp <= g1_hp - guard_dmg;
                    end
                    if ((g2_hp > 2'd0) && (((slash_x == g2_x) && (slash_y == 5'd5)) || ((px == g2_x) && (py == 5'd5)))) begin
                        if (g2_hp <= guard_dmg) begin g2_hp <= 2'd0; msg_code <= MSG_GUARD_KO; msg_timer <= 3'd3; end
                        else g2_hp <= g2_hp - guard_dmg;
                    end
                end else begin
                    if ((boss_hp > 3'd0) &&
                        (slash_x >= boss_x) && (slash_x <= (boss_x + 5'd1)) &&
                        (slash_y >= boss_y) && (slash_y <= (boss_y + 5'd1))) begin
                        if (boss_hp <= sword_dmg) begin
                            boss_hp   <= 3'd0;
                            msg_code  <= MSG_BOSS_DEAD;
                            msg_timer <= 3'd3;
                        end else begin
                            boss_hp <= boss_hp - sword_dmg;
                        end
                    end
                end
            end

            // --- Player Hazard Damage ---
            if (!game_won && !game_over && hazard_hit && (invuln_cnt == 2'd0)) begin
                if (player_hp <= 4'd1) begin
                    player_hp <= 4'd0;
                    msg_code  <= MSG_GAMEOVER;
                end else begin
                    player_hp  <= player_hp - 4'd1;
                    invuln_cnt <= 2'd3;
                    msg_code   <= MSG_HIT;
                    msg_timer  <= 3'd3;
                end
            end
        end
    end

    // =========================================================================
    // 5. 16x16 Viewport Camera Clamping (Main Maze)
    // =========================================================================
    wire [4:0] cam_x /* verilator public_flat_rd */;
    wire [4:0] cam_y /* verilator public_flat_rd */;

    assign cam_x = in_boss_room ? 5'd0 :
                   ((px < 5'd8) ? 5'd0 : ((px > 5'd23) ? 5'd16 : (px - 5'd8)));

    assign cam_y = in_boss_room ? 5'd0 :
                   ((py < 5'd8) ? 5'd0 : ((py > 5'd23) ? 5'd16 : (py - 5'd8)));

    // =========================================================================
    // 6. 16x16 Matrix LED Dynamic Scanner
    // =========================================================================
    wire [3:0] scan_row = cnt[SCAN_LSB + 3 : SCAN_LSB];
    reg  [15:0] row_one_hot;
    assign mat_row = sw_row_inv ? ~row_one_hot : row_one_hot;

    wire [4:0] abs_y = cam_y + {1'b0, scan_row};

    integer c;
    reg [4:0] abs_x;
    reg is_wall, is_sec_wall, is_door, is_item, is_guard, is_portal;
    reg is_boss, is_wave_cross, is_wave_ring, is_boss_obs_px, is_ret_px;
    reg is_slash, is_player, is_goal, is_border, is_cross;

    always @(*) begin
        row_one_hot = (16'd1 << scan_row);
        for (c = 0; c < 16; c = c + 1) begin
            abs_x = cam_x + c[4:0];

            is_sec_wall = !in_boss_room && (
                          ((abs_x == SEC1_X) && (abs_y == SEC1_Y) && !sec1_open) ||
                          ((abs_x == SEC2_X) && (abs_y == SEC2_Y) && !sec2_open));

            is_wall = !in_boss_room && (
                      ((abs_x == SEC1_X) && (abs_y == SEC1_Y)) ? 1'b0 :
                      (((abs_x == SEC2_X) && (abs_y == SEC2_Y)) ? 1'b0 : maze[abs_y][abs_x]));

            is_door = !in_boss_room && (abs_x == DOOR_X) && (abs_y == DOOR_Y) && !boss_door_open;

            is_item = !in_boss_room && (
                      (!key_taken && (abs_x == KEY_X) && (abs_y == KEY_Y)) ||
                      (!has_sword && (abs_x == SWORD_X) && (abs_y == SWORD_Y)) ||
                      (!potion_taken && (abs_x == POTION_X) && (abs_y == POTION_Y)));

            is_portal = !in_boss_room && (abs_x == PORTAL_X) && (abs_y == PORTAL_Y);

            is_guard = !in_boss_room && (
                       ((g0_hp > 2'd0) && (abs_x == 5'd9) && (abs_y == g0_y)) ||
                       ((g1_hp > 2'd0) && (abs_x == g1_x) && (abs_y == 5'd21)) ||
                       ((g2_hp > 2'd0) && (abs_x == g2_x) && (abs_y == 5'd5)));

            is_boss_obs_px = in_boss_room && is_boss_obs(abs_x, abs_y);
            is_ret_px      = in_boss_room && (abs_x == B_RET_X) && (abs_y == B_RET_Y);

            is_boss = in_boss_room && (boss_hp > 3'd0) &&
                      (abs_x >= boss_x) && (abs_x <= (boss_x + 5'd1)) &&
                      (abs_y >= boss_y) && (abs_y <= (boss_y + 5'd1));

            is_wave_cross = in_boss_room && (boss_hp > 3'd0) && !is_boss_obs(abs_x, abs_y) &&
                            ((abs_x == boss_x) || (abs_x == (boss_x + 5'd1)) ||
                             (abs_y == boss_y) || (abs_y == (boss_y + 5'd1)));

            is_wave_ring = in_boss_room && (boss_hp > 3'd0) && !is_boss_obs(abs_x, abs_y) &&
                           is_in_ring(abs_x, abs_y, boss_x, boss_y, ring_r);

            is_slash  = (slash_cnt > 21'd0) && (abs_x == slash_vis_x) && (abs_y == slash_vis_y);
            is_player = (abs_x == px) && (abs_y == py);
            is_goal   = in_boss_room && (boss_hp == 3'd0) && (abs_x == B_GOAL_X) && (abs_y == B_GOAL_Y);
            is_border = (scan_row == 4'd0) || (scan_row == 4'd15) || (c == 0) || (c == 15);
            is_cross  = (scan_row == c[3:0]) || (({1'b0, scan_row} + {1'b0, c[3:0]}) == 5'd15);

            if (game_won) begin
                mat_col[c] = is_border ? blink_fast : ((is_player && blink_fast) || (is_goal && blink_slow));
            end else if (game_over) begin
                mat_col[c] = (is_border || is_cross) ? blink_slow : 1'b0;
            end else begin
                mat_col[c] = is_wall |
                             is_boss_obs_px |
                             (is_sec_wall & (blink_slow | blink_fast)) |
                             (is_door & blink_med) |
                             (is_item & blink_slow) |
                             (is_portal & blink_slow) |
                             (is_ret_px & blink_slow) |
                             (is_guard & blink_med) |
                             (is_boss & (blink_fast | ((abs_x[0] ^ abs_y[0]) ? blink_slow : ~blink_slow))) |
                             (boss_cross_warn & is_wave_cross & blink_fast & blink_med) |
                             (boss_cross_fire & is_wave_cross) |
                             (boss_ring_warn & is_wave_ring & blink_fast & blink_med) |
                             (boss_ring_fire & is_wave_ring) |
                             is_slash |
                             (is_player & ((invuln_cnt > 2'd0) ? blink_rapid : blink_fast)) |
                             (is_goal & blink_slow);
            end
        end
    end

    // =========================================================================
    // 7. Static 7-Segment Decoder for Boss HP (Active-High {g,f,e,d,c,b,a})
    // =========================================================================
    always @(*) begin
        case (boss_hp)
            3'd0: seg_boss = 7'b0111111;
            3'd1: seg_boss = 7'b0000110;
            3'd2: seg_boss = 7'b1011011;
            3'd3: seg_boss = 7'b1001111;
            3'd4: seg_boss = 7'b1100110;
            3'd5: seg_boss = 7'b1101101;
            default: seg_boss = 7'b0000000;
        endcase
    end

    // =========================================================================
    // 8. 16x2 Character LCD Formatting (Line 1 Status + Line 2 Proximity Radar)
    // =========================================================================
    wire [7:0] ascii_hp    = 8'h30 + {4'd0, player_hp};
    wire [7:0] ascii_key   = has_key ? 8'h31 : 8'h30;
    wire [7:0] ascii_atk   = has_sword ? 8'h32 : 8'h31;
    wire [7:0] ascii_shuns = 8'h30 + {4'd0, step_hundreds};
    wire [7:0] ascii_stens = 8'h30 + {4'd0, step_tens};
    wire [7:0] ascii_sones = 8'h30 + {4'd0, step_ones};

    reg [127:0] lcd_line1;
    reg [127:0] lcd_line2;

    always @(*) begin
        // Fixed 16-char format in both Main Maze & Boss Room: "HP:3 K:0 A:1 000"
        lcd_line1 = {
            "HP:", ascii_hp, " K:", ascii_key, " A:", ascii_atk, " ", ascii_shuns, ascii_stens, ascii_sones
        };

        if (game_won) begin
            lcd_line2 = "VICTORY! YOU WIN";
        end else if (game_over) begin
            lcd_line2 = "GAME OVER - RST ";
        end else if (msg_timer > 3'd0) begin
            case (msg_code)
                MSG_KEY:       lcd_line2 = "GOT BOSS KEY!   ";
                MSG_DOOR:      lcd_line2 = "DOOR UNLOCKED!  ";
                MSG_SECRET:    lcd_line2 = "SECRET FOUND!   ";
                MSG_SWORD:     lcd_line2 = "GOT HOLY SWORD! ";
                MSG_POTION:    lcd_line2 = "HP +2 BOOSTED!  ";
                MSG_BOSS_DEAD: lcd_line2 = "BOSS DEFEATED!  ";
                MSG_HIT:       lcd_line2 = "OUCH! WATCH OUT ";
                MSG_GUARD_KO:  lcd_line2 = "GUARD DEFEATED! ";
                MSG_NEED_KEY:  lcd_line2 = "NEED BOSS KEY!  ";
                default:       lcd_line2 = "EXPLORE THE MAZE";
            endcase
        end else if (in_boss_room) begin
            if (boss_hp == 3'd0)
                lcd_line2 = "EXIT AT (15,15) ";
            else if (boss_atk_type)
                lcd_line2 = "BOSS: RING WAVE!";
            else
                lcd_line2 = "BOSS: CROSS WAVE";
        end else begin
            // Real-time proximity radar in 32x32 Main Maze
            if (near_guard && near_sword)
                lcd_line2 = "NEAR: GRD+SWORD ";
            else if (near_guard && near_potion)
                lcd_line2 = "NEAR: GRD+POTION";
            else if (near_guard)
                lcd_line2 = "NEAR: GUARD!    ";
            else if (near_sword)
                lcd_line2 = "NEAR: HOLY SWORD";
            else if (near_potion)
                lcd_line2 = "NEAR: HP POTION ";
            else if (near_boss_room)
                lcd_line2 = "NEAR: BOSS ROOM ";
            else
                lcd_line2 = "EXPLORE THE MAZE";
        end
    end

    lcd1602_ctrl #(
        .SIM_SHIFT(SIM_SHIFT)
    ) u_lcd (
        .clk    (clk),
        .rst_n  (rst_n),
        .line1  (lcd_line1),
        .line2  (lcd_line2),
        .lcd_rs (lcd_rs),
        .lcd_rw (lcd_rw),
        .lcd_e  (lcd_e),
        .lcd_db (lcd_db)
    );

endmodule

// =============================================================================
// 16x2 Character LCD Controller (HD44780 8-bit Write-Only FSM)
// =============================================================================
/* verilator lint_off DECLFILENAME */
module lcd1602_ctrl #(
    parameter integer SIM_SHIFT = 0
)(
    input  wire         clk,
    input  wire         rst_n,
    input  wire [127:0] line1, // 16 ASCII chars: [127:120] is col 0
    input  wire [127:0] line2, // 16 ASCII chars: [127:120] is col 0
    output reg          lcd_rs,
    output wire         lcd_rw,
    output reg          lcd_e,
    output reg  [7:0]   lcd_db
);

    // At 12 MHz (SIM_SHIFT=0):
    //   INIT_WAIT = 180,000 cycles (15 ms power-on settle)
    //   LCD_STEP  = 2,048 cycles (~170 us per phase, ~512 us per byte)
    // At SIM_SHIFT >= 10 (fast automated testbench): use minimal cycle waits.
    localparam integer LCD_STEP_INT  = (SIM_SHIFT >= 10) ? 2 : (2048 >> SIM_SHIFT);
    localparam integer INIT_WAIT_INT = (SIM_SHIFT >= 10) ? 8 : (180000 >> SIM_SHIFT);
    localparam [17:0]  LCD_STEP      = LCD_STEP_INT[17:0];
    localparam [17:0]  INIT_WAIT     = INIT_WAIT_INT[17:0];
    localparam [17:0]  CLEAR_WAIT    = (SIM_SHIFT >= 10) ? 18'd6 : (LCD_STEP * 18'd12);

    assign lcd_rw = 1'b0; // Write-only mode

    localparam [3:0]
        S_PWR_WAIT = 4'd0,
        S_INIT_0   = 4'd1,
        S_INIT_1   = 4'd2,
        S_INIT_2   = 4'd3,
        S_INIT_3   = 4'd4,
        S_CMD_L1   = 4'd5,
        S_DATA_L1  = 4'd6,
        S_CMD_L2   = 4'd7,
        S_DATA_L2  = 4'd8;

    localparam [1:0]
        PH_SETUP = 2'd0,
        PH_PULSE = 2'd1,
        PH_HOLD  = 2'd2;

    reg [3:0]  state;
    reg [1:0]  phase;
    reg [3:0]  char_idx;
    reg [17:0] wait_cnt;

    reg        next_rs;
    reg [7:0]  next_db;
    reg [17:0] hold_cycles;

    always @(*) begin
        next_rs     = 1'b0;
        next_db     = 8'h38;
        hold_cycles = LCD_STEP;
        case (state)
            S_INIT_0:  begin next_rs = 1'b0; next_db = 8'h38; end // 8-bit, 2-line, 5x8
            S_INIT_1:  begin next_rs = 1'b0; next_db = 8'h0C; end // Display ON, cursor OFF
            S_INIT_2:  begin next_rs = 1'b0; next_db = 8'h06; end // Entry mode: increment
            S_INIT_3:  begin next_rs = 1'b0; next_db = 8'h01; hold_cycles = CLEAR_WAIT; end
            S_CMD_L1:  begin next_rs = 1'b0; next_db = 8'h80; end // Line 1 DDRAM addr 0x00
            S_DATA_L1: begin next_rs = 1'b1; next_db = line1[127 - (char_idx * 8) -: 8]; end
            S_CMD_L2:  begin next_rs = 1'b0; next_db = 8'hC0; end // Line 2 DDRAM addr 0x40
            S_DATA_L2: begin next_rs = 1'b1; next_db = line2[127 - (char_idx * 8) -: 8]; end
            default:   begin next_rs = 1'b0; next_db = 8'h38; end
        endcase
    end

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state    <= S_PWR_WAIT;
            phase    <= PH_SETUP;
            char_idx <= 4'd0;
            wait_cnt <= INIT_WAIT;
            lcd_rs   <= 1'b0;
            lcd_e    <= 1'b0;
            lcd_db   <= 8'h00;
        end else if (wait_cnt > 18'd0) begin
            wait_cnt <= wait_cnt - 18'd1;
        end else begin
            case (state)
                S_PWR_WAIT: begin
                    state    <= S_INIT_0;
                    phase    <= PH_SETUP;
                    wait_cnt <= 18'd0;
                end

                default: begin
                    case (phase)
                        PH_SETUP: begin
                            lcd_rs   <= next_rs;
                            lcd_db   <= next_db;
                            lcd_e    <= 1'b0;
                            phase    <= PH_PULSE;
                            wait_cnt <= LCD_STEP - 18'd1;
                        end
                        PH_PULSE: begin
                            lcd_e    <= 1'b1;
                            phase    <= PH_HOLD;
                            wait_cnt <= LCD_STEP - 18'd1;
                        end
                        PH_HOLD: begin
                            lcd_e    <= 1'b0;
                            phase    <= PH_SETUP;
                            wait_cnt <= hold_cycles - 18'd1;
                            case (state)
                                S_INIT_0: state <= S_INIT_1;
                                S_INIT_1: state <= S_INIT_2;
                                S_INIT_2: state <= S_INIT_3;
                                S_INIT_3: state <= S_CMD_L1;
                                S_CMD_L1: begin
                                    char_idx <= 4'd0;
                                    state    <= S_DATA_L1;
                                end
                                S_DATA_L1: begin
                                    if (char_idx == 4'd15)
                                        state <= S_CMD_L2;
                                    else
                                        char_idx <= char_idx + 4'd1;
                                end
                                S_CMD_L2: begin
                                    char_idx <= 4'd0;
                                    state    <= S_DATA_L2;
                                end
                                S_DATA_L2: begin
                                    if (char_idx == 4'd15)
                                        state <= S_CMD_L1;
                                    else
                                        char_idx <= char_idx + 4'd1;
                                end
                                default: state <= S_CMD_L1;
                            endcase
                        end
                        default: phase <= PH_SETUP;
                    endcase
                end
            endcase
        end
    end

endmodule
/* verilator lint_on DECLFILENAME */
