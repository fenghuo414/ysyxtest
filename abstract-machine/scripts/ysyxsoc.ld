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
  /*
   * FSBL放在Flash中。
   */
  . = ORIGIN(flash) + _entry_offset;

  .boot : {
    KEEP(*(entry))
    . = ALIGN(4);
  } > flash :fsbl

  /*
   * SSBL运行在SRAM中，但镜像保存在Flash中。
   */
  .ssbl : {
    . = ALIGN(4);

    _ssbl_start = .;

    KEEP(*(.ssbl))

    . = ALIGN(4);
    _ssbl_end = .;
  } > sram AT> flash :ssbl

  _ssbl_load_start = LOADADDR(.ssbl);
  _ssbl_size = SIZEOF(.ssbl);

  /*
   * 程序代码运行在SDRAM中，初始内容保存在Flash中。
   */
  .text : {
    . = ALIGN(4);

    _text_start = .;

    *(.text*)

    . = ALIGN(4);
    _text_end = .;
  } > sdram AT> flash :text

  _text_load_start = LOADADDR(.text);

  /*
   * 只读数据运行时位于SDRAM，初始内容保存在Flash中。
   */
  .rodata : {
    . = ALIGN(4);

    _rodata_start = .;

    *(.rodata*)
    *(.srodata*)

    . = ALIGN(4);
    _rodata_end = .;
  } > sdram AT> flash :text

  _rodata_load_start = LOADADDR(.rodata);

  /*
   * 普通已初始化数据。
   *
   * RT-Thread的extra.ld会将.data.extra插入到.data之前。
   */
  .data : {
    . = ALIGN(4);

    _data_start = .;

    *(.data*)
    *(.sdata*)

    . = ALIGN(4);
    _data_end = .;
  } > sdram AT> flash :data

  _data_load_start = LOADADDR(.data);

  /*
   * .data.extra的默认定义。
   *
   * 普通程序没有extra.ld，因此将.data.extra定义为空区间：
   *
   *   __data_extra_start == __data_extra_end
   *
   * SSBL检测到起始地址等于结束地址后，会直接跳过复制。
   *
   * RT-Thread链接时，extra.ld会提供这三个符号的真实定义。
   * 因为这里使用PROVIDE，所以不会覆盖extra.ld中的显式定义。
   */
  PROVIDE(
    __data_extra_load_start = _data_load_start
  );

  PROVIDE(
    __data_extra_start = _data_start
  );

  PROVIDE(
    __data_extra_end = _data_start
  );

  /*
   * 未初始化数据。
   */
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

  /*
   * 兼容可能使用该符号的外部链接脚本。
   */
  PROVIDE(_bss_extra_start = _bss_start);

  /*
   * SDRAM堆空间。
   */
  . = ALIGN(16);

  _heap_start = .;
  _heap_end = ORIGIN(sdram) + LENGTH(sdram);

  /*
   * SRAM栈空间。
   *
   * SSBL占用SRAM低地址，栈从SRAM高地址向低地址增长。
   */
  _stack_bottom = ALIGN(_ssbl_end, 16);
  _stack_top = ORIGIN(sram) + LENGTH(sram);
  _stack_pointer = _stack_top;

  /*
   * 常用兼容符号。
   */
  etext = _text_end;
  _etext = _text_end;

  edata = _data_end;
  _data = _data_end;

  end = _bss_end;
  _end = _bss_end;

  /*
   * 检查程序是否超出SDRAM。
   */
  ASSERT(
    _heap_start <= _heap_end,
    "SDRAM overflow: program is too large"
  )

  /*
   * 检查SSBL是否占满整个SRAM。
   */
  ASSERT(
    _stack_bottom < _stack_top,
    "SRAM overflow: SSBL is too large"
  )
}