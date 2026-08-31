module bitrev (
  input  sck,
  input  ss,
  input  mosi,
  output miso
);

  reg [7:0] input_shift;
  reg [7:0] output_shift;
  reg [2:0] recv_count;
  reg [2:0] send_count;
  reg       sending;

  assign miso = ss  ? 1'b1 : sending ? output_shift[0] : 1'b1;

  always @(posedge sck or posedge ss) begin
    if (ss) begin
      input_shift  <= 8'b0;
      output_shift <= 8'b0;
      recv_count   <= 3'b0;
      send_count   <= 3'b0;
      sending      <= 1'b0;
    end
    else if (!sending) begin

      input_shift <= {input_shift[6:0], mosi};

      if (recv_count == 3'd7) begin

        output_shift <= {input_shift[6:0], mosi};
        recv_count   <= 3'd0;
        send_count   <= 3'd0;
        sending      <= 1'b1;
      end
      else begin
        recv_count <= recv_count + 3'd1;
      end
    end
    else begin

      output_shift <= {1'b0, output_shift[7:1]};

      if (send_count == 3'd7) begin
        send_count <= 3'd0;
        sending    <= 1'b0;
      end
      else begin
        send_count <= send_count + 3'd1;
      end
    end
  end

endmodule
