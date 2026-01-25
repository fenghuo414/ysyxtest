module rom(
    input  [3:0] addr,        // PC
    output [7:0] instr        // 指令
);

    reg [7:0] rom [0:10];

    initial begin
       
        rom[0] = 8'b10000001; // 10 00 0001 -> li r0,1
        rom[1] = 8'b10010000; // 10 01 0000 -> li r1,0
        rom[2] = 8'b10101011; // 10 10 1011 -> li r2,11
        rom[3] = 8'b10110001; // 10 11 0001 -> li r3,1
        rom[4] = 8'b00010100; // 00 01 01 00 -> add r1,r1,r0
        rom[5] = 8'b00000011; // 00 00 00 11 -> add r0,r0,r3
        rom[6] = 8'b11010010; // 11 0100 10 -> bne addr=4 rs2=2
        rom[7] = 8'b01010000; // 01 rd=01 0000 -> over r1 (output r1)
    end

    assign instr = rom[addr];

endmodule
