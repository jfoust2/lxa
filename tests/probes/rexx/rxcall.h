/*
 * rxcall.h - call an entry of rexxsyslib.library by its offset and keep
 * all result registers and the zero flag.  The entries below are in the include files of
 * ARexx 1.x (rexx/rxslib.i); 3.1's fd file calls them private, but
 * programs of the time use them (Art Department Professional).
 */
#ifndef RXCALL_H
#define RXCALL_H

ULONG rx_in[4], rx_out[5];

#define rx(lvo, a0, a1, d0, d1) \
    (rx_in[0] = (ULONG)(d0), rx_in[1] = (ULONG)(d1), rx_in[2] = (ULONG)(a0), rx_in[3] = (ULONG)(a1), rx_call(lvo))
#define O_D0 rx_out[0]
#define O_D1 rx_out[1]
#define O_A0 rx_out[2]
#define O_A1 rx_out[3]

static __attribute__((noinline)) ULONG rx_call(LONG lvo)
{
    register LONG l __asm("d0") = lvo;
    register struct RxsLib *b __asm("d1") = RexxSysBase;

    __asm volatile(
        "movem.l %%d2-%%d7/%%a2-%%a6,-(%%sp)\n\t"
        "move.l %%d1,%%a6\n\t"
        "lea (%%a6,%%d0.l),%%a5\n\t"
        "movem.l _rx_in,%%d0-%%d1/%%a0-%%a1\n\t"
        "jsr (%%a5)\n\t"
        "seq _rx_out+19\n\t"           /* the zero flag */
        "movem.l %%d0-%%d1/%%a0-%%a1,_rx_out\n\t"
        "movem.l (%%sp)+,%%d2-%%d7/%%a2-%%a6"
        : "+d"(l), "+d"(b) : : "a0", "a1", "cc", "memory");
    return rx_out[0];
}

enum {
    L_ErrorMsg = -96, L_IsSymbol = -102, L_CurrentEnv = -108, L_GetSpace = -114, L_FreeSpace = -120,
    L_AddRsrcNode = -174, L_FindRsrcNode = -180, L_RemRsrcList = -186, L_RemRsrcNode = -192,
    L_OpenPublicPort = -198, L_ClosePublicPort = -204, L_ListNames = -210, L_ClearMem = -216,
    L_InitList = -222, L_InitPort = -228, L_FreePort = -234, L_CmpString = -240, L_StcToken = -246,
    L_StrcmpN = -252, L_StrcmpU = -258, L_StrcpyA = -264, L_StrcpyN = -270, L_StrcpyU = -276,
    L_StrflipN = -282, L_Strlen = -288, L_ToUpper = -294, L_CVa2i = -300, L_CVi2a = -306,
    L_CVi2arg = -312, L_CVi2az = -318, L_CVc2x = -324, L_CVx2c = -330, L_OpenF = -336, L_CloseF = -342,
    L_ReadStr = -348, L_ReadF = -354, L_WriteF = -360, L_SeekF = -366, L_QueueF = -372, L_StackF = -378,
    L_ExistF = -384, L_DOSCommand = -390, L_DOSRead = -396, L_DOSWrite = -402, L_CreateDOSPkt = -408,
    L_DeleteDOSPkt = -414, L_FindDevice = -432, L_AddClipNode = -438, L_RemClipNode = -444, L_CVs2i = -474
};

static void p_hexbuf(const char *label, const UBYTE *b, int n)
{
    int i;
    probe_s(label);
    for (i = 0; i < n; i++)
        probe_hex(b[i], 2);
    probe_ch('\n');
}
#endif
