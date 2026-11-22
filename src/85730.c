#include "leocmd.h"

// libleo leorezero.c

// leoRezero
void func_80084B30(void) {
    u8 retry = 8;
    u8 sense;

    do {
        if ((sense = func_80080FE4()) == 0) {
            D_800E87F0.cylinder = 0;
            D_800E87F0.head = 0;
            D_800E87F0.zone = 0;
            LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_GOOD;
            return;
        }
        if (func_80081100(sense) != 0) {
            break;
        }
    } while (retry--);
    LEO_CUR(LEOCmdHeader)->sense_code = sense;
    LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
}
