module sdram32 (
  input         clk,
  input         cke,
  input  [1:0]  cs,
  input         ras,
  input         cas,
  input         we,
  input  [12:0] a,
  input  [1:0]  ba,
  input  [3:0]  dqm,
  inout  [31:0] dq
);

  sdram u_rank0_low (
    .clk(clk), .cke(cke), .cs(cs[0]),
    .ras(ras), .cas(cas), .we(we),
    .a(a), .ba(ba),
    .dqm(dqm[1:0]), .dq(dq[15:0])
  );

  sdram u_rank0_high (
    .clk(clk), .cke(cke), .cs(cs[0]),
    .ras(ras), .cas(cas), .we(we),
    .a(a), .ba(ba),
    .dqm(dqm[3:2]), .dq(dq[31:16])
  );


  sdram u_rank1_low (
    .clk(clk), .cke(cke), .cs(cs[1]),
    .ras(ras), .cas(cas), .we(we),
    .a(a), .ba(ba),
    .dqm(dqm[1:0]), .dq(dq[15:0])
  );

  sdram u_rank1_high (
    .clk(clk), .cke(cke), .cs(cs[1]),
    .ras(ras), .cas(cas), .we(we),
    .a(a), .ba(ba),
    .dqm(dqm[3:2]), .dq(dq[31:16])
  );

endmodule
