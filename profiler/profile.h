#pragma once
/* =========================================================================
   profiler.h - flat section profiler built on ReadCPUTimer().

   Usage:
       Profiler P = {0};
       ProfBegin(&P, "Read");   ReadFile();   ProfEnd(&P);
       ProfBegin(&P, "Parse");  Parse();      ProfEnd(&P);
       ...
       ProfPrint(&P);

   Rules:
   - Sections are flat. ProfBegin while a section is already open is an
     error and is ignored (the open section keeps running).
   - Names must be string literals or otherwise outlive the profiler.
   - Percentages are relative to the summed time of all sections.
   - On this machine ReadCPUTimer() ticks at 1 GHz, so 1 tick = 1 ns.
   - Compile with -DPROFILER=0 to turn every call into a no-op.
   ========================================================================= */

#ifndef PROFILER
#define PROFILER 1
#endif

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef PROF_U64_DEFINED
#define PROF_U64_DEFINED
typedef uint64_t u64;
typedef uint32_t u32;
#endif

#include "platform_metrics.c"

#if defined(__GNUC__) || defined(__clang__)
#define PROF_UNUSED __attribute__((unused))
#else
#define PROF_UNUSED
#endif

#define PROF_MAX_ANCHORS 32

typedef struct {
    const char *Name;
    u64 Ticks;
    u64 Hits;
} ProfAnchor;

typedef struct {
    ProfAnchor Anchors[PROF_MAX_ANCHORS];
    u32 Count;
    int Open;
    u32 OpenId;
    u64 OpenStart;
    u64 Total;
} Profiler;

#if PROFILER

/* Look up an anchor by name, appending it if it is new.
   Returns its index, or PROF_MAX_ANCHORS if the table is full. */
static u32 PROF_UNUSED ProfAnchorFor(Profiler *P, const char *Name) {
    for (u32 i = 0; i < P->Count; i++) {
        if (strcmp(P->Anchors[i].Name, Name) == 0) return i;
    }
    if (P->Count >= PROF_MAX_ANCHORS) return PROF_MAX_ANCHORS;
    u32 i = P->Count++;
    P->Anchors[i].Name = Name;
    P->Anchors[i].Ticks = 0;
    P->Anchors[i].Hits = 0;
    return i;
}

static void PROF_UNUSED ProfBegin(Profiler *P, const char *Name) {
    if (P->Open) {
        fprintf(stderr, "profiler: ProfBegin(\"%s\") while \"%s\" is still open\n",
                Name, P->Anchors[P->OpenId].Name);
        return;
    }
    u32 Id = ProfAnchorFor(P, Name);
    if (Id >= PROF_MAX_ANCHORS) {
        fprintf(stderr, "profiler: anchor table full, ignoring \"%s\"\n", Name);
        return;
    }
    P->OpenId = Id;
    P->OpenStart = ReadCPUTimer();
    P->Open = 1;
}

static void PROF_UNUSED ProfEnd(Profiler *P) {
    if (!P->Open) {
        fprintf(stderr, "profiler: ProfEnd() with no open section\n");
        return;
    }
    u64 Delta = ReadCPUTimer() - P->OpenStart;
    ProfAnchor *A = &P->Anchors[P->OpenId];
    A->Ticks += Delta;
    A->Hits++;
    P->Total += Delta;
    P->Open = 0;
}

static void PROF_UNUSED ProfReset(Profiler *P) {
    memset(P, 0, sizeof(*P));
}

static void PROF_UNUSED ProfPrint(const Profiler *P) {
    if (P->Total == 0) {
        printf("No profiler data to print.\n");
        return;
    }
    printf("Profiler Results:\n");
    for (u32 i = 0; i < P->Count; i++) {
        const ProfAnchor *A = &P->Anchors[i];
        printf("%s: %llu (%.2f%%)\n", A->Name,
               (unsigned long long)A->Ticks,
               100.0 * (double)A->Ticks / (double)P->Total);
    }
    printf("Total: %llu\n", (unsigned long long)P->Total);
}

#else

#define ProfBegin(P, Name) ((void)0)
#define ProfEnd(P)         ((void)0)
#define ProfReset(P)       ((void)0)
#define ProfPrint(P)       ((void)0)

#endif
