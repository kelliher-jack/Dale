/* include guard: eval.c (and others) pull this file in both
   directly and through lists.h - without it the 2.A.17 typedefs
   would be defined twice (anonymous structs never match) */
#ifndef DALE_H_INCLUDED
#define DALE_H_INCLUDED

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dalearch.h"   /* machine architecture profile - the fixed-width
                           family and DALE_LONGEST (manual 2.A.15) */

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif
#define BOOLEAN int

#ifdef ecoc
#define _ctype_  _ctype
#define malloc(x) calloc(1,x)
extern char *calloc();
#define _U  0x02
#define _L  0x01
#define _N  0x04
#else
/* _ctype_ character class table — indexed by (char)+1.
 * Bits: _U=uppercase, _L=lowercase, _N=numeric, _S=space,
 *       _P=punctuation, _C=control, _X=hex digit */
#define _U  0x02
#define _L  0x01
#define _N  0x04
#define _S  0x08
#define _P  0x10
#define _C  0x20
#define _X  0x40

extern unsigned char _ctype_[];
extern void *malloc(size_t);
#endif

#define EOL '\n'

#define INTERNAL 4
#define EXTERNAL 3
#define XCLASS   2
#define tabchar '\t'
#define namesize 13
#define namemax  12
#define linesize 200
#define linemax linesize-1
#define mpmax linemax
#define dipsize 30
#define tblsize 128
#define DIRSIZE 256           /* max path length for #include files */

#define ch line[lptr]
#define nch (line[lptr] ? line[lptr+1] : 0)
#define gch (line[lptr] ? line[lptr++] : 0)
#define alpha(c) ((_ctype_[1+(c)]&(_U|_L))|((c)=='_'))
#define numeric(c) (_ctype_[1+(c)]&(_N))
#define an(c) ((_ctype_[1+(c)]&(_U|_L|_N))|((c)=='_'))

typedef char *OBJPTR;

  /* size in bytes of a pointer (machine dependent) */
#define POINTERSIZE sizeof(OBJPTR)

  /* payload slots a DALE_REAL occupies in a value object (manual
     2.A.20): one where the real is pointer-wide (an LP64 double),
     two on 32-bit-pointer machines.  Real value objects are created
     with DALE_REAL_SLOTS*POINTERSIZE payload bytes (make.c,
     daleprm.c) */
#define DALE_REAL_SLOTS ((sizeof(DALE_REAL)+POINTERSIZE-1)/POINTERSIZE)

extern OBJPTR *currentclass;
extern OBJPTR *currentmsg;
extern OBJPTR *currentobject; /* current object in the eval print loop */

extern int  domain;

extern char *dCLASS,*dMETHODS,*dSTRING,*dRETURN,*dLABEL,*dPARAMETER,
            *dFUNCTION,*dCODE,*dBLOCK,*dASIGN,*dSELF,*dGOTO,*dPRIM,
            *dDALE,*dVARIABLES,*dMSG,*dEXPR,*dINTEGER,*dBOOLEAN,*dVAR,
            *dSYMBOL,*dINSTANCE,*dEXPRLIST,*dADDR,*dARRAY,*dBYTES,
            *dREAL;

extern OBJPTR iincr(),ilprint(),slprint();
extern OBJPTR (*procedure[])();

extern int OptionL;  /* command line options */
extern int DumpFlag; /* TRUE => dump(table) after parse() (sys dumpend primitive or -dumptable option) */
extern int DesugarOn; /* TRUE unless -nodesugar: the statement-position
                         C-style if/while/for rewrite (manual 2.A.21,
                         desugar.c) */

extern OBJPTR table[tblsize];
extern char dip1[dipsize];
extern char dip2[dipsize];
extern int  dip1ptr,dip2ptr;
extern char quote;
extern char line[linesize];
extern char mline[linesize];
extern char id[linesize];
extern int  lptr,mptr;
extern int  errcnt, eof, cmode;
extern FILE *inp,*outp,*inp2;
extern char maindir[DIRSIZE];  /* directory of the main source file */
extern char srcdir[DIRSIZE];   /* directory of the file being read  */

/* external functions */
extern char *getarg();
extern char *strcpy(char *, const char *);
extern void normalize(char *, char *);
extern int find(char *, int, char);
extern void init_table(OBJPTR *table, int size);
extern int streq(char *, char *);

extern OBJPTR scan();
extern OBJPTR mkname();
extern OBJPTR add();
extern OBJPTR lookup();
extern int match();
extern int identifier(char id[]);
extern int keyword();
extern int number();
extern void blanks();
extern int inbyte();
extern int evalarg();
extern int valarg();
extern int vpattern();
extern int epattern();
extern int msgpattern();
extern int ppattern();
extern int primary();
extern int message();
extern int parameter();
extern int block();
extern int vardeclaration();
extern int varlist();
extern int domainswitch();
extern int methods();
extern int mpattern();
extern int argtypelist();
extern int primitive();
extern int MkFctn();
extern int fmethod();
extern int MkClass();
extern int AddSuper();
extern int MkCode();
extern int MkMsg();
extern int MkMethods();
extern int MkProc();
extern OBJPTR NewInstance();
extern OBJPTR blockvar();
extern OBJPTR eval();
extern int ReturnFlag;        /* non-local return in progress */
extern OBJPTR *ReturnValue;   /* its value */
extern int parse();
extern int adddip();
extern int dalestatement();
extern int function();
extern int class();
extern OBJPTR expression(OBJPTR sptr, void *offset, int snum);
extern int binreassoc();    /* re-associate binary ops by precedence (manual 2.A.14) */
extern int ersum();
extern void dump(OBJPTR table[]);
extern int error();
extern int kill();
extern int e1();
extern int e2();
extern int e3();
extern int e4();
extern int e5();
extern int e6();
extern int e7();

extern OBJPTR MkInstance();
extern OBJPTR MkBlock();
extern OBJPTR MkExpr();
extern OBJPTR MkNum();
extern OBJPTR MkLabel();
extern OBJPTR MkVar();
extern OBJPTR blockvar();
extern OBJPTR MkString();
extern OBJPTR MkCall();
extern OBJPTR MkFloat();       /* real literal object, permanent (make.c) */
extern OBJPTR MkTmpFloat();    /* real value object, counted (make.c) */
extern DALE_REAL RealVal();    /* read a value object's real (make.c) */
extern void SetRealVal();      /* write a value object's real (make.c) */
extern void realprint();       /* the DALE_REAL_FMT printer (daleprm.c) */
extern DALE_REAL lexreal;      /* number()'s real-literal value (lex.c) */
extern FILE *dsOpen();         /* desugar.c: the source fopen hook that
                                  swaps a stream for its rewritten form
                                  only when the file carries C-style
                                  control flow (manual 2.A.21) */

extern OBJPTR NewInstance();
extern OBJPTR GetClass();
extern OBJPTR ClassSymbol();

#define MAXPARAMS 20
#define MAXLOCALS 20

/* ---- memory management (manual 2.A.17) ------------------------------
   Every Dale object carries a small header before its class pointer:

       [ refcount | permanent flag | size | registry links |
         class pointer | data ... ]

   The size field is the total allocation in bytes (2.A.18 sizeof);
   the registry links thread every live allocation onto one list so
   safe memory mode (2.A.18) can validate raw addresses.

   Objects created by the parser (AST nodes, literals, classes, symbol
   buckets, list nodes) are permanent: never freed.  Objects created
   at run time by NewObject() -- arithmetic results, booleans, new
   instances, variable-reference wrappers -- are reference counted:
   variable slots own their values, the temporary stack owns an
   expression's intermediates until its statement ends, and a method's
   activation frame releases its locals when the frame closes.  An
   object dies when its last owner releases it.  Reference cycles are
   the known gap (mark-and-sweep is the roadmap answer). */

typedef DALE_LONGEST MEMCNT;
typedef struct memhdr {
        MEMCNT mh_refs;    /* outstanding owners (permanent: unused) */
        int    mh_perm;    /* TRUE: parser object, immortal */
        DALE_ULONGEST mh_size;  /* total allocation bytes (header,
                                   class pointer and payload) - what
                                   sizeof reports (manual 2.A.18) */
        struct memhdr *mh_next; /* live-allocation registry links: */
        struct memhdr *mh_prev; /* every Dale object is on this list
                                   from birth to free (safe mode,
                                   manual 2.A.18) */
} MEMHDR;
#define MEMHDRSZ  sizeof(MEMHDR)
#define MEMHDRPTR(o) ((MEMHDR *)((char *)(o) - POINTERSIZE - MEMHDRSZ))

extern DALE_LONGEST MemLive;   /* objects alive right now */
extern int  MemSafe;           /* TRUE: safe memory mode - every raw
                                  address access and every array/byte
                                  index is bounds-checked (2.A.18) */
extern OBJPTR NewObject();     /* counted run-time allocation (dalemem.c) */
extern void memcensus();       /* diagnostic: one stderr line per live
                                  object, by class name (-census) */
extern void memcensusagg();    /* the by-class live-registry histogram
                                  dump() appends to every symbol table
                                  dump (manual 2.A.3) */
extern void memretain();       /* take one owner's reference */
extern void memrelease();      /* drop one owner's reference */
extern void tmppush();         /* retain + stack for the current statement */
extern void tmpadopt();        /* stack a value carrying one handoff ref */
extern int  tmpmark();         /* current temporary-stack depth */
extern void tmpdrop();         /* release everything above a mark */
extern OBJPTR MkTmpNum();      /* machine-width integer, counted (make.c) */
extern void memregenter();     /* add an allocation to the registry */
extern void memregleave();     /* drop an allocation from the registry */
extern void memcheck();        /* safe-mode raw address validation */
extern void memindex();        /* safe-mode index bounds validation */

/* end of global file */

#endif /* DALE_H_INCLUDED */
