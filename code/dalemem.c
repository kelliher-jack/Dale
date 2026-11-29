#include "stdio.h"
#include "dale.h"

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
 */

DALE_LONGEST MemLive;    /* number of objects alive right now */

#define TMPMAX 16384     /* temporaries alive at once; deep recursion
                            dies on the C stack well before this */

static OBJPTR *TmpStack[TMPMAX];
static int     TmpTop;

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
   corrupt the heap. */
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
    MemLive = MemLive - 1;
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
