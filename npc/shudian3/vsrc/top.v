module top(
    input [2:0] choose,
    input [3:0] a,
    input [3:0] b,
    output reg [4:0] out,
    output reg overflow
);

always @(*) begin
    overflow = 0;
    out = 0;

    case(choose)
        3'b000: begin 
            out = {1'b0, a} + {1'b0, b}; // +
            overflow = (~a[3] & ~b[3] & out[3]) | (a[3] & b[3] & ~out[3]);
        end
        3'b001: begin 
            out = {1'b0, a} - {1'b0, b}; //-
            overflow = (~a[3] & b[3] & out[3]) | (a[3] & ~b[3] & ~out[3]);
        end
        3'b010: out = {1'b0, ~a};       // 逻辑 NOT 
        3'b011: out = {1'b0, a & b};    // AND 
        3'b100: out = {1'b0, a | b};    // OR 
        3'b101: out = {1'b0, a ^ b};    // XOR 
        3'b110: out = ($signed(a) < $signed(b)) ? 5'b00001 : 5'b00000; // 比较
        3'b111: out = (a == b) ? 5'b00001 : 5'b00000;             
    endcase
end

endmodule
