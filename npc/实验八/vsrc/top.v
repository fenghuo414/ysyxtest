// vga_demo.v
module top(
    output [7:0] VGA_R,
    output [7:0] VGA_G,
    output [7:0] VGA_B,
    output       VGA_HSYNC,
    output       VGA_VSYNC
);
    assign VGA_R     = 8'hFF;
    assign VGA_G     = 8'h00;
    assign VGA_B     = 8'h00;

    assign VGA_HSYNC = 1'b1;
    assign VGA_VSYNC = 1'b1;
endmodule
