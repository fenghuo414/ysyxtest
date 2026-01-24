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

    // ===============================
    // PS/2 接收
    // ===============================
    reg [10:0] shift_reg = 0;
    reg [3:0]  bit_cnt   = 0;
    reg [7:0]  keycode   = 0;
    reg        key_ready = 0;

    always @(negedge ps2_clk) begin
        shift_reg <= {ps2_data, shift_reg[10:1]};
        bit_cnt   <= bit_cnt + 1;

        if(bit_cnt == 10) begin
            keycode   <= shift_reg[8:1];
            key_ready <= 1;
            bit_cnt   <= 0;
        end else begin
            key_ready <= 0;
        end
    end

    // ===============================
    // 按键状态机 + 去重锁
    // ===============================
    reg prev_f0      = 0;
    reg key_latched  = 0;
    reg [7:0] key_count = 0;

    reg [7:0] show_keycode = 0;
    reg show_valid = 0;

    always @(posedge clk) begin
        if(key_ready) begin
            if(keycode == 8'hF0) begin
                prev_f0 <= 1;
            end else begin
                if(prev_f0) begin
                    prev_f0 <= 0;
                    key_latched <= 0;   // 松开，解锁
                    show_valid <= 0;
                end else begin
                    if(!key_latched) begin
                        key_latched <= 1;
                        key_count <= key_count + 1;
                        show_keycode <= keycode;
                        show_valid <= 1;
                    end
                end
            end
        end
    end

    // ===============================
    // 数码管显示逻辑
    // ===============================
    always @(*) begin
        if(show_valid) begin
            seg0 = hex2seg(show_keycode[3:0]);
            seg1 = hex2seg(show_keycode[7:4]);
        end else begin
            seg0 = 7'b1111111;
            seg1 = 7'b1111111;
        end

        seg2 = 7'b1111111;
        seg3 = 7'b1111111;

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
