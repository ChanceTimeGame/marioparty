#include "leocmd.h"

// libleo: leoTest_unit_rdy and the lba/byte conversion command.

// leoTest_unit_rdy
void func_80084C90(void) {
    LEO_CUR(LEOCmdTestUnitReady)->test = func_80081210();
    LEO_CUR(LEOCmdHeader)->sense_code = 0;
    LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_GOOD;
}

// leoTranslate: leoByte_to_lba / leoLba_to_byte as a command (control & 1: bytes to lbas)
void func_80084CD0(void) {
    u32 lba;
    u32 bytes;
    u32 count;
    u32 byte_p_blk;
    u16 zone;
    u16 vzone;
    u8 flag;

    if (LEO_CUR(LEOCmdLBAConv)->lba >= 0x10C4) {
        LEO_CUR(LEOCmdHeader)->sense_code = 0x20;
        LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
        return;
    }
    lba = LEO_CUR(LEOCmdLBAConv)->lba + 0x18;
    count = 0;
    bytes = 0;
    flag = vzone = 1;
    if (LEO_CUR(LEOCmdHeader)->control & 1) {
        bytes = LEO_CUR(LEOCmdLBAConv)->in;
        while (bytes != 0) {
            if (flag || (D_800CBC18[D_800E87E8][vzone] == lba)) {
                vzone = func_800817E4(lba);
                zone = D_800CBD18[D_800E87E8][vzone];
                if (zone >= 8) {
                    zone -= 7;
                }
                byte_p_blk = D_800CBC04[zone];
            }
            if (bytes < byte_p_blk) {
                bytes = 0;
            } else {
                bytes -= byte_p_blk;
            }
            count++;
            lba++;
            if ((bytes != 0) && (lba >= 0x10DC)) {
                LEO_CUR(LEOCmdHeader)->sense_code = 0x20;
                LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
                return;
            }
            flag = FALSE;
        }
        LEO_CUR(LEOCmdLBAConv)->out = count;
    } else {
        count = LEO_CUR(LEOCmdLBAConv)->in;
        while (count != 0) {
            if (flag || (D_800CBC18[D_800E87E8][vzone] == lba)) {
                vzone = func_800817E4(lba);
                zone = D_800CBD18[D_800E87E8][vzone];
                if (zone >= 8) {
                    zone -= 7;
                }
                byte_p_blk = D_800CBC04[zone];
            }
            bytes += byte_p_blk;
            count--;
            lba++;
            if ((count != 0) && (lba >= 0x10DC)) {
                LEO_CUR(LEOCmdHeader)->sense_code = 0x20;
                LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
                return;
            }
            flag = FALSE;
        }
        LEO_CUR(LEOCmdLBAConv)->out = bytes;
    }
    LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_GOOD;
}

