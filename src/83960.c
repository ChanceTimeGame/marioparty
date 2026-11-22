#include "common.h"
#include "sdk_leo.h"

// libleo C2 (Reed-Solomon) error correction (leoc2ecc.c, MP2 9A210.c), built with IDO 5.3. Its
// rodata (CC9D0-CCDF0) is the GF(256) tables and func_80082D60's jump table; the 64DD lookup tables
// before it (CC998-CC9D0) are another file's and stay asm data.

typedef struct LEOCmdTestUnitReady {
    /* 0x00 */ LEOCmdHeader header;
    /* 0x0C */ u8 test;
} LEOCmdTestUnitReady;

typedef struct LEOCmdReadCapacity {
    /* 0x00 */ LEOCmdHeader header;
    /* 0x0C */ u32 startLBA;
    /* 0x10 */ u32 endLBA;
    /* 0x14 */ u32 nbytes;
} LEOCmdReadCapacity;

typedef struct LEOCmdModeSelect {
    /* 0x00 */ LEOCmdHeader header;
    /* 0x0C */ u8 page;
    /* 0x0D */ u8 reserve1;
    /* 0x0E */ u8 standby_time;
    /* 0x0F */ u8 sleep_time;
    /* 0x10 */ u32 led_on_time;
} LEOCmdModeSelect;

typedef struct LEOCmdReadTimer {
    /* 0x00 */ LEOCmdHeader header;
    /* 0x0C */ u8 reserve12;
    /* 0x0D */ u8 yearhi;
    /* 0x0E */ u8 yearlo;
    /* 0x0F */ u8 month;
    /* 0x10 */ u8 day;
    /* 0x11 */ u8 hour;
    /* 0x12 */ u8 minute;
    /* 0x13 */ u8 second;
} LEOCmdReadTimer;

#define LEO_CUR(type) ((type*)D_800E87D8)
#define LEO_STATUS_GOOD 0
#define LEO_STATUS_CHECK_CONDITION 2

extern void* D_800E87D8;        // LEOcur_command
extern u16 D_800E87E6;
extern OSPiHandle* D_800EA150;  // LEOPiInfo
extern u8 D_800CBDD0[];         // GF(256) exponent table (doubled)
extern u8 D_800CBECF[];         // = D_800CBDD0 + 0xFF
extern u8 D_800CBFD0[];         // GF(256) logarithm table
extern u16 D_800CBD98[];        // first user lba per disk type
extern u32 D_800CBDA8[];        // capacity in bytes per disk type

// C1 error report of the last read (80BE0.c)
typedef struct LEORwInfo {
    /* 0x00 */ u8* dram;
    /* 0x04 */ u8* c2end;
    /* 0x08 */ u8 errSector[4];
    /* 0x0C */ u8 errNum;
    /* 0x0D */ u8 secBytes;
    /* 0x0E */ u16 blkBytes;
} LEORwInfo;

extern LEORwInfo D_800EA140;
extern u8 D_800E99F8[];          // scratch sector (end) for an out-of-range erasure
extern LEOCmdRead D_800C6450;    // read command template for the system area
extern u8 D_800CC2A0[];          // system-area lbas tried in turn (2)
extern u8 D_800CC2A2[];
typedef struct LEODiskIdBuf {
    /* 0x00 */ u32 words[8];
} LEODiskIdBuf;

extern LEODiskIdBuf D_800E9910; // disk ID read from the system area
extern OSMesgQueue D_800E7A98;
extern u8 D_800CC2B0[];          // RTC field maxima
extern u8 D_800CC2B8[];          // days per month

typedef struct LEOCmdReadDiskId {
    /* 0x00 */ LEOCmdHeader header;
    /* 0x0C */ LEODiskIdBuf* buffer_pointer;
} LEOCmdReadDiskId;

typedef struct LEOCmdLBAConv {
    /* 0x00 */ LEOCmdHeader header;
    /* 0x0C */ u32 lba;
    /* 0x10 */ u32 in;  // bytes (control & 1) or lbas
    /* 0x14 */ u32 out; // lbas (control & 1) or bytes
} LEOCmdLBAConv;

extern u32 D_800E87DC;
extern u32 D_800E87E0;
extern u8 D_800E87E4;            // non-zero once the system area has been read
extern volatile u8 D_800E87E5;
extern s32 D_800EA170;           // current command code
extern OSIoMesg D_800EA158;
extern OSMesgQueue D_800E8748;   // command queue
extern OSMesgQueue D_800E8760;
extern OSMesgQueue D_800E8790;
extern LEOCmdRead D_800C6430;    // system-area read command template
extern u8 D_800CC1F0[];          // system-area lbas
extern void (*D_800C63F0[])(void); // command handlers, by command code

u8 func_80080ADC(u32 asic_cmd);
u8 func_80081280(void);
u8 func_8008128C(void);
void func_800812C0(void);
void func_80081250(void);
void func_80081310(void);
void func_800814D0(void);
u8 func_800842DC(void);
void func_800812DC(void);
void func_800812F8(void);
u16 func_80082D60(void);
u8 func_80085504(u8* rtc);
extern OSThread D_800E7D98;      // read/write thread
extern OSMesgQueue D_800E8778;

u8 func_80080E70(u32 asic_cmd, u32 asic_data);
u8 func_80080EA8(u32 asic_cmd, u32 asic_data);
u8 func_80080FE4(void);
u8 func_80081070(void);
s32 func_80081100(u32 sense);
u8 func_80081210(void);

void func_8008499C(u32 start); // leoRead_common
int func_80083DC4(int a, int b); // GF(256) multiply
int func_80083E08(int a, int b); // GF(256) divide
void func_80082DEC(void);
void func_80082EC0(void);
void func_80083140(void);
void func_80083528(void);
u8 func_80085394(u8* rtc);     // read the RTC (6 bytes)

INCLUDE_RODATA("asm/nonmatchings/83960", D_800CBDD0);

INCLUDE_RODATA("asm/nonmatchings/83960", D_800CBFD0);

// leoC2_Correction: by the number of C1 error sectors
u16 func_80082D60(void) {
    switch (D_800EA140.errNum) {
        case 0:
            break;
        case 1:
            func_80082DEC();
            break;
        case 2:
            func_80082EC0();
            break;
        case 3:
            func_80083140();
            break;
        case 4:
            func_80083528();
            break;
        default:
            return -1;
    }
    return 0;
}

// one erroneous sector: XOR the C2 parity back in
void func_80082DEC(void) {
    u8* p;
    u8* c2;
    u32 n;

    if (D_800EA140.errSector[0] < 0x55) {
        n = D_800EA140.secBytes;
        p = D_800EA140.dram + (D_800EA140.errSector[0] + 1) * n;
        c2 = D_800EA140.c2end;
        do {
            *--p ^= *(c2 -= 4);
        } while (--n != 0);
    }
}

// two erroneous sectors: solve for both from the two C2 syndromes (leoC2_double_ecc)
void func_80082EC0(void) {
    unsigned int s0;
    unsigned int error_k;
    u8* pointer1;
    u8* pointer2;
    unsigned int k;
    unsigned int m;
    unsigned int a;
    unsigned int d;
    unsigned int byte;
    u8* p_s;

    k = 0x58 - D_800EA140.errSector[0];
    m = 0x58 - D_800EA140.errSector[1];
    d = D_800CBDD0[k] ^ D_800CBDD0[m];
    d = D_800CBFD0[func_80083E08(1, d)];
    byte = D_800EA140.secBytes;

    if (D_800EA140.errSector[1] < 0x55) {
        goto c2_2_2;
    }
    pointer2 = D_800E99F8;
    if (D_800EA140.errSector[0] < 0x55) {
        goto c2_2_1;
    }
    return;

c2_2_2:
    pointer2 = &D_800EA140.dram[(D_800EA140.errSector[1] + 1) * byte];
c2_2_1:
    pointer1 = &D_800EA140.dram[(D_800EA140.errSector[0] + 1) * byte];
    p_s = D_800EA140.c2end;

    do {
        p_s -= 4;
        s0 = p_s[0];
        if (s0 != 0) {
            a = D_800CBDD0[m + D_800CBFD0[s0]] ^ p_s[1];
        } else {
            a = p_s[1];
        }
        pointer1--;
        pointer2--;
        if (a != 0) {
            error_k = D_800CBDD0[D_800CBFD0[a] + d];
            *pointer1 ^= error_k;
            *pointer2 ^= error_k ^ s0;
        } else {
            *pointer2 ^= s0;
        }
    } while (--byte != 0);
}

// three erroneous sectors (leoC2_3_ecc)
void func_80083140(void) {
    unsigned int s0;
    unsigned int error_i;
    unsigned int error_j;
    unsigned int error_k;
    u8* pointer1;
    u8* pointer2;
    u8* pointer3;
    unsigned int byte;
    unsigned int ii;
    unsigned int jj;
    unsigned int kk;
    unsigned int c;
    unsigned int f;
    unsigned int o;
    unsigned int b;
    unsigned int d;
    unsigned int h;
    unsigned int a;
    unsigned int e;
    unsigned int g;
    unsigned int p;
    u8* p_s;

    ii = 0x58 - D_800EA140.errSector[0];
    jj = 0x58 - D_800EA140.errSector[1];
    kk = 0x58 - D_800EA140.errSector[2];
    ii = D_800CBDD0[ii];
    jj = D_800CBDD0[jj];
    kk = D_800CBDD0[kk];
    c = func_80083DC4(kk, kk);
    f = func_80083DC4(jj, jj);
    o = func_80083DC4(ii, ii);
    b = c ^ f;
    d = c ^ o;
    h = f ^ o;
    a = func_80083DC4(jj, c) ^ func_80083DC4(kk, f);
    e = func_80083DC4(kk, o) ^ func_80083DC4(ii, c);
    g = func_80083DC4(jj, o) ^ func_80083DC4(ii, f);
    c = jj ^ kk;
    f = kk ^ ii;
    o = ii ^ jj;
    p = a ^ e ^ g;
    p = func_80083E08(1, p);
    a = D_800CBFD0[a];
    b = D_800CBFD0[b];
    c = D_800CBFD0[c];
    d = D_800CBFD0[d];
    e = D_800CBFD0[e];
    f = D_800CBFD0[f];
    g = D_800CBFD0[g];
    h = D_800CBFD0[h];
    o = D_800CBFD0[o];
    p = D_800CBFD0[p];
    byte = D_800EA140.secBytes;
    if (D_800EA140.errSector[2] < 0x55) {
        goto c2_3_3;
    }
    pointer3 = D_800E99F8;
    if (D_800EA140.errSector[1] < 0x55) {
        goto c2_3_2;
    }
    pointer2 = D_800E99F8;
    if (D_800EA140.errSector[0] < 0x55) {
        goto c2_3_1;
    }
    return;

c2_3_3:
    pointer3 = &D_800EA140.dram[(D_800EA140.errSector[2] + 1) * byte];
c2_3_2:
    pointer2 = &D_800EA140.dram[(D_800EA140.errSector[1] + 1) * byte];
c2_3_1:
    pointer1 = &D_800EA140.dram[(D_800EA140.errSector[0] + 1) * byte];
    p_s = D_800EA140.c2end;

    do {
        p_s -= 4;
        s0 = p_s[0];
        if (s0) {
            s0 = D_800CBFD0[s0];
            error_i = D_800CBDD0[s0 + a];
            error_j = D_800CBDD0[s0 + e];
            error_k = D_800CBDD0[s0 + g];
        } else {
            error_i = error_j = error_k = 0;
        }
        s0 = p_s[1];
        if (s0) {
            s0 = D_800CBFD0[s0];
            error_i ^= D_800CBDD0[s0 + b];
            error_j ^= D_800CBDD0[s0 + d];
            error_k ^= D_800CBDD0[s0 + h];
        }
        s0 = p_s[2];
        if (s0) {
            s0 = D_800CBFD0[s0];
            error_i ^= D_800CBDD0[s0 + c];
            error_j ^= D_800CBDD0[s0 + f];
            error_k ^= D_800CBDD0[s0 + o];
        }
        pointer1--;
        pointer2--;
        pointer3--;
        if (error_i) {
            *pointer1 ^= D_800CBDD0[D_800CBFD0[error_i] + p];
        }
        if (error_j) {
            *pointer2 ^= D_800CBDD0[D_800CBFD0[error_j] + p];
        }
        if (error_k) {
            *pointer3 ^= D_800CBDD0[D_800CBFD0[error_k] + p];
        }
    } while (--byte != 0);
}

#define GF_MUL func_80083DC4
#define GF_DIV func_80083E08

// four erroneous sectors (leoC2_4_ecc)
void func_80083528(void) {
    unsigned int s0;
    unsigned int R0;
    unsigned int R1;
    unsigned int R2;
    unsigned int R3;
    u8* pointer1;
    u8* pointer2;
    u8* pointer3;
    u8* pointer4;
    unsigned int aa;
    unsigned int bb;
    unsigned int dd;
    unsigned int ee;
    unsigned int gg;
    unsigned int hh;
    unsigned int pp;
    unsigned int qq;
    unsigned int ll;
    unsigned int ii;
    unsigned int jj;
    unsigned int kk;
    unsigned int byte;
    unsigned int s;
    unsigned int a;
    unsigned int e;
    unsigned int g;
    unsigned int p;
    unsigned int c;
    unsigned int f;
    unsigned int o;
    unsigned int r;
    unsigned int t;
    unsigned int u;
    unsigned int v;
    unsigned int b;
    unsigned int d;
    unsigned int h;
    unsigned int q;
    u8* p_s;

    ii = 0x58 - D_800EA140.errSector[0];
    jj = 0x58 - D_800EA140.errSector[1];
    kk = 0x58 - D_800EA140.errSector[2];
    ll = 0x58 - D_800EA140.errSector[3];

    ii = D_800CBDD0[ii];
    jj = D_800CBDD0[jj];
    kk = D_800CBDD0[kk];
    ll = D_800CBDD0[ll];
    s = D_800CBDD0[0];

    aa = func_80083E08(s, ii);
    bb = func_80083E08(s, jj);
    ee = func_80083E08(s, kk);
    dd = func_80083E08(s, ll);

    a = func_80083DC4(bb, ee);
    e = func_80083DC4(ee, dd);
    g = func_80083DC4(dd, bb);
    p = func_80083DC4(dd, aa);
    c = func_80083DC4(aa, ee);
    f = func_80083DC4(aa, bb);

    b = a ^ e ^ g;
    d = e ^ p ^ c;
    h = p ^ f ^ g;
    q = f ^ a ^ c;
    a = bb ^ ee ^ dd;
    e = ee ^ dd ^ aa;
    g = dd ^ aa ^ bb;
    p = aa ^ bb ^ ee;

    c = func_80083DC4(func_80083DC4(bb, ee), dd);
    f = func_80083DC4(func_80083DC4(ee, dd), aa);
    o = func_80083DC4(func_80083DC4(dd, aa), bb);
    r = func_80083DC4(func_80083DC4(aa, bb), ee);

    s = func_80083DC4(func_80083DC4(func_80083E08(ii, jj) ^ 1, func_80083E08(ii, kk) ^ 1), func_80083E08(ii, ll) ^ 1);
    s = func_80083E08(1, s);
    t = func_80083DC4(func_80083DC4(func_80083E08(jj, ii) ^ 1, func_80083E08(jj, kk) ^ 1), func_80083E08(jj, ll) ^ 1);
    t = func_80083E08(1, t);
    u = func_80083DC4(func_80083DC4(func_80083E08(kk, ii) ^ 1, func_80083E08(kk, jj) ^ 1), func_80083E08(kk, ll) ^ 1);
    u = func_80083E08(1, u);
    v = func_80083DC4(func_80083DC4(func_80083E08(ll, ii) ^ 1, func_80083E08(ll, jj) ^ 1), func_80083E08(ll, kk) ^ 1);
    v = func_80083E08(1, v);

    aa = D_800CBFD0[func_80083DC4(a, s)];
    bb = D_800CBFD0[func_80083DC4(b, s)];
    c = func_80083DC4(c, s);
    ee = D_800CBFD0[func_80083DC4(e, t)];
    dd = D_800CBFD0[func_80083DC4(d, t)];
    f = func_80083DC4(f, t);
    gg = D_800CBFD0[func_80083DC4(g, u)];
    hh = D_800CBFD0[func_80083DC4(h, u)];
    o = func_80083DC4(o, u);
    pp = D_800CBFD0[func_80083DC4(p, v)];
    qq = D_800CBFD0[func_80083DC4(q, v)];
    r = func_80083DC4(r, v);

    s = D_800CBFD0[s];
    c = D_800CBFD0[c];
    t = D_800CBFD0[t];
    f = D_800CBFD0[f];
    u = D_800CBFD0[u];
    o = D_800CBFD0[o];
    v = D_800CBFD0[v];
    r = D_800CBFD0[r];

    byte = D_800EA140.secBytes;

    if (D_800EA140.errSector[3] < 0x55) {
        goto c2_4_4;
    }
    pointer4 = D_800E99F8;
    if (D_800EA140.errSector[2] < 0x55) {
        goto c2_4_3;
    }
    pointer3 = D_800E99F8;
    if (D_800EA140.errSector[1] < 0x55) {
        goto c2_4_2;
    }
    pointer2 = D_800E99F8;
    if (D_800EA140.errSector[0] < 0x55) {
        goto c2_4_1;
    }
    return;

c2_4_4:
    pointer4 = &D_800EA140.dram[(D_800EA140.errSector[3] + 1) * byte];
c2_4_3:
    pointer3 = &D_800EA140.dram[(D_800EA140.errSector[2] + 1) * byte];
c2_4_2:
    pointer2 = &D_800EA140.dram[(D_800EA140.errSector[1] + 1) * byte];
c2_4_1:
    pointer1 = &D_800EA140.dram[(D_800EA140.errSector[0] + 1) * byte];
    p_s = D_800EA140.c2end;

    do {
        p_s -= 4;
        s0 = p_s[0];
        if (!s0) {
            R0 = R1 = R2 = R3 = 0;
        } else {
            s0 = D_800CBFD0[s0];
            R0 = D_800CBDD0[s0 + s];
            R1 = D_800CBDD0[s0 + t];
            R2 = D_800CBDD0[s0 + u];
            R3 = D_800CBDD0[s0 + v];
        }
        s0 = p_s[1];
        if (s0) {
            s0 = D_800CBFD0[s0];
            R0 ^= (!a) ? 0 : D_800CBDD0[s0 + aa];
            R1 ^= (!e) ? 0 : D_800CBDD0[s0 + ee];
            R2 ^= (!g) ? 0 : D_800CBDD0[s0 + gg];
            R3 ^= (!p) ? 0 : D_800CBDD0[s0 + pp];
        }
        s0 = p_s[2];
        if (s0) {
            s0 = D_800CBFD0[s0];
            R0 ^= (!b) ? 0 : D_800CBDD0[s0 + bb];
            R1 ^= (!d) ? 0 : D_800CBDD0[s0 + dd];
            R2 ^= (!h) ? 0 : D_800CBDD0[s0 + hh];
            R3 ^= (!q) ? 0 : D_800CBDD0[s0 + qq];
        }
        s0 = p_s[3];
        if (s0) {
            s0 = D_800CBFD0[s0];
            R0 ^= D_800CBDD0[s0 + c];
            R1 ^= D_800CBDD0[s0 + f];
            R2 ^= D_800CBDD0[s0 + o];
            R3 ^= D_800CBDD0[s0 + r];
        }
        pointer1--;
        pointer2--;
        pointer3--;
        pointer4--;
        if (R0) {
            *pointer1 ^= R0;
        }
        if (R1) {
            *pointer2 ^= R1;
        }
        if (R2) {
            *pointer3 ^= R2;
        }
        if (R3) {
            *pointer4 ^= R3;
        }
    } while (--byte != 0);
}

// GF(256) multiply
int func_80083DC4(int a, int b) {
    if ((a == 0) || (b == 0)) {
        return 0;
    }
    return D_800CBDD0[D_800CBFD0[a] + D_800CBFD0[b]];
}

// GF(256) divide
int func_80083E08(int a, int b) {
    if ((a == 0) || (b == 0)) {
        return 0;
    }
    return D_800CBECF[D_800CBFD0[a] - D_800CBFD0[b]];
}
