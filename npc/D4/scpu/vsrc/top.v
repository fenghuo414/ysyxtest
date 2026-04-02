
module top(
    input clk,
    input rst,
    output  [31:0]pc,
    output [31:0] regs_out[0:31] ,
    output  [31:0] return1,
    output [31:0] data,
    output [31:0] imm,
    output [31:0] rd1,
    output we,
    output ec,
    output [4:0] rd,

    output wen,
    output [31:0] wdata,
    output [31:0] rdata,
    output [31:0] addr,
    output [3:0] wmask,
    output [5:0] optype,
    output [31:0] inst,
    output reg        mcommit_valid,
    output reg        mcommit_wen,
    output reg [31:0] mcommit_pc,
    output reg [31:0] mcommit_addr,
    output reg [31:0] mcommit_wdata,
    output reg [3:0]  mcommit_wmask,
    output reg [31:0] mcommit_rdata,
    output reg [31:0] csr_mstatus,
    output reg [31:0] csr_mepc,
    output reg [31:0] csr_mcause,
    output reg [31:0] csr_mtvec,
    output reg [31:0] csr_mcycle,
    output reg [31:0] csr_mcycleh
);

import "DPI-C" function int rom_read(input int pc);

assign pc = pc_wire;

wire  valid;
wire [31:0] pc_wire;

wire [4:0] shamt;
wire [4:0] rs1;
wire [4:0] rs2;
wire [3:0] rmask;
reg [31:0] mem_rdata;
wire branch_taken;



wire [31:0] rd2;


pc pc0(
    .clk(clk),
    .rst(rst), 
    .pc(pc_wire),
    .optype(optype),
    .return1(return1),
    .branch_taken(branch_taken)
);
assign inst = rom_read(pc_wire);
decoder decode0(
    .inst(inst), 
    .optype(optype),
    .rs1(rs1),
    .rs2(rs2 ),
    .imm(imm),
    .rd(rd),
    .shamt(shamt)
 );
regfile regfile0(
    .clk  	(clk   ),
    .rst  	(rst   ),
    .we   	(we    ),
    .ec  	(ec    ),
    .rs1  	(rs1   ),
    .rs2  	(rs2   ),
    .imm(imm),
    .data 	(data  ),
    .rd   	(rd    ),
    .rd1  	(rd1   ),
    .rd2  	(rd2   ),
    .regs_out(regs_out),
    .csr_mstatus(csr_mstatus),
    .csr_mepc(csr_mepc),
    .csr_mcause(csr_mcause),
    .csr_mtvec(csr_mtvec),
    .csr_mcycle(csr_mcycle),
    .csr_mcycleh(csr_mcycleh),
    .optype(optype)
);


alu alu0(
    .shamt(shamt),
    .regs_out(regs_out),
    .clk(clk),
    .rst(rst),
    .optype  (optype  ),
    .pc(pc_wire),
    .return1(return1),
    .rd    (rd    ),
    .imm   (imm   ),
    .rd1   (rd1   ),
    .rd2   (rd2   ),
    .data  (data  ),
    .we    (we   ),
    .ec    (ec   ),
    .wmask(wmask),
    .addr(addr),
    .wdata(wdata),
    .wen(wen),
    .rdata(rdata),
    .rmask(rmask),
    .valid(valid),
    .branch_taken(branch_taken),
    .csr_mstatus(csr_mstatus),
    .csr_mepc(csr_mepc),
    .csr_mcause(csr_mcause),
    .csr_mtvec(csr_mtvec),
    .csr_mcycle(csr_mcycle),
    .csr_mcycleh(csr_mcycleh)
);

memory memory0(
    .clk(clk),
    .valid(valid),
    .wen(wen),
    .addr(addr),
    .wdata(wdata),
    .wmask(wmask),
    .pc(pc_wire),
    .rdata(rdata)
);

always @(posedge clk or posedge rst) begin
    if (rst) begin
        mcommit_valid <= 1'b0;
        mcommit_wen <= 1'b0;
        mcommit_pc <= 32'b0;
        mcommit_addr <= 32'b0;
        mcommit_wdata <= 32'b0;
        mcommit_wmask <= 4'b0;
        mcommit_rdata <= 32'b0;
    end else begin
        mcommit_valid <= valid;
        mcommit_wen <= wen;
        mcommit_pc <= pc_wire;
        mcommit_addr <= addr;
        mcommit_wdata <= wdata;
        mcommit_wmask <= wmask;
        mcommit_rdata <= rdata;
    end
end




endmodule
