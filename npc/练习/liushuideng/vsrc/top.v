module top(
    input clk,
    input rst,
   output reg [15:0] LD
   
);
    
reg [23:0] cnt;
reg [15:0] led_state;

always @(posedge clk or posedge rst) begin
    if(rst) begin
        cnt <= 0;
        led_state <= 16'b0000_0000_0000_0001;
    end else begin
        cnt <= cnt + 1;
        if(cnt == 24'd10_000_000) begin
            cnt <= 0;
            led_state <= {led_state[14:0], led_state[15]};
        end
    end
end


always @(*) begin
  //  {LD15,LD14,LD13,LD12,LD11,LD10,LD9,LD8,LD7,LD6,LD5,LD4,LD3,LD2,LD1,LD0} = led_state;
  LD= led_state;
end

endmodule
