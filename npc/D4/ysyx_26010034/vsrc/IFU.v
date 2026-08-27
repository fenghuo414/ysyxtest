module IFU (
    input  wire        clk,
    input  wire        rst,

    input  wire [1:0]  pc_choose,
    input  wire [31:0] trap_pc,
    input  wire [31:0] redirect_pc,

    output wire [31:0] araddr,
    output wire        arvalid,
    input  wire        arready,

    input  wire [31:0] rdata,
    input  wire        rvalid,
    input  wire [1:0]  rresp,
    output wire        rready,

    output wire [31:0] inst,
    output wire [31:0] inst_pc,
    output wire        inst_valid,
    input  wire        inst_ready,
    output wire        inst_error,

    output wire [31:0] pc
);

localparam IF_SEND_AR   = 2'd0;
localparam IF_WAIT_R    = 2'd1;
localparam IF_HOLD_INST = 2'd2;

reg [1:0] state;

reg [31:0] pc_reg;
reg [31:0] inst_reg;
reg [31:0] inst_pc_reg;
reg        inst_error_reg;
wire [31:0] next_pc;

assign next_pc = (pc_choose == 2'b00) ? trap_pc :
                 (pc_choose == 2'b01) ? redirect_pc :
                 (pc_choose == 2'b10) ? pc_reg + 32'd4 : pc_reg;
assign pc         = pc_reg;
assign araddr     = pc_reg;
assign inst       = inst_reg;
assign inst_pc    = inst_pc_reg;
assign inst_error = inst_error_reg;

assign arvalid    = !rst && (state == IF_SEND_AR);
assign rready     = (state == IF_WAIT_R);
assign inst_valid = !rst && (state == IF_HOLD_INST);


always @(posedge clk or posedge rst) begin
    if (rst) begin
        state          <= IF_SEND_AR;
        pc_reg         <= 32'h30000000;

        inst_reg       <= 32'b0;
        inst_pc_reg    <= 32'b0;
        inst_error_reg <= 1'b0;
    end
    else begin
        case (state)
            IF_SEND_AR: begin
                if (arvalid && arready) begin
                    state <= IF_WAIT_R;
                end
            end

            IF_WAIT_R: begin
                if (rvalid && rready) begin
                    inst_reg       <= rdata;
                    inst_pc_reg    <= pc_reg;
                    inst_error_reg <= (rresp != 2'b00);
                    state <= IF_HOLD_INST;
                end
            end

            IF_HOLD_INST: begin
                if (inst_valid && inst_ready) begin
                    pc_reg <= next_pc;
                    state  <= IF_SEND_AR;
                end
            end

            default: begin
                state  <= IF_SEND_AR;
                pc_reg <= 32'h3000_0000;
            end

        endcase
    end
end

endmodule
