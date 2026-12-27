SECTIONS
{
  .flash_prueba 0x0800F800 (NOLOAD) :
  {
    . = . + 2048;
  }
}
INSERT AFTER .data;
