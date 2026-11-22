#include "leocmd.h"

// libleo leocmdex.c: the command thread (leomain) and leoRead_system_area.

extern volatile u16 D_800E87E6; // transfer mode flags

INCLUDE_RODATA("asm/nonmatchings/84A60", D_800CC1F0);

#ifdef NON_MATCHING
// leomain: the 64DD command thread (OoT's C; IDO 5.3 lays the attention-error block after the
// drive-flag switch and keeps 43 in s3)
void func_80083E60(void* arg) {
    u32 stat;
    u32 sense;

    ((u8*)&D_800E87FC)[0] = *(vu8*)0xA0000010;
    ((u8*)&D_800E87FC)[1] = *(vu8*)0xA0000090;
    ((u8*)&D_800E87FC)[2] = *(vu8*)0xA0000110;
    ((u8*)&D_800E87FC)[3] = *(vu8*)0xA0000190;
    D_800E87E0 = 0;
    D_800E87DC = 0;
    D_800E87E4 = 0;
    D_800E87E5 = 0;
    func_80081310();
    D_800EA150 = osLeoDiskInit();
    D_800EA158.hdr.pri = OS_MESG_PRI_HIGH;
    D_800EA158.hdr.retQueue = &D_800E8790;
    osEPiReadIo(D_800EA150, 0x05000508, &stat); // ASIC_STATUS
    if (!(stat & 0x400000) && (stat & 0x6800000)) {
        func_80081250();
    }

    while (TRUE) {
        osRecvMesg(&D_800E8748, (OSMesg*)&D_800E87D8, OS_MESG_BLOCK);
        D_800EA170 = LEO_CUR(LEOCmdHeader)->command;
        if (LEO_CUR(LEOCmdHeader)->command == 0) { // clear queue
            func_80081250();
            osRecvMesg(&D_800E8760, NULL, OS_MESG_NOBLOCK);
            continue;
        }

        sense = func_80080ADC(0x10001);
        stat = func_80081280();

        do {
            if (stat == 0) {
                if (sense == 0) {
                    continue;
                }
            } else {
                switch (sense) {
                    case 3:
                    case 37:
                    case 41:
                    case 43:
                        break;
                    case 49:
                        if (func_8008128C() == 43) {
                            sense = 43;
                        }
                        break;
                    default:
                        sense = func_8008128C();
                }
            }

            switch (sense) {
                case 47:
                    switch (LEO_CUR(LEOCmdHeader)->command) {
                        case 2:
                        case 8:
                        case 11:
                        case 12:
                        case 13:
                        case 14:
                        case 15:
                            continue;
                    }
                    break;
                case 49:
                    switch (LEO_CUR(LEOCmdHeader)->command) {
                        case 2:
                        case 11:
                        case 13:
                        case 14:
                        case 15:
                            continue;
                        default:
                            sense = 42;
                    }
                    break;
                case 43:
                    switch (LEO_CUR(LEOCmdHeader)->command) {
                        case 15:
                            func_800812C0();
                            // fallthrough
                        case 2:
                        case 13:
                        case 14:
                            continue;
                    }
                    break;
                default:
                    break;
            }

            if (LEO_CUR(LEOCmdHeader)->command == 3) { // test unit ready
                LEO_CUR(LEOCmdTestUnitReady)->test = func_80081210();
            }
            LEO_CUR(LEOCmdHeader)->sense_code = sense;
            LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
            goto done;
        } while (0);

        if (D_800E87E4 == 0) {
            switch (LEO_CUR(LEOCmdHeader)->command) {
                case 2:
                case 3:
                case 8:
                case 11:
                case 13:
                case 14:
                case 15:
                    break;
                default:
                    // commands that need the system area: read it first
                    if (D_800E87FC == 0) {
                        osEPiReadIo(D_800EA150, 0x05000540, &stat); // ASIC_ID_REG
                        if ((stat & 0x70000) != 0x40000) {
                            while (TRUE) {
                            }
                        }
                    }
                    if (func_800842DC() != 0) {
                        LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
                        goto done;
                    }
                    if ((LEO_CUR(LEOCmdHeader)->sense_code = func_80080E70(0xB0001, D_800E7B00[5] << 16)) != 0) {
                        LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
                        goto done;
                    }
                    if ((D_800E7B00[5] & 0xF0) != 0x10) {
                        goto bad_disk;
                    }
                    D_800E87E8 = D_800E7B00[5] & 0xF;
                    if (D_800E87E8 >= 7) {
                    bad_disk:
                        LEO_CUR(LEOCmdHeader)->sense_code = 0xB;
                        LEO_CUR(LEOCmdHeader)->status = LEO_STATUS_CHECK_CONDITION;
                        goto done;
                    }
                    D_800E87E4 = -1;
            }
        }
        D_800C63F0[LEO_CUR(LEOCmdHeader)->command]();

    done:
        if (LEO_CUR(LEOCmdHeader)->control & 0x80) {
            osSendMesg(LEO_CUR(LEOCmdHeader)->post, (OSMesg)(s32)LEO_CUR(LEOCmdHeader)->sense_code,
                       OS_MESG_BLOCK);
        }
        if (D_800E87E5 != 0) {
            func_800814D0();
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/84A60", func_80083E60);
#endif

// leoRead_system_area: read the disk's system area into D_800E7B00, retrying
u8 func_800842DC(void) {
    LEOCmdRead tmp;
    void* saved;
    u32 retry;
    s32 phase;

    saved = D_800E87D8;
    D_800E87D8 = &tmp;
    phase = 0;
    retry = 0;
    while (TRUE) {
        D_800E87E8 = 0;
        D_800E7B00[8] = 0;
        D_800E87E6 = 0x3000;
        tmp = D_800C6430;
        tmp.buff_ptr = D_800E7B00;
        if (phase == 0) {
            func_8008499C(0);
            switch (tmp.header.sense_code) {
                case 0:
                    do {
                    } while (D_800E87FC != 0);
                    retry = 0;
                    phase--;
                    continue;
                case 0x17:
                    do {
                    } while (D_800E87FC == 0);
                    retry = 0;
                    phase--;
                    continue;
            }
        } else {
            tmp.lba = D_800CC1F0[retry & 3];
            if (D_800E87FC == 0) {
                tmp.lba += 2;
            }
            func_8008499C(0);
            if (tmp.header.status == LEO_STATUS_GOOD) {
                do {
                } while (*(u32*)D_800E7B00 != D_800E87FC);
                goto end;
            }
        }
    retry_check:
        if (func_80081100(tmp.header.sense_code) != 0) {
            break;
        }
        if (retry++ >= 0x40U) {
            break;
        }
        if ((retry & 7) == 0) {
            if ((tmp.header.sense_code = func_80080E70(0x30001, 0)) == 0) {
                continue;
            }
            goto retry_check;
        }
    }
end:
    D_800E87D8 = saved;
    LEO_CUR(LEOCmdHeader)->sense_code = tmp.header.sense_code;
    return LEO_CUR(LEOCmdHeader)->sense_code;
}
