module top(
  
    input clk,
    input rst,
    output reg [7:0] out,
    output reg [6:0]seg0,
    output reg [6:0]seg1
);

     wire feedback;
     assign feedback = out[7] ^ out[5] ^ out[4] ^ out[3];

always @(posedge clk or posedge rst) begin
   if (rst)
            out <= 8'b0000_0001;     // 非零初始值
        else if (out == 8'b0)
            out <= 8'b1000_0000;     // 全零保护
        else
            out <= {feedback, out[7:1]}; // 右移

end

always @(*) begin
  case(out[3:0])
    4'b0000:  seg0 = 7'b0000001; // 0
    4'b0001:  seg0 = 7'b1001111; // 1
    4'b0010:  seg0 = 7'b0010010; // 2
    4'b0011:  seg0 = 7'b0000110; // 3
    4'b0100:  seg0 = 7'b1001100;// 4
    4'b0101:  seg0 = 7'b0100100; // 5
    4'b0110:  seg0 = 7'b0100000; // 6
    4'b0111:  seg0 = 7'b0001111;// 7
    4'b1000:  seg0 = 7'b0000000; // 8
    4'b1001:  seg0 = 7'b0000100; // 9
    4'b1010:  seg0 = 7'b0001000; // a
    4'b1011:  seg0 = 7'b1100000; // b
    4'b1100:  seg0 = 7'b0110001; // c
    4'b1101:  seg0 = 7'b1000010; // d
    4'b1110:  seg0 = 7'b0110000; // e
    4'b1111:  seg0 = 7'b0111000; // f
    default:  seg0 = 7'b1111111; 
  endcase
  case(out[7:4])
    4'b0000:  seg1 = 7'b0000001; // 0
    4'b0001:  seg1 = 7'b1001111; // 1
    4'b0010:  seg1 = 7'b0010010; // 2
    4'b0011:  seg1 = 7'b0000110; // 3
    4'b0100:  seg1 = 7'b1001100;// 4
    4'b0101:  seg1 = 7'b0100100; // 5
    4'b0110:  seg1 = 7'b0100000; // 6
    4'b0111:  seg1 = 7'b0001111;// 7
    4'b1000:  seg1 = 7'b0000000; // 8
    4'b1001:  seg1 = 7'b0000100; // 9
    4'b1010:  seg1 = 7'b0001000; // a
    4'b1011:  seg1 = 7'b1100000; // b
    4'b1100:  seg1 = 7'b0110001; // c
    4'b1101:  seg1 = 7'b1000010; // d
    4'b1110:  seg1 = 7'b0110000; // e
    4'b1111:  seg1 = 7'b0111000; // f
    default:  seg1 = 7'b1111111; 
  endcase
end
endmodule
