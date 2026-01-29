module top(
    input clk,
    input rst,
    output reg LD0,
    output reg LD1,
    output reg LD2,
    output reg LD3,
    output reg LD4,
    output reg LD5,
    output reg LD6,
    output reg LD7,
    output reg LD8,
    output reg LD9,
    output reg LD10,
    output reg LD11,
    output reg LD12,
    output reg LD13,
    output reg LD14,
    output reg LD15
   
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
    {LD15,LD14,LD13,LD12,LD11,LD10,LD9,LD8,LD7,LD6,LD5,LD4,LD3,LD2,LD1,LD0} = led_state;
end

endmodule
