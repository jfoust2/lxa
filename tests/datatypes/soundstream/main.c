/*
 * sound.datatype: streams (SDTA_Continuous) as the published documentation
 * describes them, and a file with a sample rate of 0.
 *
 * Not compared with AmigaOS 3.1: there the first two buffers of a stream are
 * uninitialised memory and the signal for the next buffer never comes, and
 * the file makes 8svx.datatype divide by zero (Phase 253).
 */
#include "../../probes/datatypes/sndplay.h"

static int failed;

static void check(const char *what, int ok)
{
    probe_s(ok ? "PASS: " : "FAIL: "); probe_s(what); probe_ch('\n');
    if (!ok) failed = 1;
}

static int signalled(void) { return (SetSignal(0, 1L << sig) & (1L << sig)) != 0; }

/* was a buffer played that begins 0, step, 2 * step? */
static int played(int step)
{
    int i;
    for (i = 0; i < nrec; i++)
        if (recs[i].cmd == CMD_WRITE && recs[i].data[0] == 0 && recs[i].data[1] == step && recs[i].data[2] == 2 * step)
            return 1;
    return 0;
}

static int first_write(void)
{
    int i;
    for (i = 0; i < nrec; i++)
        if (recs[i].cmd == CMD_WRITE)
            return i;
    return 63;
}

int main(void)
{
    UBYTE *s[3];
    Object *o;
    ULONG v = 0;
    int i;

    if (!dt_open() || !record_on()) return 20;
    for (i = 0; i < 3; i++) s[i] = ramp(20000, MEMF_ANY, i + 3);

    o = snd(s[0], 20000, 200, 0, 1, SDTA_Continuous, TRUE);
    check("object", o != NULL);
    if (!o) return 20;
    check("play", trig(o, NULL, STM_PLAY) == 1);
    Delay(5);
    check("the stream begins with the first buffer", recs[first_write()].data[1] == 3);
    check("no signal while there is data", !signalled());
    Delay(50);                          /* 20000 samples take 56 ticks; two parts are queued */
    check("signal for the next buffer", signalled());
    nrec = 0;
    sets(o, SDTA_Sample, (ULONG)s[1]);
    Delay(60);
    check("second buffer", played(4));
    check("signal again", signalled());
    nrec = 0;
    Delay(60);
    check("silence without data", nrec > 0 && !played(3) && !played(4) && !played(5));
    check("no signal without data", !signalled());
    sets(o, SDTA_Sample, (ULONG)s[2]);
    Delay(60);
    check("third buffer", played(5));
    check("its signal", signalled());
    DisposeDTObject(o);
    check("the process is gone", FindTask((STRPTR)"Sound_ObjectHandler") == NULL);

    svx("RAM:norate", 40, 0, 0, 0, 1, 0, 0x10000, 40, 0);
    o = NewDTObjectA((APTR)"RAM:norate", NULL);
    check("a rate of 0 loads", o != NULL);
    if (o) { get1(o, SDTA_Period, &v); check("with the default period", v == 394); DisposeDTObject(o); }
    DeleteFile((STRPTR)"RAM:norate");
    record_off(); dt_close();
    return failed ? 20 : 0;
}
