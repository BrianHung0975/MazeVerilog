# 32x32 迷宮＋16x16 Boss 房 FPGA 硬體專案（Verilator + SDL2 模擬）

本專案於 Altera Cyclone `EP1C6Q240C8N` / SMIMS VeriLite 平台上實作 32x32 捲動視窗迷宮與獨立 16x16 Boss 房，整合 4x4 密室、加速巡邏守衛、同心圓震盪波 Boss、8-bit 16x2 字元 LCD 附近偵測顯示以及 1 顆靜態七段顯示器（顯示 Boss 血量）。

## 專案結構

- `rtl/maze_32x32_top.v`：Verilog-2001 單一 RTL 檔，包含頂層模組（32x32 主迷宮 ROM、4x4 密室（內為 2x2 空間）、靠近加速守衛、獨立 16x16 Boss 房、十字與同心圓雙模式攻擊、`seg_boss` 七段解碼，以及預設配合 VeriInstrument 虛擬時脈的 `SIM_SHIFT=14` 與單週期掃描點陣）以及對應 SMIMS `LCDM` 規格的 8-bit 16x2 字元 LCD 控制 FSM（`lcd1602_ctrl`：Active-High `lcd_rst` 與 `ASCII - 0x20` 編碼）。
- `quartus/maze_32x32_top.qsf`：Quartus II 13.0sp1 腳位限制檔（共使用 51 / 54 支 VeriInstrument 輸出腳；`btn_action` 對應 `input4` / `PIN_222`、`seg_boss[6:0]` 對應 `output46`～`output52`、`lcd_rst` 暫配 `output53` / `PIN_76`）。
- `sim/sim_sdl.cpp`：Verilator + SDL2 互動模擬器，繪製 16x16 點陣 LED、8-bit 16x2 綠底字元 LCD（`LCDM` 協定解碼）、Boss 血量七段顯示器與雙模式除錯小地圖（主迷宮 32x32 / Boss 房 16x16）。
- `sim/tb_maze.cpp`：自動化 C++ 測試程式，驗證所有機關、LCD 附近雷達與七段顯示器並產生 `build/maze_test.vcd`。

## 遊戲與硬體設計特色

1. **32x32 密集薄牆主迷宮與 4x4 密室**
   - 採單格牆厚與單格寬走道的迷宮配置，兩處 4x4 密室（內部 2x2 空間）分別藏於走道旁（開口不向上）：
     - 密室一（入口 `(8, 7)`，向右開口）：內有 **聖劍** `(6, 8)`，攻擊力提升為 2。
     - 密室二（入口 `(7, 20)`，向下開口）：內有 **血包** `(8, 18)`，固定回復 +2 HP（滿血 3 HP 拾取後可突破至 5 HP）。
   - 微閃牆壁為可敲破密室入口，面朝牆壁按 `btn_action`（空白鍵）即可開啟。
2. **靠近加速守衛**
   - 3 隻巡邏守衛駐守密室與鑰匙走道（包含直向與橫向巡邏，各 2 HP）；玩家進入距離 5 格內時，守衛移動速度提升為原本的 2 倍。
3. **Boss 鑰匙與 16x16 Boss 房**
   - 拾取 Boss 鑰匙 `(29, 5)` 可開啟主迷宮右下角 Boss 房大門 `(28, 29)`，踩上 `(30, 30)` 進入獨立的 **16x16 Boss 房**；若未持有鑰匙卻嘗試進入／開啟大門，LCD 第二列會提示 `NEED BOSS KEY!`。
   - Boss 房無邊界牆，設有 4 個障礙物；左上角 `(0, 0)` 可撤退回主迷宮（Boss 血量保留）。
   - **2x2 Boss（5 HP）** 血量由獨立靜態七段顯示器 `seg_boss` 即時顯示，並輪流施放 **十字衝擊波** 與 **半徑 `2 -> 3 -> 4 -> 5` 同心圓震盪波**。擊敗 Boss 後右下角 `(15, 15)` 開啟通關出口，抵達即點亮 `D1`。
4. **8-bit 16x2 字元 LCD**
   - 第一列維持固定格式：`HP:<h> K:<k> A:<d> <000~999>`（`A` 代表攻擊力 `1` 或 `2`、末尾為 3 位數步數；進入 Boss 房不切換，Boss 血量獨立顯示於七段顯示器 `seg_boss`）。
   - 第二列支援即時附近偵測：接近守衛、聖劍、血包或 Boss 房時顯示 `NEAR: ...`（例如 `NEAR: GRD+SWORD`、`NEAR: HP POTION`、`NEAR: BOSS ROOM`）；觸發拾取／開門／受擊事件時短暫提示後自動恢復偵測。

## macOS 模擬執行

```bash
# RTL 語法檢查
make lint

# 執行 6 項自動化功能、LCD 與七段顯示器測試（產生 build/maze_test.vcd）
make test

# 啟動 SDL2 互動模擬器
make run
```

### 模擬器操作

- **方向鍵 / `WASD`**：移動與轉向（亦可滑鼠點擊 `UP`/`DN`/`LT`/`RT`）。
- **空白鍵 / `J` / `ACT`**：揮劍攻擊、敲開密室入口、開門。
- **`R` / 長按 `BT0 RST`**：系統重置。
- **`I` / 點擊 `SW0 INV`**：切換點陣 Row 極性反轉。
- **`M` / 點擊 `MAP DBG`**：顯示／隱藏右側除錯小地圖。
- **`ESC`**：離開模擬器。
