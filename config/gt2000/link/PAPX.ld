OUTPUT_FORMAT("elf32-littlemips")
ENTRY(_start)
SECTIONS
{
  .text 0x00200000 : {
    *(.text .text.startup);
  }
  .reginfo : { KEEP(*(.reginfo)) }
  .data ALIGN(128) : {
    *(.data.collect2) *(.data);
    *(.eh_frame);
    *(.ctors);
    *(.dtors);
  }
  .rodata ALIGN(128) : {
    *(.rodata .rodata.*);
  }
  .rdata ALIGN(128) : {
    *(.rdata);
  }
  .gcc_except_table ALIGN(128) : {
    *(.gcc_except_table);
  }
  .lit4 ALIGN(128) : {
    *(.lit4);
  }
  .sdata ALIGN(128) : {
    *(.sdata);
  }
  .sbss ALIGN(128) : {
    *(.sbss) *(.sbss.commons.*) *(.scommon);
  }
  .bss ALIGN(128) : {
    *(.bss) *(.bss.commons.*) *(COMMON);
  }
  _end = ADDR(.bss) + SIZEOF(.bss);
  _fbss = ADDR(.sbss);
  _gp = 0x002ba3f0;
  PROVIDE(_heap_size = 0xffffffff);
  PROVIDE(_stack = 0x01f00000);
  PROVIDE(_stack_size = 0x00100000);
  end = ADDR(.bss) + SIZEOF(.bss);
}
