#include "common.h"
#include "sdk_leo.h"

// libleo leoLba_to_phys, leoLba_to_vzone, built with IDO 5.3 (IDO_UNITS).

// leoLba_to_phys (zeldaret/oot leoutil.c). IDO 5.3 here, not OoT's 7.1: masked 31, the start_block
// branches and register allocation differ.
#ifdef NON_MATCHING
u16 func_800815F0(u32 lba) {
    u16 vzone_num;
    u16 zone_slba;
    u16 zone_scyl;
    u16 zone_tk;
    u16 bad_tk_num;
    u32 counter;
    u16 def_offset;
    u16 defect;
    u8 def_zone_no;

    D_800E87F0.rdwr_blocks = 2 - (lba & 1);
    switch (lba & 3) {
        case 0:
        case 3:
            D_800E87F0.start_block = 0;
            break;
        default:
            D_800E87F0.start_block = 1;
            break;
    }
    vzone_num = func_800817E4(lba);
    D_800E87F0.zone = def_zone_no = D_800CBD18[D_800E87E8][vzone_num];
    D_800E87F0.head = 0;
    if (D_800E87F0.zone > 7) {
        D_800E87F0.zone -= 7;
        D_800E87F0.head = 1;
    }
    zone_scyl = D_800CBCF8[def_zone_no];
    if (vzone_num != 0) {
        zone_slba = D_800CBC18[D_800E87E8][vzone_num - 1];
    } else {
        zone_slba = 0;
    }
    zone_tk = (lba - zone_slba) / 2;
    if (D_800E87F0.head != 0) {
        D_800E87F0.cylinder = zone_scyl - zone_tk;
        zone_scyl = D_800CBD86[D_800E87F0.zone];
    } else {
        D_800E87F0.cylinder = zone_scyl + zone_tk;
    }
    if ((u32)def_zone_no != 0) {
        def_offset = D_800E7B00[8 + def_zone_no - 1];
    } else {
        def_offset = 0;
    }
    bad_tk_num = D_800E7B00[8 + def_zone_no] - def_offset;
    while (bad_tk_num != 0) {
        defect = zone_scyl + D_800E7B00[0x20 + def_offset];
        if (D_800E87F0.cylinder < defect) {
            break;
        }
        D_800E87F0.cylinder++;
        def_offset++;
        bad_tk_num--;
    }
    D_800E87F0.sec_bytes = D_800CBBF8[D_800E87F0.zone];
    D_800E87F0.blk_bytes = D_800CBC04[D_800E87F0.zone];
    if (D_800E87FC == 0 && lba < 12) {
        D_800E87F0.sec_bytes = 0xC0;
        D_800E87F0.blk_bytes = 0x3FC0;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/821F0", func_800815F0);
#endif

// leoLba_to_vzone
u16 func_800817E4(u32 lba) {
    u16 i;
    u16* ptr;

    ptr = D_800CBC18[D_800E87E8];
    for (i = 0; i < 16; i++, ptr++) {
        if (lba < *ptr) {
            return i;
        }
    }
    return 0xFF;
}

INCLUDE_RODATA("asm/nonmatchings/821F0", D_800CBBF8);

INCLUDE_RODATA("asm/nonmatchings/821F0", D_800CBC04);

INCLUDE_RODATA("asm/nonmatchings/821F0", D_800CBC18);

INCLUDE_RODATA("asm/nonmatchings/821F0", D_800CBCF8);

INCLUDE_RODATA("asm/nonmatchings/821F0", D_800CBD18);
