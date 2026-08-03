module memory(
  input clk,
  input         valid,
  input         wen,
  input  [31:0] addr,
  input  [31:0] wdata,
  input  [3:0]  wmask,
  input  [3:0]  rmask,
  output [31:0] rdata
);

  import "DPI-C" function int pmem_read(input int addr, input byte rmask);
  import "DPI-C" function void pmem_write(
    input int waddr, input int wdata, input byte wmask
  );

  assign rdata = (valid && !wen) ? pmem_read(addr, rmask) : 32'h0;


  always @(posedge clk) begin
    if (valid && wen)
      pmem_write(addr, wdata, wmask);
  end

endmodule
