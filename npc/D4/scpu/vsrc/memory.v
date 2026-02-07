module memory(
  input clk,
  input         valid,
  input         wen,
  input  [31:0] pc,
  input  [31:0] addr,
  input  [31:0] wdata,
  input  [3:0]  wmask,
  output [31:0] rdata
);

  import "DPI-C" function int pmem_read(input int addr,input int pc);
  import "DPI-C" function void pmem_write(
    input int waddr, input int wdata, input byte wmask
  );

  // 读：组合
  assign rdata = valid ? pmem_read(addr,pc) : 32'h0;

  // 写：组合触发
  always @(posedge clk) begin
    if (valid && wen)
      pmem_write(addr, wdata, wmask);
  end

endmodule
