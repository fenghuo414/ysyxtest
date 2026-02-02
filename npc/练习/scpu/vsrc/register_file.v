/* verilator lint_off DECLFILENAME */
module regfile (
    input clk,
    input rst,
    
    input  [1:0] raddr1,
    input  [1:0] raddr2,
    output [7:0] rdata1,
    output [7:0] rdata2,

    input        we,          // write enable
    input  [1:0] waddr,
    input  [7:0] wdata
);

    // 4 个寄存器（r0, r1, r2, r3）
    reg [7:0] regs [0:3];

    // 同步写
    always @(posedge clk or posedge rst) begin
        if (rst) begin
            regs[0] <= 8'd0;
            regs[1] <= 8'd0;
            regs[2] <= 8'd0;
            regs[3] <= 8'd0;
        end else if (we) begin
            regs[waddr] <= wdata;
        end
    end

    // 组合读
    assign rdata1 = regs[raddr1];
    assign rdata2 = regs[raddr2];

endmodule
/* verilator lint_on DECLFILENAME */
