ENTRY(_start)

PHDRS {
  fsbl PT_LOAD;
  ssbl PT_LOAD;
  text PT_LOAD;
  data PT_LOAD;
}

MEMORY {
  flash (rx)  : ORIGIN = 0x30000000, LENGTH = 16M
  sram  (rwx) : ORIGIN = 0x0f000000, LENGTH = 8K
  sdram (rwx) : ORIGIN = 0xa0000000, LENGTH = 32M
}

SECTIONS {
  . = ORIGIN(flash) + _entry_offset;


  .boot : {
    KEEP(*(entry))
    . = ALIGN(4);
  } > flash :fsbl

  .ssbl : {
    . = ALIGN(4);
    _ssbl_start = .;

    KEEP(*(.ssbl))

    . = ALIGN(4);
    _ssbl_end = .;
  } > sram AT> flash :ssbl

  _ssbl_load_start = LOADADDR(.ssbl);
  _ssbl_size = SIZEOF(.ssbl);

  .text : {
    . = ALIGN(4);
    _text_start = .;

    *(.text*)

    . = ALIGN(4);
    _text_end = .;
  } > sdram AT> flash :text

  _text_load_start = LOADADDR(.text);

  .rodata : {
    . = ALIGN(4);
    _rodata_start = .;

    *(.rodata*)
    *(.srodata*)

    . = ALIGN(4);
    _rodata_end = .;
  } > sdram AT> flash :text

  _rodata_load_start = LOADADDR(.rodata);

  .data : {
    . = ALIGN(4);
    _data_start = .;

    *(.data*)
    *(.sdata*)

    . = ALIGN(4);
    _data_end = .;
  } > sdram AT> flash :data

  _data_load_start = LOADADDR(.data);

  .bss (NOLOAD) : {
    . = ALIGN(4);
    _bss_start = .;

    *(.bss*)
    *(.sbss*)
    *(COMMON)
    *(.scommon)

    . = ALIGN(16);
    _bss_end = .;
  } > sdram :data

  PROVIDE(_bss_extra_start = _bss_start);

  . = ALIGN(16);
  _heap_start = .;
  _heap_end = ORIGIN(sdram) + LENGTH(sdram);


  _stack_bottom = ALIGN(_ssbl_end, 16);
  _stack_top = ORIGIN(sram) + LENGTH(sram);
  _stack_pointer = _stack_top;

  etext = _text_end;
  _etext = _text_end;

  edata = _data_end;
  _data = _data_end;

  end = _bss_end;
  _end = _bss_end;

  ASSERT(
    _heap_start <= _heap_end,
    "SDRAM overflow: program is too large"
  )

  ASSERT(
    _stack_bottom < _stack_top,
    "SRAM overflow: SSBL is too large"
  )
}