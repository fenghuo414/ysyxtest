module sdram(
  input         clk,
  input         cke,
  input         cs,
  input         ras,
  input         cas,
  input         we,
  input  [12:0] a,
  input  [ 1:0] ba,
  input  [ 1:0] dqm,
  inout  [15:0] dq
);

  localparam [2:0] IDLE        = 3'd0;
  localparam [2:0] READ_WAIT   = 3'd1;
  localparam [2:0] READ_BURST  = 3'd2;
  localparam [2:0] WRITE_BURST = 3'd3;

  reg [2:0] state;

  localparam [3:0] CMD_INHIBIT        = 4'b1111;
  localparam [3:0] CMD_NOP            = 4'b0111;
  localparam [3:0] CMD_ACTIVE         = 4'b0011;
  localparam [3:0] CMD_READ           = 4'b0101;
  localparam [3:0] CMD_WRITE          = 4'b0100;
  localparam [3:0] CMD_BURST_TERMINATE = 4'b0110;
  localparam [3:0] CMD_PRECHARGE      = 4'b0010;
  localparam [3:0] CMD_AUTO_REFRESH   = 4'b0001;
  localparam [3:0] CMD_LOAD_MODE      = 4'b0000;
 
  wire [3:0] cmd;
  assign cmd = {cs, ras, cas, we};

  localparam integer MEM_WORDS = (1 << 24);
  reg [15:0] memory [0:MEM_WORDS-1];

  reg [12:0] active_row [0:3];
  reg [2:0] cas_latency;
  reg [9:0] burst_length;

  reg [ 1:0] read_bank;
  reg [12:0] read_row;
  reg [ 8:0] read_column;

  reg [2:0] cas_counter;
  reg [9:0] burst_counter;

  wire [23:0] read_memory_index;
  assign read_memory_index = {read_bank,read_row,read_column};


  reg [ 1:0] write_bank;
  reg [12:0] write_row;
  reg [ 8:0] write_column;

  wire [23:0] write_memory_index;
  assign write_memory_index = { write_bank,write_row, write_column};

  reg  [15:0] dq_out;
  reg         dq_oe;
  wire [15:0] dq_in;

  assign dq_in = dq;

  assign dq = dq_oe ? dq_out : 16'bz;
  integer i;

  initial begin
    state          = IDLE;
    cas_latency    = 3'd2;
    burst_length   = 10'd1;
    cas_counter    = 3'd0;
    burst_counter  = 10'd0;
    read_bank      = 2'd0;
    read_row       = 13'd0;
    read_column    = 9'd0;
    write_bank     = 2'd0;
    write_row      = 13'd0;
    write_column   = 9'd0;
    dq_out         = 16'd0;
    dq_oe          = 1'b0;

    for (i = 0; i < 4; i = i + 1) begin
      active_row[i] = 13'd0;
    end
  end
  always @(posedge clk) begin
    if (cke) begin
      if (cmd == CMD_BURST_TERMINATE) begin
        state          <= IDLE;
        dq_oe          <= 1'b0;
        cas_counter    <= 3'd0;
        burst_counter  <= 10'd0;
      end
      else begin
        case (state)
          IDLE: begin
            dq_oe <= 1'b0;
            case (cmd)
              CMD_ACTIVE: begin
                active_row[ba] <= a[12:0];
              end
              CMD_LOAD_MODE: begin
                cas_latency <= a[6:4];
                case (a[2:0])
                  3'b000: burst_length <= 10'd1;
                  3'b001: burst_length <= 10'd2;
                  3'b010: burst_length <= 10'd4;
                  3'b011: burst_length <= 10'd8;
                  3'b111: burst_length <= 10'd512;
                  default:
                    burst_length <= 10'd1;
                endcase
              end
              CMD_READ: begin
                read_bank   <= ba;
                read_row    <= active_row[ba];
                read_column <= a[8:0];

                if (cas_latency > 1)
                  cas_counter <= cas_latency - 1'b1;
                else
                  cas_counter <= 3'd1;

                  burst_counter <= 10'd0;
                  dq_oe         <= 1'b0;
                  state         <= READ_WAIT;
                end
              CMD_WRITE: begin
                if (!dqm[0])
                  memory[{ba,active_row[ba],a[8:0] }][7:0] <= dq_in[7:0];
                if (!dqm[1])
                  memory[{ba,active_row[ba], a[8:0]}][15:8] <= dq_in[15:8];
                write_bank     <= ba;
                write_row      <= active_row[ba];
                write_column   <= a[8:0] + 1'b1;
                burst_counter  <= 10'd1;
                if (burst_length > 1)
                  state <= WRITE_BURST;
                else
                  state <= IDLE;
              end
              CMD_PRECHARGE: begin
              end
              CMD_AUTO_REFRESH: begin
              end
              CMD_NOP: begin
              end
              CMD_INHIBIT: begin
              end
              default: begin
              end

            endcase
          end
          READ_WAIT: begin
            dq_oe <= 1'b0;
            if (cas_counter > 1) begin
              cas_counter <= cas_counter - 1'b1;
            end
            else begin
              dq_out <= memory[read_memory_index];
              dq_oe  <= 1'b1;

              read_column   <= read_column + 1'b1;
              burst_counter <= 10'd1;

              state <= READ_BURST;
            end
          end
          READ_BURST: begin
            if (burst_counter < burst_length) begin
              dq_out <= memory[read_memory_index];
              dq_oe  <= 1'b1;

              read_column   <= read_column + 1'b1;
              burst_counter <= burst_counter + 1'b1;
            end
            else begin
              dq_oe         <= 1'b0;
              burst_counter <= 10'd0;
              state         <= IDLE;
            end
          end
          WRITE_BURST: begin
            dq_oe <= 1'b0;
            if (burst_counter < burst_length) begin
              if (!dqm[0])
                memory[write_memory_index][7:0]<= dq_in[7:0];
              if (!dqm[1])
                memory[write_memory_index][15:8] <= dq_in[15:8];
              write_column  <= write_column + 1'b1;
              burst_counter <= burst_counter + 1'b1;
              if (burst_counter + 1'b1 >= burst_length) begin
                state <= IDLE;
              end
            end
            else begin
              state <= IDLE;
            end
          end
          default: begin
            state          <= IDLE;
            dq_oe          <= 1'b0;
            cas_counter    <= 3'd0;
            burst_counter  <= 10'd0;
          end

        endcase
      end
    end
  end

endmodule
