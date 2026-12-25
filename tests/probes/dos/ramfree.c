/*
 * Probe: Info() of RAM: (Fish 508 DirWork shows "0 Bytes Free" on 3.1).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

int main(void)
{
    struct InfoData *id = AllocMem(sizeof(*id), MEMF_PUBLIC | MEMF_CLEAR);
    BPTR l = Lock("RAM:", ACCESS_READ);

    if (!id || !l)
        return 20;
    P_BOOL("Info", Info(l, id) != 0);
    P_BOOL("full (NumBlocks == NumBlocksUsed)", id->id_NumBlocks == id->id_NumBlocksUsed);
    P_BOOL("some blocks used", id->id_NumBlocksUsed > 0);
    P_LONG("BytesPerBlock", id->id_BytesPerBlock);
    P_LONG("DiskState", id->id_DiskState);
    P_HEX("DiskType", id->id_DiskType);
    P_LONG("UnitNumber", id->id_UnitNumber);
    P_LONG("NumSoftErrors", id->id_NumSoftErrors);
    P_BOOL("InUse", id->id_InUse != 0);
    UnLock(l);
    FreeMem(id, sizeof(*id));
    return 0;
}
