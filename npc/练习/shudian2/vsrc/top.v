module top(
    input [7:0] a,
    input en,
    output reg [3:0]b,
    integer i,
    output reg c,
    output reg [6:0] seg0 
);

always @(*) begin
     b=4'b0000;
     c=1'b0;
 if(en) begin
     b=4'b0000;
     c = (|a) ? 1'b1 : 1'b0; 
    for(i=0;i<=7;i=i+1)
       if(a[i]==1) b= i[3:0]+1;
     end  
 end


       always @(*) begin
            case(b)
                4'b0000:  seg0 = 7'b0000001; // 0
                4'b0001:  seg0 = 7'b1001111; // 1
                4'b0010:  seg0 = 7'b0010010; // 2
                4'b0011:  seg0 = 7'b0000110; // 3
                4'b0100:  seg0 = 7'b1001100;// 4
                4'b0101:  seg0 = 7'b0100100; // 5
                4'b0110:  seg0 = 7'b0100000; // 6
                4'b0111:  seg0 = 7'b0001111;// 7
                4'b1000:  seg0 = 7'b0000000; // 8
                default:  seg0 = 7'b1111111; 
            endcase
        end
   

endmodule
