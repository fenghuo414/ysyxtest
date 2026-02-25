import "DPI-C" function void npc_trap(input int code, input int pc);
/* verilator lint_off UNOPTFLAT */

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
    output reg halt_flag,
    output reg [31:0] csr_mstatus,
    output reg [31:0] csr_mepc,
    output reg [31:0] csr_mcause,
    output reg [31:0] csr_mtvec,
    output reg [31:0] csr_mcycle,
    output reg [31:0] csr_mcycleh
);
always @(posedge clk) begin
        if (inst == 32'h00100073) begin  
            halt_flag <= 1;
        end else begin
            halt_flag <= 0;
        end
    end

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
rom rom0(
    .pc(pc_wire),
    .inst(inst)
);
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




endmodule
