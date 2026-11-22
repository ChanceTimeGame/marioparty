#include "leocmd.h"

// libleo leoinquiry.c and leomode_sel.c.

// leoInquiry
void func_800844F0(void) {
    u32 asic_id;
    u32 asic_data;

    osEPiReadIo(D_800EA150, 0x05000540, &asic_id); // ASIC_ID_REG
    if (func_80080E70(0x1B0000, 0) == 0) {
        osEPiReadIo(D_800EA150, 0x05000500, &asic_data); // ASIC_DATA
        if (asic_data & 0x10000) {
            asic_id |= 0x100000;
        }
    }
    LEO_CUR(LEOCmdInquiry)->dev_type = 0;
    LEO_CUR(LEOCmdInquiry)->version = asic_id >> 16;
    LEO_CUR(LEOCmdInquiry)->dev_num = 1;
    LEO_CUR(LEOCmdInquiry)->leo_bios_ver = 0;
    LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_GOOD;
}

// leoMode_sel
void func_800845A0(void) {
    u8 sense;

    if (((sense = func_80080EA8(0x60000, LEO_CUR(LEOCmdModeSelect)->standby_time << 16)) != 0) ||
        ((sense = func_80080EA8(0x70000, LEO_CUR(LEOCmdModeSelect)->sleep_time << 16)) != 0) ||
        ((sense = func_80080EA8(0x150000, LEO_CUR(LEOCmdModeSelect)->led_on_time)) != 0)) {
        LEO_CUR(LEOCmdHeader)->sense_code = sense;
        LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
        return;
    }
    LEO_CUR(LEOCmdHeader)->sense_code = sense;
    LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_GOOD;
}
