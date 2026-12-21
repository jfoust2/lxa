/*
 * filereqcwd.c - an ASL file requester opened without a drawer, as Fred
 * Fish MuchMore (disk 470) opens it: the requester lists the current
 * directory (the drawer "" is the current directory, as for Lock("")).
 * Prints the selected drawer and file.
 */
#include <exec/types.h>
#include <libraries/asl.h>
#include <clib/exec_protos.h>
#include <clib/asl_protos.h>
#include <stdio.h>

struct Library *AslBase = NULL;

int main(void)
{
    struct FileRequester *fr;

    if (!(AslBase = OpenLibrary("asl.library", 37L)))
        return 20;
    if ((fr = (struct FileRequester *)AllocAslRequestTags(ASL_FileRequest,
                ASLFR_TitleText, (ULONG)"Select File", TAG_DONE)))
    {
        if (AslRequest(fr, NULL))
            printf("drawer '%s' file '%s'\n", fr->fr_Drawer, fr->fr_File);
        else
            printf("cancelled\n");
        FreeAslRequest(fr);
    }
    CloseLibrary(AslBase);
    return 0;
}
