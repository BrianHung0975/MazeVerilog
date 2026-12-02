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
