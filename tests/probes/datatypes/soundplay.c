/*
 * Probe (Phase 253): what sound.datatype asks of audio.device - play,
 * change volume and period, repeat, play again, dispose - and the life of the
 * object's process.
 * rdd: time 60
 */
#include "sndplay.h"

static void task(const char *w)
{
    struct Task *t; int pri = 0;
    Forbid(); if ((t = FindTask((STRPTR)"Sound_ObjectHandler"))) pri = t->tc_Node.ln_Pri; Permit();
    probe_s(w); if (t) { probe_s(": handler, priority "); probe_dec(pri); probe_ch('\n'); } else probe_s(": no handler\n");
}

int main(void)
{
    Object *o;
    if (!dt_open() || !record_on()) return 0;
    P_SECTION("once");
    o = snd(ramp(1000, MEMF_CHIP, 3), 1000, 400, 50, 1, TAG_IGNORE, 0); show("made");
    P_LONG("play", trig(o, NULL, STM_PLAY)); Delay(50); show("played");
    P_LONG("again", trig(o, NULL, STM_PLAY)); Delay(50); show("played"); DisposeDTObject(o); Delay(10); show("disposed");
    P_SECTION("changes");
    o = snd(ramp(8000, MEMF_CHIP, 3), 8000, 400, 50, 1, TAG_IGNORE, 0);
    trig(o, NULL, STM_PLAY); Delay(5); show("playing"); sets(o, SDTA_Volume, 20); Delay(5); show("volume"); sets(o, SDTA_Period, 300); Delay(5); show("period");
    sets(o, SDTA_Volume, 99); Delay(5); show("volume 99"); sets(o, SDTA_Volume, 20); Delay(5); show("volume"); sets(o, SDTA_Volume, 20); Delay(5); show("same volume");
    P_LONG("play while playing", trig(o, NULL, STM_PLAY)); Delay(5); show("play"); Delay(80); show("end"); sets(o, SDTA_Volume, 30); Delay(5); show("volume after the end"); DisposeDTObject(o); Delay(10); show("disposed");
    P_SECTION("cycles");
    o = snd(ramp(1000, MEMF_CHIP, 3), 1000, 400, 64, 3, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(50); show("three"); DisposeDTObject(o);
    o = snd(ramp(1000, MEMF_CHIP, 3), 1000, 400, 64, 0, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(50); show("none"); DisposeDTObject(o); Delay(10); show("disposed");
    P_SECTION("dispose while playing");
    o = snd(ramp(8000, MEMF_CHIP, 3), 8000, 400, 64, 3, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(5); show("playing"); DisposeDTObject(o); Delay(10); show("disposed");
    P_SECTION("sample and process");
    {
        struct TagItem t[3]; UBYTE *s, *s2;
        o = snd(s = ramp(8000, MEMF_CHIP, 3), 8000, 400, 50, 1, TAG_IGNORE, 0); task("made"); trig(o, NULL, STM_PLAY); Delay(5); show("playing");
        t[0].ti_Tag = SDTA_Volume; t[0].ti_Data = 10; t[1].ti_Tag = SDTA_Period; t[1].ti_Data = 500; t[2].ti_Tag = TAG_DONE; SetDTAttrsA(o, NULL, NULL, t); Delay(5); show("both");
        sets(o, SDTA_Cycles, 2); Delay(5); show("cycles"); s2 = ramp(3000, MEMF_CHIP, 7); watch = s2; sets(o, SDTA_Sample, (ULONG)s2); Delay(5); show("sample"); sets(o, SDTA_SampleLength, 3000); Delay(5); show("length");
        trig(o, NULL, STM_PLAY); Delay(5); show("played again"); Delay(100); show("end"); task("ended"); DisposeDTObject(o); task("disposed"); P_LONG("the first sample is still allocated", ((ULONG *)s)[-1] == 8008);
    }
    record_off(); dt_close();
    return 0;
}
