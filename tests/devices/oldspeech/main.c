/*
 * narrator.device and printer.device with the requests of 1.x programs.
 *
 * Up to 1.3 a narrator_rb was 70 bytes long and a mouth_rb 74; V37 appended
 * fields, which the device may only use when NDB_NEWIORB is set. Programs also
 * built requests by hand and left mn_Length 0. Only V33 calls are used, so
 * this source, built with -mcrt=nix13, also runs on a real Workbench 1.3: the
 * expected values come from there (Kickstart 34.5, Workbench 1.3.3).
 */

#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <devices/narrator.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>

#define OLD_NARRATOR_SIZE 70
#define OLD_MOUTH_SIZE    74
#define GUARD             0xA5
#define BUF_SIZE          128

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static struct MsgPort port;
static UBYTE voice_buf[BUF_SIZE] __attribute__((aligned(4)));
static UBYTE mouth_buf[BUF_SIZE] __attribute__((aligned(4)));
static UBYTE phonemes[] = "/HEH4LOW.";
static LONG failed = 0;

static void print(const char *s)
{
    LONG len = 0;

    while (s[len])
        len++;
    Write(Output(), (CONST APTR)s, len);
}

static void print_num(LONG num)
{
    char buf[12];
    int i = 11;
    BOOL neg = num < 0;

    if (neg)
        num = -num;
    buf[i] = 0;
    do
    {
        buf[--i] = '0' + num % 10;
        num /= 10;
    } while (num);
    if (neg)
        buf[--i] = '-';
    print(&buf[i]);
}

static void check(const char *name, LONG got, LONG want)
{
    print(got == want ? "OK: " : "FAIL: ");
    print(name);
    print(" = ");
    print_num(got);
    if (got != want)
    {
        print(", expected ");
        print_num(want);
        failed++;
    }
    print("\n");
}

static struct narrator_rb *new_request(UBYTE *buf, UWORD size, UWORD length)
{
    struct narrator_rb *io = (struct narrator_rb *)buf;
    int i;

    for (i = 0; i < BUF_SIZE; i++)
        buf[i] = i < size ? 0 : GUARD;
    io->message.io_Message.mn_Node.ln_Type = NT_MESSAGE;
    io->message.io_Message.mn_ReplyPort = &port;
    io->message.io_Message.mn_Length = length;
    return io;
}

static LONG guard_damage(const UBYTE *buf, UWORD size)
{
    LONG n = 0;
    int i;

    for (i = size; i < BUF_SIZE; i++)
        if (buf[i] != GUARD)
            n++;
    return n;
}

static LONG open_close(const char *device, UWORD length)
{
    struct narrator_rb *io = new_request(voice_buf, OLD_NARRATOR_SIZE, length);
    LONG error = OpenDevice((CONST_STRPTR)device, 0, (struct IORequest *)io, 0);

    if (!error)
        CloseDevice((struct IORequest *)io);
    return error;
}

int main(void)
{
    struct narrator_rb *voice;
    struct narrator_rb *mouth;
    LONG reads = 0;
    LONG error;
    int i;

    port.mp_Node.ln_Type = NT_MSGPORT;
    port.mp_Flags = PA_SIGNAL;
    port.mp_SigBit = AllocSignal(-1);
    port.mp_SigTask = FindTask(NULL);
    port.mp_MsgList.lh_Head = (struct Node *)&port.mp_MsgList.lh_Tail;
    port.mp_MsgList.lh_Tail = NULL;
    port.mp_MsgList.lh_TailPred = (struct Node *)&port.mp_MsgList.lh_Head;

    check("open narrator, mn_Length 0", open_close("narrator.device", 0), 0);

    voice = new_request(voice_buf, OLD_NARRATOR_SIZE, OLD_NARRATOR_SIZE);
    error = OpenDevice((CONST_STRPTR)"narrator.device", 0, (struct IORequest *)voice, 0);
    check("open narrator, 1.x request", error, 0);
    if (error)
        return 20;
    check("bytes changed behind the request", guard_damage(voice_buf, OLD_NARRATOR_SIZE), 0);
    check("rate", voice->rate, 150);
    check("pitch", voice->pitch, 110);
    check("mode", voice->mode, 0);
    check("sex", voice->sex, 0);
    check("volume", voice->volume, 64);
    check("sampfreq", voice->sampfreq, 22200);
    check("mouths", voice->mouths, 0);

    /* a reader is a copy of the opened request, as the RKM example does it */
    mouth = new_request(mouth_buf, OLD_MOUTH_SIZE, OLD_MOUTH_SIZE);
    for (i = 0; i < OLD_NARRATOR_SIZE; i++)
        mouth_buf[i] = voice_buf[i];
    mouth->message.io_Message.mn_Length = OLD_MOUTH_SIZE;
    mouth->message.io_Command = CMD_READ;
    mouth->message.io_Error = 0;
    check("read without a write", DoIO((struct IORequest *)mouth), ND_NoWrite);

    /* volume 0: speaking still needs the audio channels */
    {
        static UBYTE masks[] = { 3, 5, 10, 12 };

        voice->ch_masks = masks;
        voice->nm_masks = sizeof(masks);
    }
    voice->mouths = 1;
    voice->message.io_Command = CMD_WRITE;
    voice->message.io_Data = (APTR)phonemes;
    voice->message.io_Length = sizeof(phonemes) - 1;
    SendIO((struct IORequest *)voice);
    for (;;)
    {
        mouth->message.io_Command = CMD_READ;
        mouth->message.io_Error = 0;
        if (DoIO((struct IORequest *)mouth))
            break;
        if (++reads > 500)
            break;
        if (reads == 1)
            check("first mouth has a shape",
                  mouth_buf[OLD_NARRATOR_SIZE] != 0 || mouth_buf[OLD_NARRATOR_SIZE + 1] != 0, 1);
    }
    check("mouths were read", reads > 0 && reads <= 500, 1);
    check("end of mouths", mouth->message.io_Error, ND_NoWrite);
    check("bytes changed behind the mouth request", guard_damage(mouth_buf, OLD_MOUTH_SIZE), 0);
    check("write", WaitIO((struct IORequest *)voice), 0);
    check("bytes changed behind the request", guard_damage(voice_buf, OLD_NARRATOR_SIZE), 0);

    CloseDevice((struct IORequest *)voice);

    check("open printer, mn_Length 0", open_close("printer.device", 0), 0);

    FreeSignal(port.mp_SigBit);
    print(failed ? "FAILED: oldspeech\n" : "PASS: oldspeech\n");
    return failed ? 20 : 0;
}
