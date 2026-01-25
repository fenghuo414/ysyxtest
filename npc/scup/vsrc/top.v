module top(
    input clk,
    input rst,
    output reg halted,
    output [7:0] out_value,
    output [6:0] seg_low,
    output [6:0] seg_high
);

wire [3:0] pc_wire;
wire [7:0] instr;

wire is_add, is_li, is_bne, over;
wire [1:0] rd, rs1, rs2;
wire [3:0] imm, addr1;

wire [7:0] rdata1, rdata2;
wire [1:0] raddr1, raddr2;

wire we;
wire [1:0] waddr;
wire [7:0] wdata;

wire branch;
wire [3:0] branch_target;

rom rom0(.addr(pc_wire), .instr(instr));
decoder dec(.instr(instr), .is_add(is_add), .is_li(is_li), .is_bne(is_bne), .over(over), .rd(rd), .rs1(rs1), .rs2(rs2), .imm(imm), .addr1(addr1));

assign raddr1 = over ? rd : (is_bne ? 2'b00 : rs1);
assign raddr2 = rs2;

// regfile write will be gated when halted to freeze state after `over`
wire we_en = we & ~halted;
regfile regf(.clk(clk), .rst(rst), .raddr1(raddr1), .raddr2(raddr2), .rdata1(rdata1), .rdata2(rdata2), .we(we_en), .waddr(waddr), .wdata(wdata));

alu alu0(.is_add(is_add), .is_li(is_li), .is_bne(is_bne), .rd(rd), .imm(imm), .addr1(addr1), .rdata1(rdata1), .rdata2(rdata2), .we(we), .waddr(waddr), .wdata(wdata), .branch(branch), .branch_target(branch_target));

// gate branching when halted so PC stops advancing
wire branch_en = branch & ~halted;
pc pc0(.clk(clk), .rst(rst), .branch(branch_en), .branch_target(branch_target), .pc(pc_wire));

always @(posedge clk or posedge rst) begin
    if (rst)
        halted <= 1'b0;
    else if (over)
        halted <= 1'b1;
end

// latch output when `over` occurs and keep it shown after halted
reg [7:0] out_reg;
always @(posedge clk or posedge rst) begin
    if (rst)
        out_reg <= 8'd0;
    else if (over)
        out_reg <= rdata1;
end

assign out_value = out_reg;

// connect seven-seg driver (out_value -> two 7-seg displays)
// seg outputs are active-low (0 点亮) to match the board's display
seg seg0(.value(out_value), .seg_low(seg_low), .seg_high(seg_high));

endmodule
