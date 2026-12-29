/*
 * Plays tones through audio.device and through the sound registers, for
 * the host's mixer (lxa_audio.c).  tests/drivers/audio_gtest.cpp records
 * the sound and checks pitch, loudness, side and length of each.  A
 * recording of the same program on an emulated A4000 with AmigaOS 3.1 has
 * the same pitches and sides, and the sounds begin and change alike.
 *
 * The waves are 32 samples long: period 224 is 494.8 Hz on a PAL machine.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/audio.h>
#include <hardware/custom.h>
#include <hardware/dmabits.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/alib_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static volatile struct Custom *const custom = (volatile struct Custom *)0xdff000;

static void set(struct IOAudio *io, BYTE *wave, UWORD period, UWORD volume, UWORD cycles)
{
    io->ioa_Request.io_Command = CMD_WRITE;
    io->ioa_Request.io_Flags = ADIOF_PERVOL;
    io->ioa_Data = (UBYTE *)wave;
    io->ioa_Length = 32;
    io->ioa_Period = period;
    io->ioa_Volume = volume;
    io->ioa_Cycles = cycles;
}

int main(void)
{
    static UBYTE map[] = { 1, 2, 4, 8 };
    BYTE *wave = AllocMem(32, MEMF_CHIP | MEMF_CLEAR);
    struct MsgPort *port = CreateMsgPort();
    struct IOAudio *io = (struct IOAudio *)CreateIORequest(port, sizeof(struct IOAudio));
    struct IOAudio *two = (struct IOAudio *)CreateIORequest(port, sizeof(struct IOAudio));
    struct IOAudio *ctl = (struct IOAudio *)CreateIORequest(port, sizeof(struct IOAudio));
    int i;

    for (i = 0; i < 32; i++)
        wave[i] = i < 16 ? 100 : -100;
    io->ioa_Request.io_Message.mn_Node.ln_Pri = 0;
    io->ioa_Data = map;
    io->ioa_Length = sizeof(map);
    if (OpenDevice((STRPTR)"audio.device", 0, (struct IORequest *)io, 0))
        return 20;
    *two = *io;
    *ctl = *io;

    /* 0.5 s left, 494.8 Hz */
    set(io, wave, 224, 64, 247);
    BeginIO((struct IORequest *)io);
    WaitIO((struct IORequest *)io);
    Delay(25);

    /* two sounds without a gap: 0.25 s each, an octave apart */
    set(io, wave, 448, 64, 62);
    set(two, wave, 224, 64, 124);
    BeginIO((struct IORequest *)io);
    BeginIO((struct IORequest *)two);
    WaitIO((struct IORequest *)io);
    WaitIO((struct IORequest *)two);
    Delay(25);

    /* an endless sound: half as loud and an octave higher after 0.5 s */
    set(io, wave, 448, 64, 0);
    BeginIO((struct IORequest *)io);
    Delay(25);
    ctl->ioa_Request.io_Command = ADCMD_PERVOL;
    ctl->ioa_Request.io_Flags = ADIOF_PERVOL;
    ctl->ioa_Period = 224;
    ctl->ioa_Volume = 32;
    DoIO((struct IORequest *)ctl);
    Delay(25);
    AbortIO((struct IORequest *)io);
    WaitIO((struct IORequest *)io);
    Delay(25);

    /* the registers of the second voice: 0.5 s right */
    custom->aud[1].ac_ptr = (UWORD *)wave;
    custom->aud[1].ac_len = 16;
    custom->aud[1].ac_per = 336;
    custom->aud[1].ac_vol = 64;
    custom->dmacon = DMAF_SETCLR | DMAF_AUD1;
    Delay(25);
    custom->dmacon = DMAF_AUD1;
    custom->aud[1].ac_vol = 0;
    Delay(10);

    CloseDevice((struct IORequest *)io);
    DeleteIORequest(ctl);
    DeleteIORequest(two);
    DeleteIORequest(io);
    DeleteMsgPort(port);
    FreeMem(wave, 32);
    PutStr((STRPTR)"done\n");
    return 0;
}
