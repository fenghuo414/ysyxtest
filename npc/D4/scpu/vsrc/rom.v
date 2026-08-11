module rom (
    input  wire        clk,
    input  wire        rst,

    input  wire [31:0] araddr,
    input  wire        arvalid,
    output wire        arready,

    output reg  [31:0] rdata,
    output reg  [1:0]  rresp,
    output reg         rvalid,
    input  wire        rready
);

import "DPI-C" function int rom_read(input int pc);

assign arready = !rvalid;

always @(posedge clk or posedge rst) begin
    if (rst) begin
        rdata  <= 32'b0;
        rresp  <= 2'b00;
        rvalid <= 1'b0;
    end else begin
        if (rvalid && rready) begin
            rvalid <= 1'b0;
        end
        if (arvalid && arready) begin
            rdata  <= rom_read(araddr);
            rresp  <= 2'b00;  
            rvalid <= 1'b1;
        end
    end
end

endmodule
