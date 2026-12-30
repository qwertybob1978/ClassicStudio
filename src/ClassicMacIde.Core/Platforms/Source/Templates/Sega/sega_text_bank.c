/* Data in ROM bank 2. Every file may name one bank (2 to 31) with this pragma; map it with SMS_mapROMBank(n)
 * before reading. The cartridge grows to hold the highest bank used. */
#pragma constseg BANK_02

const char bank2_message[] = "HELLO FROM BANK 2";
