module ps2_top_apb(
  input         clock,
  input         reset,
  input  [31:0] in_paddr,
  input         in_psel,
  input         in_penable,
  input  [2:0]  in_pprot,
  input         in_pwrite,
  input  [31:0] in_pwdata,
  input  [3:0]  in_pstrb,
  output        in_pready,
  output [31:0] in_prdata,
  output        in_pslverr,

  input         ps2_clk,
  input         ps2_data
);

  reg [2:0] ps2_clk_sync;
  reg [1:0] ps2_data_sync;

  wire clkdown;
  wire sampled_data;

  assign clkdown = ps2_clk_sync[2] & ~ps2_clk_sync[1];

  assign sampled_data = ps2_data_sync[1];

  always @(posedge clock or posedge reset) begin
    if (reset) begin
      ps2_clk_sync  <= 3'b111;
      ps2_data_sync <= 2'b11;
    end
    else begin
      ps2_clk_sync  <= {ps2_clk_sync[1:0], ps2_clk};
      ps2_data_sync <= {ps2_data_sync[0], ps2_data};
    end
  end

  reg [9:0] ps2_frame;
  reg [3:0] bit_cnt;
  reg [7:0] scan_code;
  reg       data_valid;

  wire apb_read;

  assign apb_read =in_psel &&in_penable &&!in_pwrite && (in_paddr[2:0] == 3'h0);

  always @(posedge clock or posedge reset) begin
    if (reset) begin
      ps2_frame <= 10'h0;
      bit_cnt   <= 4'h0;
      scan_code <= 8'h0;
      data_valid <= 1'b0;
    end
    else begin
      if (apb_read)
        data_valid <= 1'b0;
      if (clkdown) begin
        if (bit_cnt == 4'd0) begin
          if (sampled_data == 1'b0) begin
            ps2_frame[0] <= 1'b0;
            bit_cnt <= 4'd1;
          end
        end
        else if (bit_cnt <= 4'd9) begin
          ps2_frame[bit_cnt] <= sampled_data;
          bit_cnt <= bit_cnt + 1'b1;
        end
        else begin
          if ((sampled_data == 1'b1) && (^ps2_frame[9:1])) begin
            scan_code <= ps2_frame[8:1];
            data_valid <= 1'b1;
          end
          bit_cnt <= 4'd0;
        end
      end
    end
  end


  assign in_prdata = ((in_paddr[2:0] == 3'h0) && data_valid)? {24'h0, scan_code}: 32'h0;

  assign in_pready  = 1'b1;
  assign in_pslverr = 1'b0;

endmodule