module vga_ctrl (
    input pclk,
    input reset,
    input [23:0] vga_data,
    output [9:0] h_addr,
    output [9:0] v_addr,
    output hsync,
    output vsync,
    output valid,
    output [7:0] vga_r,
    output [7:0] vga_g,
    output [7:0] vga_b
);

    parameter H_SYNC   = 96;
    parameter H_BACK   = 144;
    parameter H_ACTIVE = 784;
    parameter H_TOTAL  = 800;

    parameter V_SYNC   = 2;
    parameter V_BACK   = 35;
    parameter V_ACTIVE = 515;
    parameter V_TOTAL  = 525;

    reg [9:0] x_cnt;
    reg [9:0] y_cnt;

    always @(posedge pclk or posedge reset) begin
        if(reset) begin
            x_cnt <= 0;
            y_cnt <= 0;
        end else if(x_cnt == H_TOTAL-1) begin
            x_cnt <= 0;
            if(y_cnt == V_TOTAL-1) y_cnt <= 0;
            else y_cnt <= y_cnt + 1;
        end else begin
            x_cnt <= x_cnt + 1;
        end
    end

    assign hsync = ~(x_cnt < H_SYNC);
    assign vsync = ~(y_cnt < V_SYNC);

    wire h_valid = (x_cnt >= H_BACK) && (x_cnt < H_ACTIVE);
    wire v_valid = (y_cnt >= V_BACK) && (y_cnt < V_ACTIVE);
    assign valid = h_valid & v_valid;

    assign h_addr = h_valid ? (x_cnt - H_BACK) : 10'd0;
    assign v_addr = v_valid ? (y_cnt - V_BACK) : 10'd0;

    assign vga_r = valid ? vga_data[23:16] : 8'd0;
    assign vga_g = valid ? vga_data[15:8]  : 8'd0;
    assign vga_b = valid ? vga_data[7:0]   : 8'd0;

endmodule
