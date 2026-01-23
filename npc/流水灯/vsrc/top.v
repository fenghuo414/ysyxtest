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
    output reg LD7
   
);
    
reg [23:0] cnt;
reg [7:0] led_state;

always @(posedge clk or posedge rst) begin
    if(rst) begin
        cnt <= 0;
        led_state <= 8'b0000_0001;
    end else begin
        cnt <= cnt + 1;
        if(cnt == 24'd10_000_000) begin
            cnt <= 0;
            led_state <= {led_state[6:0], led_state[7]};
        end
    end
end

// 把寄存器拆到每个 LED
always @(*) begin
    {LD7,LD6,LD5,LD4,LD3,LD2,LD1,LD0} = led_state;
end

endmodule
