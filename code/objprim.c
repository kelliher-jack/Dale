#include "stdio.h"
#include "dale.h"
#include "hash.h"

/* Object Primitive Procedures Module
 *
 * FILES: objprim.c
 *
 * EXTERNAL PROCEDURES:
 *  OBJPTR NewInstance(ClassPtr,size)   OBJPTR ClassPtr; int size;
 *  OBJPTR GetClass(objectptr)                  OBJPTR objectptr;
 *  OBJPTR ClassSymbol(objectptr)       OBJPTR objectptr;
 */

OBJPTR NewInstance(ClassPtr,size)
        int size;
        OBJPTR ClassPtr;
{
    OBJPTR cptr;
    OBJPTR *iptr;
    MEMHDR *hdr;
  /* parser/AST allocation: permanent - counted as alive but never
     freed by the reference counter (manual 2.A.17).  Run-time value
     objects come from NewObject() in dalemem.c instead. */
  if((cptr=(OBJPTR)malloc(size+POINTERSIZE+MEMHDRSZ))) {
    hdr=(MEMHDR *)cptr;
    hdr->mh_refs=(MEMCNT)0;
    hdr->mh_perm=TRUE;
    hdr->mh_size=(DALE_ULONGEST)(size+POINTERSIZE+MEMHDRSZ);
    memregenter(hdr);
    iptr=(OBJPTR *)(cptr+MEMHDRSZ);
    iptr[0]=ClassPtr;
    MemLive++;
    return(cptr+MEMHDRSZ+POINTERSIZE);
  }
  else memfault();
}

FreeInstance(objectptr)
        OBJPTR *objectptr;
{
        char *ptr;

        /* frees a list node (parser object) made by NewInstance;
           the memory header added by the 2.A.17 work sits before the
           class pointer and must be skipped here too.  Out of the
           live-allocation registry before the block goes (2.A.18). */
        ptr=objectptr;
        ptr=ptr-POINTERSIZE-MEMHDRSZ;
        MemLive--;
        memregleave((MEMHDR *)ptr);
        free(ptr);
}

OBJPTR ClassSymbol(objectptr)
  OBJPTR *objectptr;
{
    char *ptr;
  if(objectptr == NULL) return(NULL);
  ptr=objectptr;
  ptr=ptr-POINTERSIZE;
  objectptr=ptr;
  return(objectptr[0]);
}

OBJPTR GetClass(objectptr)
  OBJPTR *objectptr;
{
    char *ptr;
  if(objectptr == NULL) return(NULL);
  ptr=objectptr;
  ptr=ptr-POINTERSIZE;
  objectptr=ptr;
  objectptr=objectptr[0];
  return(objectptr[OBJPR]);
}
