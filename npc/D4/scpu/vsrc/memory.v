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


  // store 指令 valid 也是 1，但不应该顺带触发一次整字读（rmask 此时是 0，
  // 对 RAM 只是浪费一次 DPI 调用，对 MMIO 地址则是白白多读一次设备寄存器）。
  assign rdata = (valid && !wen) ? pmem_read(addr, rmask) : 32'h0;


  always @(posedge clk) begin
    if (valid && wen)
      pmem_write(addr, wdata, wmask);
  end

endmodule
