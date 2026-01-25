// seg.v
/* verilator lint_off WIDTHTRUNC */
/* verilator lint_off UNUSEDSIGNAL */
// 将 8-bit 值转换为两位十进制并输出到两个七段显示的编码
// 输出位顺序为 {a,b,c,d,e,f,g}，active-low（0 点亮）
module seg(
    input  [7:0] value,
    output reg [6:0] seg_low,   // ones digit
    output reg [6:0] seg_high   // tens digit
);


    reg [3:0] ones;
    reg [3:0] tens;
    reg [6:0] seg_low_hi;
    reg [6:0] seg_high_hi;
    wire [7:0] tmp_ones;
    wire [7:0] tmp_tens;

    always @(*) begin
        tmp_ones = value % 8'd10;
        tmp_tens = (value / 8'd10) % 8'd10;

        ones = tmp_ones[3:0];
        tens = tmp_tens[3:0];

        case (ones[3:0])
            4'd0: seg_low_hi  = 7'b1111110;
            4'd1: seg_low_hi  = 7'b0110000;
            4'd2: seg_low_hi  = 7'b1101101;
            4'd3: seg_low_hi  = 7'b1111001;
            4'd4: seg_low_hi  = 7'b0110011;
            4'd5: seg_low_hi  = 7'b1011011;
            4'd6: seg_low_hi  = 7'b1011111;
            4'd7: seg_low_hi  = 7'b1110000;
            4'd8: seg_low_hi  = 7'b1111111;
            4'd9: seg_low_hi  = 7'b1111011;
            default: seg_low_hi = 7'b0000000;
        endcase

        case (tens[3:0])
            4'd0: seg_high_hi = 7'b1111110;
            4'd1: seg_high_hi = 7'b0110000;
            4'd2: seg_high_hi = 7'b1101101;
            4'd3: seg_high_hi = 7'b1111001;
            4'd4: seg_high_hi = 7'b0110011;
            4'd5: seg_high_hi = 7'b1011011;
            4'd6: seg_high_hi = 7'b1011111;
            4'd7: seg_high_hi = 7'b1110000;
            4'd8: seg_high_hi = 7'b1111111;
            4'd9: seg_high_hi = 7'b1111011;
            default: seg_high_hi = 7'b0000000;
        endcase

        // 输出为 active-low（0 点亮）
        seg_low  = ~seg_low_hi;
        seg_high = ~seg_high_hi;
    end

endmodule

/* verilator lint_on UNUSEDSIGNAL */
/* verilator lint_on WIDTHTRUNC */
