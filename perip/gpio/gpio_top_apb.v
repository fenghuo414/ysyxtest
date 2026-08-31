module gpio_top_apb(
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

  output [15:0] gpio_out,
  input  [15:0] gpio_in,
  output [7:0]  gpio_seg_0,
  output [7:0]  gpio_seg_1,
  output [7:0]  gpio_seg_2,
  output [7:0]  gpio_seg_3,
  output [7:0]  gpio_seg_4,
  output [7:0]  gpio_seg_5,
  output [7:0]  gpio_seg_6,
  output [7:0]  gpio_seg_7
);

  reg [15:0] light;
  reg [31:0] seg_data;
  reg [31:0] read_data;

  wire apb_write;

  assign apb_write = in_psel &&in_penable &&in_pwrite;

  assign in_pready  = 1'b1;
  assign in_pslverr = 1'b0;
  assign in_prdata  = read_data;

  assign gpio_out = light;

  function [7:0] hex_to_seg;
    input [3:0] hex;

    begin
      case (hex)
        4'h0: hex_to_seg = 8'h03;
        4'h1: hex_to_seg = 8'h9f;
        4'h2: hex_to_seg = 8'h25;
        4'h3: hex_to_seg = 8'h0d;
        4'h4: hex_to_seg = 8'h99;
        4'h5: hex_to_seg = 8'h49;
        4'h6: hex_to_seg = 8'h41;
        4'h7: hex_to_seg = 8'h1f;
        4'h8: hex_to_seg = 8'h01;
        4'h9: hex_to_seg = 8'h09;
        4'ha: hex_to_seg = 8'h11;
        4'hb: hex_to_seg = 8'hc1;
        4'hc: hex_to_seg = 8'h63;
        4'hd: hex_to_seg = 8'h85;
        4'he: hex_to_seg = 8'h61;
        4'hf: hex_to_seg = 8'h71;
        default: hex_to_seg = 8'hff;
      endcase
    end
  endfunction

  assign gpio_seg_0 = hex_to_seg(seg_data[3:0]);
  assign gpio_seg_1 = hex_to_seg(seg_data[7:4]);
  assign gpio_seg_2 = hex_to_seg(seg_data[11:8]);
  assign gpio_seg_3 = hex_to_seg(seg_data[15:12]);
  assign gpio_seg_4 = hex_to_seg(seg_data[19:16]);
  assign gpio_seg_5 = hex_to_seg(seg_data[23:20]);
  assign gpio_seg_6 = hex_to_seg(seg_data[27:24]);
  assign gpio_seg_7 = hex_to_seg(seg_data[31:28]);

  always @(posedge clock or posedge reset) begin
    if (reset) begin
      light    <= 16'h0000;
      seg_data <= 32'h00000000;
    end
    else if (apb_write) begin
      case (in_paddr[3:0])
        4'h0: begin
          if (in_pstrb[0])
            light[7:0] <= in_pwdata[7:0];

          if (in_pstrb[1])
            light[15:8] <= in_pwdata[15:8];
        end

        4'h8: begin
          if (in_pstrb[0])
            seg_data[7:0] <= in_pwdata[7:0];
          if (in_pstrb[1])
            seg_data[15:8] <= in_pwdata[15:8];
          if (in_pstrb[2])
            seg_data[23:16] <= in_pwdata[23:16];
          if (in_pstrb[3])
            seg_data[31:24] <= in_pwdata[31:24];
        end

        default: begin
        end
      endcase
    end
  end

  always @(*) begin
    case (in_paddr[3:0])
      4'h0: read_data = {16'h0000, light};
      4'h4: read_data = {16'h0000, gpio_in};
      4'h8: read_data = seg_data;
      default: read_data = 32'h00000000;
    endcase
  end
endmodule
