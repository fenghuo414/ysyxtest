/* verilator lint_off UNUSEDSIGNAL */
/* verilator lint_off PROCASSINIT */

module top(
    input clk,          // 系统时钟
    input ps2_clk,      // PS/2 时钟
    input ps2_data,     // PS/2 数据

    output reg [6:0] seg0,
    output reg [6:0] seg1,
    output reg [6:0] seg2,
    output reg [6:0] seg3,
    output reg [6:0] seg4,
    output reg [6:0] seg5,
    output reg [6:0] seg6,
    output reg [6:0] seg7
);
/* verilator lint_off PROCASSINIT */
/* verilator lint_off UNUSEDSIGNAL */
    // ===============================
    // PS/2 接收
    // ===============================
    reg [10:0] shift_reg = 0;
    reg [3:0]  bit_cnt = 0;
    reg [7:0]  keycode = 0;
    reg        key_ready = 0;

    always @(negedge ps2_clk) begin
        shift_reg <= {ps2_data, shift_reg[10:1]};
        bit_cnt   <= bit_cnt + 1;

        if(bit_cnt == 10) begin
            keycode  <= shift_reg[8:1];
            key_ready <= 1;
            bit_cnt  <= 0;
        end else begin
            key_ready <= 0;
        end
    end

    // ===============================
    // F0 + 事件脉冲生成
    // ===============================
    reg prev_f0 = 0;
    reg key_pulse = 0;

    always @(posedge clk) begin
        key_pulse <= 0;

        if(key_ready) begin
            if(keycode == 8'hF0)
                prev_f0 <= 1;
            else begin
                if(!prev_f0)
                    key_pulse <= 1;   // 真正按下事件
                prev_f0 <= 0;
            end
        end
    end

    // ===============================
    // 显示锁存 + 计数
    // ===============================
    reg show_valid = 0;
    reg [7:0] key_count = 0;
    reg [7:0] show_keycode = 0;

    always @(posedge clk) begin
        if(key_ready) begin
            if(keycode == 8'hF0)
                show_valid <= 0;
            else if(prev_f0)
                show_valid <= 0;
            else begin
                show_valid <= 1;
                show_keycode <= keycode;  // 锁存显示内容
            end
        end

        if(key_pulse)
            key_count <= key_count + 1;
    end

    // ===============================
    // 键码 → ASCII ROM
    // ===============================
    reg [7:0] ascii_rom [0:255];
    reg [7:0] ascii_out;

    initial begin
        ascii_rom[8'h45] = "0";
        ascii_rom[8'h16] = "1";
        ascii_rom[8'h1E] = "2";
        ascii_rom[8'h26] = "3";
        ascii_rom[8'h25] = "4";
        ascii_rom[8'h2E] = "5";
        ascii_rom[8'h36] = "6";
        ascii_rom[8'h3D] = "7";
        ascii_rom[8'h3E] = "8";
        ascii_rom[8'h46] = "9";

        ascii_rom[8'h1C] = "A";
        ascii_rom[8'h32] = "B";
        ascii_rom[8'h21] = "C";
        ascii_rom[8'h23] = "D";
        ascii_rom[8'h24] = "E";
        ascii_rom[8'h2B] = "F";
        ascii_rom[8'h34] = "G";
        ascii_rom[8'h33] = "H";
        ascii_rom[8'h43] = "I";
        ascii_rom[8'h3B] = "J";
    end

    always @(*) begin
        ascii_out = ascii_rom[show_keycode];
    end

    // ===============================
    // 数码管显示
    // ===============================
    always @(*) begin
        if(show_valid) begin
            seg0 = hex2seg(show_keycode[3:0]);
            seg1 = hex2seg(show_keycode[7:4]);
            seg2 = hex2seg(ascii_out[3:0]);
            seg3 = hex2seg(ascii_out[7:4]);
        end else begin
            seg0 = 7'b1111111;
            seg1 = 7'b1111111;
            seg2 = 7'b1111111;
            seg3 = 7'b1111111;
        end

        // 按键次数（高位在左）
        seg4 = hex2seg(key_count[3:0]);
        seg5 = hex2seg(key_count[7:4]);

        seg6 = 7'b1111111;
        seg7 = 7'b1111111;
    end

    // ===============================
    // HEX → 七段
    // ===============================
    function [6:0] hex2seg(input [3:0] hex);
        case(hex)
            4'h0: hex2seg = 7'b0000001;
            4'h1: hex2seg = 7'b1001111;
            4'h2: hex2seg = 7'b0010010;
            4'h3: hex2seg = 7'b0000110;
            4'h4: hex2seg = 7'b1001100;
            4'h5: hex2seg = 7'b0100100;
            4'h6: hex2seg = 7'b0100000;
            4'h7: hex2seg = 7'b0001111;
            4'h8: hex2seg = 7'b0000000;
            4'h9: hex2seg = 7'b0000100;
            4'hA: hex2seg = 7'b0001000;
            4'hB: hex2seg = 7'b1100000;
            4'hC: hex2seg = 7'b0110001;
            4'hD: hex2seg = 7'b1000010;
            4'hE: hex2seg = 7'b0110000;
            4'hF: hex2seg = 7'b0111000;
            default: hex2seg = 7'b1111111;
        endcase
    endfunction

endmodule
