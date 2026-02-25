module regfile (
    input clk,
    input rst,
    input we,
    input ec,
    input  [4:0] rs1,
    input  [4:0] rs2,
    input  [31:0] data,
    input  [4:0] rd,
    input  [5:0]  optype ,
    input  [11:0]  imm,
    output [31:0] rd1,
    output [31:0] rd2,
    output [31:0] regs_out[0:31],
    output reg [31:0] csr_mstatus,
    output reg [31:0] csr_mepc,
    output reg [31:0] csr_mcause,
    output reg [31:0] csr_mtvec,
    output reg [31:0] csr_mcycle,
    output reg [31:0] csr_mcycleh
);
    reg [31:0] regs [0:31]/* verilator public */ ;
    integer i;

    always @(posedge clk ) begin
     if (rst) begin
            csr_mstatus <= 32'b0;
            csr_mepc <= 32'b0;
            csr_mcause <= 32'b0;
            csr_mtvec <= 32'b0;
            csr_mcycle <= 32'b0;
            csr_mcycleh <= 32'b0;
        end else begin
         if (we &&(rd!= 0)) begin
                regs[rd] <= data;
            end
         if (ec) begin
              case(optype)
                6'b100111: begin // csrrs
                    if (rs1 != 0) begin
                        case(imm)
                            12'h300: csr_mstatus <= data | rd1;
                            12'h341: csr_mepc <= data | rd1;
                            12'h342: csr_mcause <= data | rd1;
                            12'h305: csr_mtvec <= data | rd1;
                        endcase
                    end
                end
                6'b101000: begin // csrrw
                    case(imm)
                        12'h300: csr_mstatus <= rd1;
                        12'h341: csr_mepc <= rd1;
                        12'h342: csr_mcause <= rd1;
                        12'h305: csr_mtvec <= rd1;
                    endcase
                end
                6'b101001: begin // ecall exception entry
                    csr_mepc <= data;
                    csr_mcause <= 32'd11;
                end
              endcase
            end

            {csr_mcycleh, csr_mcycle} <= {csr_mcycleh, csr_mcycle} + 64'd1;
        end
    end

    assign rd1 = (rs1 == 0) ? 32'b0 : regs[rs1];
    assign rd2 = (rs2 == 0) ? 32'b0 : regs[rs2];
 


    genvar j;
    generate
    for(j=0;j<32;j=j+1) begin
        assign regs_out[j] = regs[j];
    end
endgenerate
endmodule
