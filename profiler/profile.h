#pragma once
/* =========================================================================
    Profiler - A simple hierarchical CPU profiler for C/C++.
    Provides functions to mark the beginning and end of code sections, and collects timing data for each section, including self time, child time, and hit counts.
    
    Usage:
        Profiler P = {0};
        ProfBegin(&P, "Main");
        // ... code to profile ...
        ProfEnd(&P);
        ProfPrint(&P);

    Rulea of thumb:
        - Use ProfBegin and ProfEnd to mark code sections.
        - Avoid calling ProfEnd without a matching ProfBegin.
        - Keep the number of anchors and depth within defined limits (PROF_MAX_ANCHORS, PROF_MAX_DEPTH).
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
#define PROF_MAX_DEPTH 32

typedef struct {
    const char *Name;
    u64 SelfTicks; // Time spent in this section, excluding children.
    u64 ChildTicks; // Time spent in child sections.
    u64 Hits;
    int ParentId; // Index of parent anchor, or -1 if none.
    u32 Depth; // 0 for top-level sections, 1 for children, etc.
} ProfAnchor;

typedef struct {
    u32 ID;
    u64 Start;
    u64 ChildTicks;
} ProfOpen;

typedef struct {
    ProfAnchor Anchors[PROF_MAX_ANCHORS];
    u32 Count;
    ProfOpen OpenStack[PROF_MAX_DEPTH];
    u32 Depth;
    u32 SkippedDepth; // Depth at which profiling is skipped due to exceeding max depth.
    u64 RootTicks; // Total ticks for the root section (sum of all top-level sections).
} Profiler;

#if PROFILER

/* Look up an anchor by name, appending it if it is new.
   Returns its index, or PROF_MAX_ANCHORS if the table is full. */
static u32 PROF_UNUSED ProfAnchorFor(Profiler *P, const char *Name, int ParentId, u32 Depth) {
    for (u32 i = 0; i < P->Count; i++) {
        if (P->Anchors[i].ParentId == ParentId && strcmp(P->Anchors[i].Name, Name) == 0) return i;
    }
    if (P->Count >= PROF_MAX_ANCHORS) return PROF_MAX_ANCHORS;

    u32 i = P->Count++;
    P->Anchors[i].Name = Name;
    P->Anchors[i].SelfTicks = 0;
    P->Anchors[i].ChildTicks = 0;
    P->Anchors[i].Hits = 0;
    P->Anchors[i].ParentId = ParentId;
    P->Anchors[i].Depth = Depth;
    return i;
}

static void PROF_UNUSED ProfBegin(Profiler *P, const char *Name) {
    if (P->Depth >= PROF_MAX_DEPTH) {
        P->SkippedDepth += 1;
        return;
    }
    u32 id = PROF_MAX_ANCHORS;
     if (P->Depth == 0 ) {
        id = ProfAnchorFor(P, Name, -1, 0);
    } else { 
        u32 Parent = P->OpenStack[P->Depth - 1].ID;
        if (Parent < PROF_MAX_ANCHORS) {
        id = ProfAnchorFor(P, Name, (int)Parent, P->Depth);
    }
    
}
    P->OpenStack[P->Depth].ID = id;
    P->OpenStack[P->Depth].Start = ReadCPUTimer();
    P->OpenStack[P->Depth].ChildTicks = 0;
    P->Depth++;
    
}

static void PROF_UNUSED ProfEnd(Profiler *P) {
    if (P->SkippedDepth > 0) {
        P->SkippedDepth -= 1;
        return;
    }
    if (P->Depth == 0) {
        fprintf(stderr, "Profiler error: ProfEnd called without matching ProfBegin\n");
        return;
    }
    // Pop the open section from the stack
    P->Depth--;
    ProfOpen *Frame = &P->OpenStack[P->Depth];
    u64 inclusiveTicks = ReadCPUTimer() - Frame->Start;
    // if there is a parent frame left on the stack, add the inclusive ticks to its child ticks 
    if (P->Depth > 0) {
        P->OpenStack[P->Depth - 1].ChildTicks += inclusiveTicks;
    } else {
        P->RootTicks += inclusiveTicks;
    }
    if (Frame->ID < PROF_MAX_ANCHORS) {
        ProfAnchor *A = &P->Anchors[P->OpenStack[P->Depth].ID];
        A->SelfTicks += inclusiveTicks - P->OpenStack[P->Depth].ChildTicks;
        A->ChildTicks += P->OpenStack[P->Depth].ChildTicks;
        A->Hits += 1;
    }

}

static void PROF_UNUSED ProfReset(Profiler *P) {
    memset(P, 0, sizeof(*P));
}

static void PROF_UNUSED ProfPrint(const Profiler *P) {
    
    if (P->RootTicks == 0) {
        printf("No profiler data to print.\n");
        return;
    }
    printf("Profiler Results:\n");
    for (u32 i = 0; i < P->Count; i++) {
        const ProfAnchor *A = &P->Anchors[i];
        u64 Total = A->SelfTicks + A->ChildTicks;
        printf("%*s%s: total=%llu self=%llu hits=%llu (%.2f%%)\n",
               (int)(A->Depth * 2), "", A->Name,
               (unsigned long long)Total,
               (unsigned long long)A->SelfTicks,
               (unsigned long long)A->Hits,
               100.0 * (double)Total / (double)P->RootTicks);
    }
    printf("Total: %llu\n", (unsigned long long)P->RootTicks);
}

#else

#define ProfBegin(P, Name) ((void)0)
#define ProfEnd(P)         ((void)0)
#define ProfReset(P)       ((void)0)
#define ProfPrint(P)       ((void)0)

#endif
