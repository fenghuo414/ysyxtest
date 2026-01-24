/* verilator lint_off UNUSEDSIGNAL */
module top(
    input clk,
    input rst,          // 新增 reset
    input ps2_clk,
    input ps2_data,

    output reg [6:0] seg0,
    output reg [6:0] seg1,
    output reg [6:0] seg2,
    output reg [6:0] seg3,
    output reg [6:0] seg4,
    output reg [6:0] seg5,
    output reg [6:0] seg6,
    output reg [6:0] seg7
);
/* verilator lint_off UNUSEDSIGNAL */
    // ===============================
    // PS/2 接收
    // ===============================
    reg [10:0] shift_reg;
    reg [3:0]  bit_cnt;
    reg [7:0]  keycode;
    reg        key_ready;

    always @(negedge ps2_clk or posedge rst) begin
        if (rst) begin
            shift_reg <= 0;
            bit_cnt   <= 0;
            keycode   <= 0;
            key_ready <= 0;
        end else begin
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
    end

    // ===============================
    // 按下 / 松开识别
    // ===============================
    reg prev_f0;
    reg key_down;
    reg key_prev;
    reg [7:0] key_count;

    always @(posedge clk or posedge rst) begin
        if (rst) begin
            prev_f0  <= 0;
            key_down <= 0;
            key_prev <= 0;
            key_count <= 0;
        end else begin
            if(key_ready) begin
                if(keycode == 8'hF0) begin
                    prev_f0 <= 1;
                    key_down <= 0;
                end else begin
                    if(prev_f0) begin
                        prev_f0 <= 0;
                        key_down <= 0;
                    end else begin
                        key_down <= 1;
                    end
                end
            end

            if(key_down && !key_prev)
                key_count <= key_count + 1;

            key_prev <= key_down;
        end
    end

    // ===============================
    // ASCII ROM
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
        ascii_out = ascii_rom[keycode];
    end

    // ===============================
    // 数码管显示
    // ===============================
    always @(*) begin
        if(key_down) begin
            seg0 = hex2seg(keycode[3:0]);
            seg1 = hex2seg(keycode[7:4]);
            seg2 = hex2seg(ascii_out[3:0]);
            seg3 = hex2seg(ascii_out[7:4]);
        end else begin
            seg0 = 7'b1111111;
            seg1 = 7'b1111111;
            seg2 = 7'b1111111;
            seg3 = 7'b1111111;
        end

        seg4 = hex2seg(key_count[3:0]);
        seg5 = hex2seg(key_count[7:4]);
        seg6 = 7'b1111111;
        seg7 = 7'b1111111;
    end

    // ===============================
    // HEX → 七段
    // ===============================
    function [6:0] hex2seg(input [3:0] h);
        case(h)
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
