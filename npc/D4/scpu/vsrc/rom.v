module rom(
    input  [31:0] pc,        // PC
    output [31:0] inst       // 指令
);

    reg [31:0] rom [0:15];

    initial begin  
        rom[0] = 32'h01000293; 
        rom[1] = 32'h00a00313; 
        rom[2] = 32'h000280e7; 
        rom[3] = 32'h00000513; 
        rom[4] = 32'h00130313; 
        rom[5] = 32'h00008067; 

    end

    assign inst = rom[pc[25:2]];

endmodule
