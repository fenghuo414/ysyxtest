
module ram(
    input              clk,
    input      [31:0]  addr,      // 内存地址
    input      [31:0]  wdata,     // 写数据
    input       [1:0]  wmask,     // 写掩码 
    input              wr,        // 写使能
    input  [1:0]  rmask,
    output reg [31:0]  rdata,      // 读数据
    output [7:0]ram [0:255]
);

    reg [7:0] mem [0:255];
    integer i;

    initial begin
        for (i = 0; i < 256; i = i + 1)
            mem[i] = 8'b0;
    end

    // 写
    always @(posedge clk) begin
        if (wr) begin
            case (wmask)
                2'b00: mem[addr[7:0]] <= wdata[7:0];              
                2'b01: begin                                  
                    mem[addr[7:0]]     <= wdata[7:0];
                    mem[addr[7:0]+1]   <= wdata[15:8];
                    mem[addr[7:0]+2]   <= wdata[23:16];
                    mem[addr[7:0]+3]   <= wdata[31:24];
                end
            endcase
        end
    end

  
   always @(posedge clk) begin
    case (rmask)
        2'b00: rdata <= {24'b0, mem[addr[7:0]]};
        2'b01: rdata <= {mem[addr[7:0]+3], mem[addr[7:0]+2], mem[addr[7:0]+1], mem[addr[7:0]]};
        default: rdata <= 32'b0;
    endcase
end


   genvar j;
    generate
    for(j=0;j<12;j=j+1) begin
        assign ram[j] = mem[j];
    end
endgenerate
endmodule
