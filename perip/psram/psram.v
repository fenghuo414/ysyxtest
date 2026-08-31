module psram(
  input sck,
  input ce_n,
  inout [3:0] dio
);

  localparam [2:0] IDLE        = 3'd0;
  localparam [2:0] CMD         = 3'd1;
  localparam [2:0] ADDR        = 3'd2;
  localparam [2:0] READ_DUMMY  = 3'd3;
  localparam [2:0] READ_DATA   = 3'd4;
  localparam [2:0] WRITE_DATA  = 3'd5;
  localparam [2:0] WAIT_END    = 3'd6;

  localparam integer MEM_SIZE = 1 << 22;

  reg [7:0] memory [0:MEM_SIZE-1];
  reg [7:0] cmd = 8'h00;
  reg [23:0] addr = 24'h000000;
  reg [4:0] counter = 5'd0;
  reg [2:0] state = IDLE;
  reg qpi_mode = 1'b0;
  reg nibble_cnt = 1'b0;
  reg [3:0] dio_out = 4'h0;
  reg [7:0] write_data = 8'h00;

  wire [3:0] dio_in = dio;
  wire output_enable = !ce_n && (state == READ_DATA);

  assign dio = output_enable ? dio_out : 4'bzzzz;

  always @(posedge sck or posedge ce_n) begin
    if (ce_n) begin
      state       <= IDLE;
      counter     <= 5'd0;
      cmd         <= 8'h00;
      addr        <= 24'h000000;
      nibble_cnt  <= 1'b0;
      dio_out     <= 4'h0;
      write_data  <= 8'h00;
    end
    else begin
      case (state)
        IDLE: begin
          if (qpi_mode)
            cmd <= {4'h0, dio_in};
          else
            cmd <= {7'b0, dio_in[0]};
          counter <= 5'd1;
          state <= CMD;
        end

        CMD: begin
          if (qpi_mode) begin
            cmd <= {cmd[3:0], dio_in};
            if (counter == 5'd1) begin
              counter <= 5'd0;
              if ({cmd[3:0], dio_in} == 8'heb ||
                  {cmd[3:0], dio_in} == 8'h38)
                state <= ADDR;
              else if ({cmd[3:0], dio_in} == 8'hf5) begin
                qpi_mode <= 1'b0;
                state <= WAIT_END;
              end
              else
                state <= WAIT_END;
            end
          end
          else begin
            cmd <= {cmd[6:0], dio_in[0]};
            if (counter == 5'd7) begin
              counter <= 5'd0;
              if ({cmd[6:0], dio_in[0]} == 8'h35) begin
                qpi_mode <= 1'b1;
                state <= WAIT_END;
              end
              else if ({cmd[6:0], dio_in[0]} == 8'heb ||
                       {cmd[6:0], dio_in[0]} == 8'h38)
                state <= ADDR;
              else
                state <= WAIT_END;
            end
            else
              counter <= counter + 5'd1;
          end
        end

        ADDR: begin
          addr <= {addr[19:0], dio_in};
          if (counter == 5'd5) begin
            counter <= 5'd0;
            nibble_cnt <= 1'b0;
            if (cmd == 8'heb)
              state <= READ_DUMMY;
            else
              state <= WRITE_DATA;
          end
          else
            counter <= counter + 5'd1;
        end

        READ_DUMMY: begin
          if (counter == 5'd5) begin
            counter <= 5'd0;
            nibble_cnt <= 1'b0;
            state <= READ_DATA;
          end
          else
            counter <= counter + 5'd1;
        end

        READ_DATA: begin
          if (nibble_cnt == 1'b0) begin
            dio_out <= memory[addr[21:0]][7:4];
            nibble_cnt <= 1'b1;
          end
          else begin
            dio_out <= memory[addr[21:0]][3:0];
            addr <= addr + 24'd1;
            nibble_cnt <= 1'b0;
          end
        end

        WRITE_DATA: begin
          if (nibble_cnt == 1'b0) begin
            write_data[7:4] <= dio_in;
            nibble_cnt <= 1'b1;
          end
          else begin
            memory[addr[21:0]] <= {write_data[7:4], dio_in};
            addr <= addr + 24'd1;
            nibble_cnt <= 1'b0;
          end
        end

        WAIT_END: begin
          state <= WAIT_END;
        end

        default: begin
          state <= IDLE;
          counter <= 5'd0;
        end
      endcase
    end
  end

endmodule
