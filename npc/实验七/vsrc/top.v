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
    output reg [6:0] seg4,
    output reg [6:0] seg5,
    output reg [6:0] seg6,
    output reg [6:0] seg7
);

    // 同步 PS2 时钟
    reg ps2_clk_d0 = 0, ps2_clk_d1 = 0;
    wire ps2_negedge = ps2_clk_d1 & ~ps2_clk_d0;

    always @(posedge clk) begin
        ps2_clk_d0 <= ps2_clk;
        ps2_clk_d1 <= ps2_clk_d0;
    end

    // 接收移位
    reg [10:0] shift_reg = 0;
    reg [3:0]  bit_cnt = 0;
    reg [7:0]  keycode = 0;
    reg        key_ready = 0;

    always @(posedge clk) begin
        key_ready <= 0;
        if(ps2_negedge) begin
            shift_reg <= {ps2_data, shift_reg[10:1]};
            bit_cnt <= bit_cnt + 1;
            if(bit_cnt == 10) begin
                keycode <= shift_reg[8:1];
                key_ready <= 1;
                bit_cnt <= 0;
            end
        end
    end

    // 状态机
    localparam IDLE = 0, DOWN = 1, WAIT_RELEASE = 2;
    reg [1:0] state = IDLE;

    reg [7:0] key_count = 0;
    reg [7:0] show_keycode = 0;
    reg show_valid = 0;

    always @(posedge clk) begin
        if(key_ready) begin
            case(state)
                IDLE: begin
                    if(keycode != 8'hF0) begin
                        key_count <= key_count + 1;
                        show_keycode <= keycode;
                        show_valid <= 1;
                        state <= DOWN;
                    end
                end

                DOWN: begin
                    if(keycode == 8'hF0)
                        state <= WAIT_RELEASE;
                end

                WAIT_RELEASE: begin
                    if(keycode != 8'hF0) begin
                        show_valid <= 0;
                        state <= IDLE;
                    end
                end
            endcase
        end
    end

    // 显示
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
