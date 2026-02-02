module rom(
    input  [31:0] pc,        // PC
    output [31:0] inst       // 指令
);

    reg [31:0] rom [0:15];

    initial begin  
        rom[0] = 32'h00500093; 
    end

    assign inst = rom[pc[5:2]];

endmodule
