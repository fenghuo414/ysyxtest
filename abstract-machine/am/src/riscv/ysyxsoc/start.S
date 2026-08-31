.section entry, "ax"
.globl _start
.type _start, @function

_start:
  mv s0, zero

  la t0, _ssbl_load_start
  la t1, _ssbl_start
  la t2, _ssbl_end

copy_ssbl:
  beq  t1, t2, copy_ssbl_done

  lw   a0, 0(t0)
  sw   a0, 0(t1)

  addi t0, t0, 4
  addi t1, t1, 4
  j    copy_ssbl

copy_ssbl_done:

  la t0, _ssbl_entry
  jr t0

.size _start, . - _start


.section .ssbl, "ax"
.globl _ssbl_entry
.type _ssbl_entry, @function

_ssbl_entry:
  la sp, _stack_top

  la t0, _text_load_start
  la t1, _text_start
  la t2, _text_end

copy_text:
  beq  t1, t2, copy_text_done
  lw   a0, 0(t0)
  sw   a0, 0(t1)
  addi t0, t0, 4
  addi t1, t1, 4
  j    copy_text

copy_text_done:

  la t0, _rodata_load_start
  la t1, _rodata_start
  la t2, _rodata_end

copy_rodata:
  beq  t1, t2, copy_rodata_done
  lw   a0, 0(t0)
  sw   a0, 0(t1)
  addi t0, t0, 4
  addi t1, t1, 4
  j    copy_rodata

copy_rodata_done:

  la t0, __data_extra_load_start
  la t1, __data_extra_start
  la t2, __data_extra_end

copy_data_extra:
  beq  t1, t2, copy_data_extra_done
  lw   a0, 0(t0)
  sw   a0, 0(t1)
  addi t0, t0, 4
  addi t1, t1, 4
  j    copy_data_extra

copy_data_extra_done:

  la t0, _data_load_start
  la t1, _data_start
  la t2, _data_end

copy_data:
  beq  t1, t2, copy_data_done
  lw   a0, 0(t0)
  sw   a0, 0(t1)
  addi t0, t0, 4
  addi t1, t1, 4
  j    copy_data

copy_data_done:

  la t0, _bss_start
  la t1, _bss_end

clear_bss:
  beq  t0, t1, clear_bss_done
  sw   zero, 0(t0)
  addi t0, t0, 4
  j    clear_bss

clear_bss_done:
  la t0, _trm_init
  jr t0

.size _ssbl_entry, . - _ssbl_entry