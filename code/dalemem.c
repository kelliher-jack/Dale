#include "stdio.h"
#include "dale.h"
#include "hash.h"   /* STRPTR - class names in safe-mode diagnostics */

/*
 * Dale Memory Module  (manual 2.A.17)
 *
 * FILES: dalemem.c
 *
 * Reference-counted lifetimes for run-time value objects, with two
 * deterministic release points:
 *
 *   - statement end: the temporary stack holds every intermediate an
 *     expression produces (arithmetic results, booleans, wrappers);
 *     tmpdrop() releases them when the statement that created them is
 *     done, so a discarded `1 + 2;` costs nothing.
 *
 *   - scope close: a method's activation frame (the newlocals array of
 *     the evalexpr that invoked it) owns its local variables; the
 *     frame is released when that evalexpr returns.
 *
 * Values that escape - stored into a slot that outlives the statement,
 * returned from a method, kept as a message receiver - survive because
 * every owning store takes a reference (assign, the ++/-- write-back)
 * and every producer hands its result off with exactly one retained
 * reference (the "handoff" convention: eval(), evalexpr(), evalblock()
 * and the primitives each return a value carrying one reference the
 * caller must consume - keep it flowing: tmpadopt(); discard it:
 * memrelease(); store it: memretain() for the slot, then memrelease()
 * to consume the handoff).
 *
 * Objects created by the parser (NewInstance: AST nodes, literals,
 * classes, buckets, list nodes) are permanent and never freed.
 *
 * Not handled: reference cycles (two objects holding each other never
 * reach zero owners - a mark-and-sweep collector is the roadmap
 * answer, and the MemLive counter is the hook it needs).
 *
 * This module also owns the two things safe memory mode (manual
 * 2.A.18) is built on:
 *
 *   - mh_size in every header: the total allocation in bytes, set at
 *     birth - what the sizeof primitive reports.
 *
 *   - the live-allocation registry: every Dale object (parser or
 *     run-time) is threaded onto one doubly-linked list at birth and
 *     removed before its block is freed, so the list never holds a
 *     stale entry.  Safe mode resolves a raw address against it.
 */

DALE_LONGEST MemLive;    /* number of objects alive right now */

#define TMPMAX 16384     /* temporaries alive at once; deep recursion
                            dies on the C stack well before this */

static OBJPTR *TmpStack[TMPMAX];
static int     TmpTop;

/* ---- the live-allocation registry (manual 2.A.18) ------------------
   Every NewInstance/NewObject block, oldest parser literal to newest
   temporary, on one list.  Maintenance is O(1): enter at birth, leave
   just before free. */

static MEMHDR *MemReg;

void memregenter(h)
        MEMHDR *h;
{
        h->mh_next = MemReg;
        h->mh_prev = NULL;
        if(MemReg != NULL) MemReg->mh_prev = h;
        MemReg = h;
}

void memregleave(h)
        MEMHDR *h;
{
        if(h->mh_prev != NULL) h->mh_prev->mh_next = h->mh_next;
        else MemReg = h->mh_next;
        if(h->mh_next != NULL) h->mh_next->mh_prev = h->mh_prev;
        h->mh_next = h->mh_prev = NULL;
}

/* NewObject - create a run-time VALUE object: counted, reference
   managed, freed when its last owner releases it.  The layout matches
   NewInstance (header, class pointer, data) so ClassSymbol() and
   GetClass() work unchanged on both. */
OBJPTR NewObject(ClassPtr,size)
        int size;
        OBJPTR ClassPtr;
{
    OBJPTR cptr;
    OBJPTR *iptr;
    MEMHDR *hdr;
  if((cptr=(OBJPTR)malloc(size+POINTERSIZE+MEMHDRSZ))) {
    hdr=(MEMHDR *)cptr;
    hdr->mh_refs=(MEMCNT)0;
    hdr->mh_perm=FALSE;
    hdr->mh_size=(DALE_ULONGEST)(size+POINTERSIZE+MEMHDRSZ);
    memregenter(hdr);
    iptr=(OBJPTR *)(cptr+MEMHDRSZ);
    iptr[0]=ClassPtr;
    MemLive++;
    return(cptr+MEMHDRSZ+POINTERSIZE);
  }
  else memfault();
}

/* memretain - take one owner's reference */
void memretain(o)
        OBJPTR *o;
{
    MEMHDR *h;
    if(o == NULL) return;
    h = MEMHDRPTR(o);
    if(h->mh_perm) return;
    h->mh_refs = h->mh_refs + 1;
}

/* memrelease - drop one owner's reference.  Zero owners left: the
   object is dead, free it.  Below zero is an accounting bug (someone
   released without owning): stop with a clear message rather than
   corrupt the heap.  An array's slots own their elements (manual
   2.A.18): the dying array releases each one before it goes. */
void memrelease(o)
        OBJPTR *o;
{
    MEMHDR *h;
    if(o == NULL) return;
    h = MEMHDRPTR(o);
    if(h->mh_perm) return;
    h->mh_refs = h->mh_refs - 1;
    if(h->mh_refs > 0) return;
    if(h->mh_refs < 0) {
        printf("dale memory fault: object released without an owner\n");
        exit(1);
    }
    if(ClassSymbol((OBJPTR)o) == dARRAY) {
        OBJPTR *slots;
        DALE_LONGEST i,n;
        slots = o;
        n = (DALE_LONGEST)((h->mh_size - MEMHDRSZ - POINTERSIZE)
                           / POINTERSIZE);
        for(i=0;i<n;i++)
            if(slots[i] != NULL) memrelease(slots[i]);
    }
    MemLive = MemLive - 1;
    memregleave(h);   /* out of the registry BEFORE the block is freed:
                         no stale entries (manual 2.A.18) */
    free((char *)h);
}

/* ---- the temporary stack ------------------------------------------
   One entry per owned intermediate of the statements currently being
   evaluated.  Grows with expression and call nesting, fully released
   at each statement boundary (tmpdrop to the statement's mark). */

static void tmpput(o)
        OBJPTR *o;
{
    if(o == NULL) return;
    if(TmpTop >= TMPMAX) {
        printf("dale memory fault: temporary stack overflow\n");
        exit(1);
    }
    TmpStack[TmpTop] = o;
    TmpTop = TmpTop + 1;
}

/* tmppush - own a NEW reference for the current statement */
void tmppush(o)
        OBJPTR *o;
{
    memretain(o);
    tmpput(o);
}

/* tmpadopt - the value carries one handoff reference from its
   producer; the stack takes that reference over (no retain) */
void tmpadopt(o)
        OBJPTR *o;
{
    tmpput(o);
}

/* tmpmark - a snapshot of the stack depth: the boundary of the
   statement or region about to be evaluated */
int tmpmark()
{
    return(TmpTop);
}

/* tmpdrop - release everything pushed above a mark: the end of a
   statement (or of a dead one, while unwinding a return) */
void tmpdrop(mark)
        int mark;
{
    if(mark < 0) mark = 0;
    if(mark > TmpTop) mark = TmpTop;
    while(TmpTop > mark) {
        TmpTop = TmpTop - 1;
        memrelease(TmpStack[TmpTop]);
    }
}


/* ---- safe memory mode (manual 2.A.18) ------------------------------
   MemSafe (the -safe option or the sys memsafe: primitive) switches
   every program-level raw access to checked.  In dangerous mode both
   validators below return on their first instruction: the only added
   cost is one flag test, the access itself runs exactly as before.

   A raw address is legal when the whole access lies inside ONE live
   Dale object's allocation - the full malloc block, header and
   payload.  The registry is walked to find it; safe mode trades time
   for the check, dangerous mode never pays it. */

void memcheck(addr,len,op)
        DALE_LONGEST addr;
        int len;
        char *op;
{
        MEMHDR *h,*below,*above,*near;
        DALE_ULONGEST a,base,end,nbase,nend;
        OBJPTR sym;

        if(!MemSafe) return;
        a = (DALE_ULONGEST)addr;
        below = above = NULL;
        for(h=MemReg; h != NULL; h=h->mh_next) {
                base = (DALE_ULONGEST)(DALE_INTPTR)h;
                end = base + h->mh_size;
                if(a >= base && a < end
                   && end - a >= (DALE_ULONGEST)len)
                        return;   /* wholly inside a live Dale object */
                /* remember the nearest live object on each side, for
                   the diagnostic: an access just past an object's end
                   or just in front of its start names that object */
                if(base <= a && (below == NULL
                   || base > (DALE_ULONGEST)(DALE_INTPTR)below))
                        below = h;
                if(base > a && (above == NULL
                   || base < (DALE_ULONGEST)(DALE_INTPTR)above))
                        above = h;
        }
        near = (below != NULL) ? below : above;
        printf("safe memory violation: %s of %d byte(s) at %p is "
               "outside every live Dale object\n",op,len,
               (void *)(DALE_INTPTR)a);
        if(near != NULL) {
                nbase = (DALE_ULONGEST)(DALE_INTPTR)near;
                nend = nbase + near->mh_size;
                sym = ((OBJPTR *)((char *)near + MEMHDRSZ))[0];
                printf("  nearest live object: [%p, %p)",
                       (void *)(DALE_INTPTR)nbase,
                       (void *)(DALE_INTPTR)nend);
                if(sym != NULL)
                        printf(" class %s",((OBJPTR *)sym)[STRPTR]);
                printf("\n");
        }
        exit(1);
}

/* memindex - safe-mode bounds check for an index-based access (array
   element get/put, byte get/put): 0 <= index < count or the program
   stops.  Dangerous mode never calls here for long - one flag test. */
void memindex(op,index,count)
        char *op;
        DALE_LONGEST index;
        DALE_LONGEST count;
{
        if(!MemSafe) return;
        if(index >= 0 && index < count) return;
        printf("safe memory violation: %s index ",op);
        printf(DALE_LONGEST_FMT,index);
        printf(" out of bounds (count ");
        printf(DALE_LONGEST_FMT,count);
        printf(")\n");
        exit(1);
}
