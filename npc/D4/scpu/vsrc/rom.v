module rom(
    input  [31:0] pc,
    output [31:0] inst
);
    import "DPI-C" function int rom_read(input int pc);

    assign inst = rom_read(pc);

endmodule
