/* verilator lint_off UNUSEDSIGNAL */
/* verilator lint_off PROCASSINIT */

module top(
    input clk,
    input ps2_clk,
    input ps2_data,

    output reg [6:0] seg0,
    output reg [6:0] seg1,
    output reg [6:0] seg2,
    output reg [6:0] seg3
);

    // ----------------------------
    // PS/2 接收
    // ----------------------------
    reg [10:0] shift_reg;
    reg [3:0] bit_cnt;
    reg [7:0] scan_code;
    reg key_down;
    reg f0_flag;

    always @(negedge ps2_clk) begin
        shift_reg <= {ps2_data, shift_reg[10:1]};
        bit_cnt <= bit_cnt + 1;

        if(bit_cnt == 10) begin
            if(shift_reg[8:1] == 8'hF0) begin
                f0_flag <= 1;  // 下一个键是松开
            end else begin
                scan_code <= shift_reg[8:1];
                key_down <= ~f0_flag;
                f0_flag <= 0;
            end
            bit_cnt <= 0;
        end
    end

    // ----------------------------
    // ScanCode → ASCII
    // ----------------------------
    reg [7:0] ascii;
    always @(*) begin
        case(scan_code)
            8'h45: ascii = "0";
            8'h16: ascii = "1";
            8'h1E: ascii = "2";
            8'h26: ascii = "3";
            8'h25: ascii = "4";
            8'h2E: ascii = "5";
            8'h36: ascii = "6";
            8'h3D: ascii = "7";
            8'h3E: ascii = "8";
            8'h46: ascii = "9";

            8'h1C: ascii = "A";
            8'h32: ascii = "B";
            8'h21: ascii = "C";
            8'h23: ascii = "D";
            8'h24: ascii = "E";
            8'h2B: ascii = "F";

            default: ascii = 8'h00;
        endcase
    end

    // ----------------------------
    // 数码管显示
    // ----------------------------
    always @(posedge clk) begin
        if(key_down) begin
            seg0 <= hex2seg(scan_code[3:0]);
            seg1 <= hex2seg(scan_code[7:4]);
            seg2 <= hex2seg(ascii[3:0]);
            seg3 <= hex2seg(ascii[7:4]);
        end else begin
            seg0 <= 7'b1111111;
            seg1 <= 7'b1111111;
            seg2 <= 7'b1111111;
            seg3 <= 7'b1111111;
        end
    end

    // ----------------------------
    // HEX → 七段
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
