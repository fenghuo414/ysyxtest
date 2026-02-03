module top(
    input clk,
    input rst,
    output  [31:0]pc,
    output [31:0] regs_out[0:15] ,
    output  [31:0] return1,
    output [31:0] data,
    output [31:0] imm,
    output [31:0] rd1,
    output we,
    output [3:0] rd
);

assign pc = pc_wire;


wire [31:0] pc_wire;
wire [31:0] inst;
wire [3:0] optype;
wire [3:0] rs1;
wire [3:0] rs2;



wire [31:0] rd2;





pc pc0(
    .clk(clk),
    .rst(rst), 
    .pc(pc_wire),
    .optype(optype),
    .return1(return1)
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
    .rd(rd)
 );
regfile regfile0(
    .clk  	(clk   ),
    .rst  	(rst   ),
    .we   	(we    ),
    .rs1  	(rs1   ),
    .rs2  	(rs2   ),
    .data 	(data  ),
    .rd   	(rd    ),
    .rd1  	(rd1   ),
    .rd2  	(rd2   ),
    .regs_out(regs_out)
);


alu alu0(
    .clk(clk),
    .optype  (optype  ),
    .pc(pc_wire),
    .return1(return1),
    .rd    (rd    ),
    .imm   (imm   ),
    .rd1   (rd1   ),
    .rd2   (rd2   ),
    .data  (data  ),
    .we    (we    )
);





endmodule
