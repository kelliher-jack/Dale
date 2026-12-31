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
   corrupt the heap.  A container's slots own their contents - arrays
   (manual 2.A.18) and instances of user classes (manual 2.A.3): the
   dying container releases each one before it goes. */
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
    /* A container's slots own their contents, so the dying container
       releases each one before it goes.  Two container classes own
       slots: arrays (manual 2.A.18) and instances of user classes
       (manual 2.A.3) - an instance's payload is the ivar layout new:
       sized to its class's variable list, and each slot owns the
       value bound into it (assign, the ++/-- write-back), exactly as
       a variable slot or an array slot owns its value.  Raw-value
       classes are never walked: an integer's, real's, boolean's,
       address wrapper's or byte buffer's payload is the value
       itself, not object pointers, and memrelease of a non-pointer
       would fault.  A real's payload is the DALE_REAL's own bits
       (manual 2.A.20) - on LP64 the same width as one slot, but
       never a pointer.
       (Strings and class definitions cannot reach this path - parser
       objects are permanent, turned away at the mh_perm check above -
       but they stay on the exclusion list as defense.)  Reference
       cycles through instance variables remain the known limit of
       reference counting: a cycle's second release hits the
       "released without an owner" fault above, cleanly. */
    {
        OBJPTR *slots,cs;
        DALE_LONGEST i,n;
        cs = ClassSymbol((OBJPTR)o);
        if(cs == dARRAY
           || (cs != dINTEGER && cs != dREAL && cs != dBOOLEAN
               && cs != dBYTES && cs != dSTRING && cs != dADDR
               && cs != dCLASS)) {
            slots = o;
            n = (DALE_LONGEST)((h->mh_size - MEMHDRSZ - POINTERSIZE)
                               / POINTERSIZE);
            for(i=0;i<n;i++)
                if(slots[i] != NULL) memrelease(slots[i]);
        }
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


/* memcensus - diagnostic histogram of the live-allocation registry
   (manual 2.A.18): one stderr line per live object, carrying the
   class name from its header, newest allocation first.  main() calls
   it under the -census option, after parse() has run the program, so
   the census is the end-of-program residue: a class count that
   should be zero and is not is a leak, and the class name says who.
   Cross-check: the registry walk total should equal MemLive. */
void memcensus()
{
        MEMHDR *h;
        OBJPTR *op;
        DALE_LONGEST n;
        n = 0;
        for(h=MemReg; h != NULL; h=h->mh_next) {
                op = (OBJPTR *)((char *)h + MEMHDRSZ);
                if(op[0] != NULL && ((OBJPTR *)op[0])[STRPTR] != NULL) {
                        fprintf(stderr,"live %s",
                                (char *)((OBJPTR *)op[0])[STRPTR]);
                        /* P: permanent parser object (never freed, by
                           design - not residue).  R: run-time object
                           (counted; alive at end means its owners did
                           not all release).  A run-time integer also
                           shows its value: a leak is identified by it */
                        fprintf(stderr,"%s",h->mh_perm ? " P" : " R");
                        if(!h->mh_perm && op[0] == (OBJPTR)dINTEGER)
                                fprintf(stderr," %d",
                                        (int)((DALE_LONGEST *)op)[1]);
                        fprintf(stderr,"\n");
                }
                else {
                        /* no resolvable class name (e.g. list nodes):
                           still show its perm/run-time kind, so a
                           run-time stray is not invisible */
                        fprintf(stderr,"live (no class)%s\n",
                                h->mh_perm ? " P" : " R");
                }
                n = n + 1;
        }
        fprintf(stderr,"live registry total ");
        fprintf(stderr,DALE_LONGEST_FMT,n);
        fprintf(stderr," MemLive ");
        fprintf(stderr,DALE_LONGEST_FMT,MemLive);
        fprintf(stderr,"\n");
}

/* ---- the census histogram in dump output ----------------------------
   The by-class aggregation of the same live-allocation registry
   memcensus() walks object by object: one row per class - its
   permanent parser objects (perm: immortal by design, not residue)
   and its counted run-time objects (runtime: alive right now; a
   class that should be zero at end of run and is not is a leak,
   manual 2.A.3).  dump() appends the table to every symbol table
   dump, so the mid-run sys dump shows the census at its call point
   and the end-of-run dump (sys dumpend, -dumptable) shows the
   end-of-program residue.  stdout on purpose: this is dump output
   and lands in the goldens, unlike memcensus()'s stderr stream. */

struct crow {
        OBJPTR sym;            /* the class bucket pointer; NULL for
                                  objects with no resolvable class
                                  (list nodes) - all share one row */
        char  *name;           /* the class name, or "(no class)" */
        DALE_LONGEST perm;     /* permanent parser objects */
        DALE_LONGEST run;      /* counted live objects */
        DALE_LONGEST total;    /* perm + run */
};

/* censuslt - row order for the histogram: run-time count first (the
   leak suspects lead), then total, then name - every tie is broken,
   so the table is deterministic */
static int censuslt(a,b)
        struct crow *a,*b;
{
        if(a->run != b->run) return(a->run > b->run);
        if(a->total != b->total) return(a->total > b->total);
        return(strcmp(a->name,b->name) < 0);
}

void memcensusagg()
{
        struct crow *rows,*grown,hold;
        int nrow,cap,i,j;
        MEMHDR *h;
        OBJPTR *op,key;
        char *nm;
        char pb[24],rb[24],tb[24];
        DALE_LONGEST n;

        cap = 32;              /* distinct classes, doubled on demand */
        rows = (struct crow *)malloc(cap*sizeof(struct crow));
        if(rows == NULL) memfault();
        nrow = 0;
        n = 0;
        for(h=MemReg; h != NULL; h=h->mh_next) {
                op = (OBJPTR *)((char *)h + MEMHDRSZ);
                nm = NULL;
                key = op[0];
                if(key != NULL && ((OBJPTR *)key)[STRPTR] != NULL)
                        nm = (char *)((OBJPTR *)key)[STRPTR];
                if(nm == NULL)
                        key = NULL;   /* unnameable: the shared row */
                for(i=0; i<nrow; i++)
                        if(rows[i].sym == key) break;
                if(i == nrow) {       /* first sight of this class */
                        if(nrow == cap) {
                                cap = cap + cap;
                                grown = (struct crow *)realloc(
                                        rows,cap*sizeof(struct crow));
                                if(grown == NULL) memfault();
                                rows = grown;
                        }
                        rows[nrow].sym = key;
                        rows[nrow].name =
                                (nm != NULL) ? nm : "(no class)";
                        rows[nrow].perm = 0;
                        rows[nrow].run = 0;
                        rows[nrow].total = 0;
                        nrow = nrow + 1;
                }
                if(h->mh_perm)
                        rows[i].perm = rows[i].perm + 1;
                else
                        rows[i].run = rows[i].run + 1;
                rows[i].total = rows[i].total + 1;
                n = n + 1;
        }
        /* insertion sort - the row count is the distinct-class
           count, a few dozen at most */
        for(i=1; i<nrow; i++) {
                hold = rows[i];
                j = i - 1;
                while(j >= 0 && censuslt(&hold,&rows[j])) {
                        rows[j+1] = rows[j];
                        j = j - 1;
                }
                rows[j+1] = hold;
        }
        printf("\n");
        printf("===== LIVE OBJECT CENSUS =====\n");
        printf("  perm: permanent parser objects"
               "   runtime: counted live objects\n");
        printf("  %-18s %9s %8s %8s\n",
               "class","perm","runtime","total");
        for(i=0; i<nrow; i++) {
                /* DALE_LONGEST_FMT carries no field width: format
                   each count into a buffer first, then print it with
                   a fixed %s width - the columns line up on every
                   machine family */
                sprintf(pb,DALE_LONGEST_FMT,rows[i].perm);
                sprintf(rb,DALE_LONGEST_FMT,rows[i].run);
                sprintf(tb,DALE_LONGEST_FMT,rows[i].total);
                printf("  %-18s %9s %8s %8s\n",
                       rows[i].name,pb,rb,tb);
        }
        printf("  registry total ");
        printf(DALE_LONGEST_FMT,n);
        printf("  MemLive ");
        printf(DALE_LONGEST_FMT,MemLive);
        /* the cross-check rides along in the golden: a dump that
           carries this table verifies the bookkeeping itself */
        printf("  (%s)\n",(n == MemLive) ? "match" : "MISMATCH");
        free((char *)rows);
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
