/* verilator lint_off UNUSEDSIGNAL */
/* verilator lint_off PROCASSINIT */

module top(
    input clk,
    input ps2_clk,
    input ps2_data,

    output reg [6:0] seg0,
    output reg [6:0] seg1,
    output reg [6:0] seg2,
    output reg [6:0] seg3,
    output reg [6:0] seg6,   // 高两位
    output reg [6:0] seg7
);

    // ----------------------------
    // 1. 同步 PS2 时钟
    // ----------------------------
    reg ps2_d0 = 0, ps2_d1 = 0;
    wire ps2_negedge = ps2_d1 & ~ps2_d0;

    always @(posedge clk) begin
        ps2_d0 <= ps2_clk;
        ps2_d1 <= ps2_d0;
    end

    // ----------------------------
    // 2. 接收一帧（严格按协议采样）
    // ----------------------------
    reg [7:0] scan_code = 0;
    reg [3:0] bit_cnt = 0;
    reg ready = 0;

    always @(posedge clk) begin
        ready <= 0;

        if(ps2_negedge) begin
            if(bit_cnt == 0) begin
                bit_cnt <= 1; // start bit
            end
            else if(bit_cnt >= 1 && bit_cnt <= 8) begin
                scan_code[bit_cnt-1] <= ps2_data; // 数据位
                bit_cnt <= bit_cnt + 1;
            end
            else if(bit_cnt == 9) begin
                bit_cnt <= 10; // parity bit
            end
            else if(bit_cnt == 10) begin
                bit_cnt <= 0;  // stop bit
                ready <= 1;
            end
        end
    end

    // ----------------------------
    // 3. 按下 / 松开检测
    // ----------------------------
    reg prev_f0 = 0;
    reg key_down = 0;
    reg key_prev = 0;   // 用于计数上升沿
    reg [7:0] key_count = 0;

    always @(posedge clk) begin
        if(ready) begin
            if(scan_code == 8'hF0) begin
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

        // 上升沿计数（按下才加1）
        if(key_down && !key_prev)
            key_count <= key_count + 1;

        key_prev <= key_down;
    end

    // ----------------------------
    // 4. ScanCode → ASCII（极简版）
    // ----------------------------
    reg [7:0] ascii = 8'h00;

    always @(*) begin
        case(scan_code)
            8'h45: ascii = 8'h30; // 0
            8'h16: ascii = 8'h31;
            8'h1E: ascii = 8'h32;
            8'h26: ascii = 8'h33;
            8'h25: ascii = 8'h34;
            8'h2E: ascii = 8'h35;
            8'h36: ascii = 8'h36;
            8'h3D: ascii = 8'h37;
            8'h3E: ascii = 8'h38;
            8'h46: ascii = 8'h39; // 9

            8'h1C: ascii = 8'h41; // A
            8'h32: ascii = 8'h42; // B
            8'h21: ascii = 8'h43; // C
            8'h23: ascii = 8'h44; // D
            8'h24: ascii = 8'h45; // E
            8'h2B: ascii = 8'h46; // F

            default: ascii = 8'h00;
        endcase
    end

    // ----------------------------
    // 5. 显示
    // seg0~seg3: 按键显示
    // seg6~seg7: 按键总次数
    // ----------------------------
    always @(*) begin
        if(key_down) begin
            seg0 = hex2seg(scan_code[3:0]);
            seg1 = hex2seg(scan_code[7:4]);
            seg2 = hex2seg(ascii[3:0]);
            seg3 = hex2seg(ascii[7:4]);
        end else begin
            seg0 = 7'b1111111;
            seg1 = 7'b1111111;
            seg2 = 7'b1111111;
            seg3 = 7'b1111111;
        end

        // 高两位显示按键次数
        seg6 = hex2seg(key_count[3:0]);
        seg7 = hex2seg(key_count[7:4]);
    end

    // ----------------------------
    // 6. HEX → 七段
    // ----------------------------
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
