/*
 * lxa_missing.c - log of what programs asked for and did not get
 *
 * One record per (kind, name, a, b) with a hit count and the task that
 * asked first.  The first hit is logged, a summary goes to lxa.log at the
 * end of the run, and lxa_get_missing_log() hands the records to tests and
 * pylxa.  It helps to build an application's install folder: run it, read
 * what it was missing, supply it, run again.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lxa_missing.h"
#include "util.h"

#define MAX_MISSING_ENTRIES 256

static lxa_missing_entry_t s_entries[MAX_MISSING_ENTRIES];
static int s_count = 0;
static int s_dropped = 0;

void lxa_missing_reset(void)
{
    s_count = 0;
    s_dropped = 0;
}

void lxa_missing_describe(const lxa_missing_entry_t *e, char *buf, int len)
{
    switch (e->kind)
    {
        case LXA_MISSING_LIBRARY:
            if (e->a)
                snprintf(buf, len, "library %s (version %ld) not found", e->name, e->a);
            else
                snprintf(buf, len, "library %s not found", e->name);
            break;
        case LXA_MISSING_LIBRARY_OLD:
            snprintf(buf, len, "library %s is version %ld, version %ld wanted", e->name, e->b, e->a);
            break;
        case LXA_MISSING_LIBRARY_REFUSED:
            snprintf(buf, len, "library %s found but refused to open", e->name);
            break;
        case LXA_MISSING_LIBRARY_BAD:
            snprintf(buf, len, "library %s: the file is not a library (no RomTag)", e->name);
            break;
        case LXA_MISSING_DEVICE:
            snprintf(buf, len, "device %s not found", e->name);
            break;
        case LXA_MISSING_DEVICE_REFUSED:
            snprintf(buf, len, "device %s unit %ld refused to open (error %ld)", e->name, e->a, e->b);
            break;
        case LXA_MISSING_FONT:
            snprintf(buf, len, "font %s size %ld not found", e->name, e->a);
            break;
        case LXA_MISSING_FONT_SIZE:
            snprintf(buf, len, "font %s size %ld not found, size %ld used", e->name, e->a, e->b);
            break;
        case LXA_MISSING_VOLUME:
            snprintf(buf, len, "volume or assign %s: not found", e->name);
            break;
        default:
            snprintf(buf, len, "%s (kind %d)", e->name, e->kind);
            break;
    }
}

void lxa_missing_record(int kind, const char *name, long a, long b, const char *task)
{
    int i;

    if (!name)
        name = "";
    for (i = 0; i < s_count; i++)
    {
        lxa_missing_entry_t *e = &s_entries[i];
        if (e->kind == kind && e->a == a && e->b == b && strcasecmp(e->name, name) == 0)
        {
            e->count++;
            return;
        }
    }
    if (s_count < MAX_MISSING_ENTRIES)
    {
        lxa_missing_entry_t *e = &s_entries[s_count++];
        char what[200];

        e->kind = kind;
        snprintf(e->name, sizeof(e->name), "%s", name);
        e->a = a;
        e->b = b;
        snprintf(e->first_task, sizeof(e->first_task), "%s", task ? task : "");
        e->count = 1;
        lxa_missing_describe(e, what, sizeof(what));
        LPRINTF(LOG_WARNING, "lxa: MISSING %s (asked by '%s')\n", what, e->first_task);
    }
    else
        s_dropped++;
}

int lxa_missing_get(lxa_missing_entry_t *out, int max)
{
    int i;

    if (out)
        for (i = 0; i < s_count && i < max; i++)
            out[i] = s_entries[i];
    return s_count;
}

const char *lxa_missing_kind_name(int kind)
{
    static const char *const names[] = { "?", "library", "library-version", "library-refused",
                                         "not-a-library", "device", "device-unit", "font",
                                         "font-size", "volume" };
    return (kind > 0 && kind <= LXA_MISSING_VOLUME) ? names[kind] : names[0];
}

static void json_string(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++)
    {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\')
            fprintf(f, "\\%c", c);
        else if (c < 0x20 || c >= 0x7f)
            fprintf(f, "\\u%04x", c);   /* Amiga names are Latin-1 */
        else
            fputc(c, f);
    }
    fputc('"', f);
}

int lxa_missing_write_json(const char *path)
{
    FILE *f = fopen(path, "w");
    char what[200];
    int i;

    if (!f)
        return -1;
    fprintf(f, "{\n  \"schema\": \"lxa-missing/1\",\n  \"missing\": [");
    for (i = 0; i < s_count; i++)
    {
        const lxa_missing_entry_t *e = &s_entries[i];
        lxa_missing_describe(e, what, sizeof(what));
        fprintf(f, "%s\n    {\"kind\": \"%s\", \"name\": ", i ? "," : "", lxa_missing_kind_name(e->kind));
        json_string(f, e->name);
        fprintf(f, ", \"a\": %ld, \"b\": %ld, \"count\": %d, \"task\": ", e->a, e->b, e->count);
        json_string(f, e->first_task);
        fprintf(f, ", \"text\": ");
        json_string(f, what);
        fputc('}', f);
    }
    fprintf(f, "%s]\n}\n", s_count ? "\n  " : "");
    return fclose(f) == 0 ? 0 : -1;
}

void lxa_missing_write_env(void)
{
    const char *path = getenv("LXA_MISSING_JSON");

    if (path && *path && lxa_missing_write_json(path) != 0)
        LPRINTF(LOG_WARNING, "lxa: cannot write LXA_MISSING_JSON file '%s'\n", path);
}

void lxa_missing_summary(void)
{
    int i;
    char what[200];

    if (!s_count)
        return;
    LPRINTF(LOG_INFO, "lxa: %d thing(s) the programs asked for were missing:\n", s_count);
    for (i = 0; i < s_count; i++)
    {
        lxa_missing_describe(&s_entries[i], what, sizeof(what));
        LPRINTF(LOG_INFO, "lxa:   %5d x %s (first asked by '%s')\n", s_entries[i].count, what,
                s_entries[i].first_task);
    }
    if (s_dropped)
        LPRINTF(LOG_INFO, "lxa:   (%d further records dropped)\n", s_dropped);
}
