#include "stdio.h"
#include "dale.h"

extern void dump(OBJPTR table[]);

/* ---- integer arithmetic ---------------------------------------------
   Every integer value is machine-width (DALE_LONGEST, dalearch.h):
   64 bits on LP64/LLP64 hosts, 32 on ILP32, 16 on the small micros.
   The interpreter's old 32-bit truncation -- every operation went
   through (int) casts -- is gone; extraction is a single cast to
   the widest type.  manual 2.A.15. */

/* ---- reals (manual 2.A.20) ------------------------------------------
   Real values live in DALE_REAL_SLOTS payload slots (make.c
   RealVal/SetRealVal move them in and out).  The arithmetic
   primitives below are polymorphic on the stamps: either operand a
   real makes the operation real (the other side is promoted,
   C-like), while two integers keep today's machine-width integer
   behavior exactly.  % stays integer-only. */

/* realbin - TRUE when either operand of a binary primitive is a
   real: the operation runs in DALE_REAL and returns a real */
int realbin(self,anInteger)
OBJPTR *self,*anInteger;
{
  if(ClassSymbol(self)==dREAL) return(TRUE);
  if(ClassSymbol(anInteger)==dREAL) return(TRUE);
  return(FALSE);
}

/* realarg - one operand as a DALE_REAL: a real object's own value,
   or a machine-width integer promoted (C-like, manual 2.A.20) */
DALE_REAL realarg(o)
OBJPTR *o;
{
  if(ClassSymbol(o)==dREAL) return(RealVal(o));
  return((DALE_REAL)(DALE_LONGEST)o[0]);
}

/* realprint - a real to stdout in DALE_REAL_FMT (%g: six significant
   digits, trailing zeros trimmed, exponent form for large or small
   magnitudes).  A whole-number real must still look real - %g prints
   4.0 as "4" - so ".0" is appended when %g produced neither a point
   nor an exponent; inf and nan (no leading digit or minus) pass
   through untouched. */
void realprint(r)
DALE_REAL r;
{
  char buf[48];
  int i;
  sprintf(buf,DALE_REAL_FMT,(double)r);
  for(i=0;buf[i];i++)
    if((buf[i]=='.')||(buf[i]=='e')||(buf[i]=='E')) break;
  if((buf[i]=='\0')
     && (((buf[0]>='0')&&(buf[0]<='9'))||(buf[0]=='-')))
    strcpy(&buf[i],".0");
  fputs(buf,stdout);
}

OBJPTR iadd(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;

        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = NewObject(dREAL,DALE_REAL_SLOTS*POINTERSIZE);
                SetRealVal(ptr,realarg(self)+realarg(anInteger));
                return(ptr);
        }
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] + (DALE_LONGEST)anInteger[0]);
        return(ptr);
}
        
OBJPTR isub(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;

        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = NewObject(dREAL,DALE_REAL_SLOTS*POINTERSIZE);
                SetRealVal(ptr,realarg(self)-realarg(anInteger));
                return(ptr);
        }
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] - (DALE_LONGEST)anInteger[0]);
        return(ptr);
}
        
OBJPTR imult(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;

        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = NewObject(dREAL,DALE_REAL_SLOTS*POINTERSIZE);
                SetRealVal(ptr,realarg(self)*realarg(anInteger));
                return(ptr);
        }
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] * (DALE_LONGEST)anInteger[0]);
        return(ptr);
}
        
OBJPTR idiv(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;

        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = NewObject(dREAL,DALE_REAL_SLOTS*POINTERSIZE);
                SetRealVal(ptr,realarg(self)/realarg(anInteger));
                return(ptr);
        }
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] / (DALE_LONGEST)anInteger[0]);
        return(ptr);
}

OBJPTR imod(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;

        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {
                error("% requires two integers (manual 2.A.20)");
                return(MkTmpNum(0));
        }
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] % (DALE_LONGEST)anInteger[0]);
        return(ptr);
}

OBJPTR iequ(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        BOOLEAN *ptr;
        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
                ptr[0] = (BOOLEAN)(realarg(self) == realarg(anInteger));
                return((OBJPTR)ptr);
        }
        ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
        ptr[0] = (BOOLEAN)((DALE_LONGEST)self[0] == (DALE_LONGEST)anInteger[0]);
        return((OBJPTR)ptr);
}

OBJPTR inotequ(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        BOOLEAN *ptr;
        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
                ptr[0] = (BOOLEAN)(realarg(self) != realarg(anInteger));
                return((OBJPTR)ptr);
        }
        ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
        ptr[0] = (BOOLEAN)((DALE_LONGEST)self[0] != (DALE_LONGEST)anInteger[0]);
        return((OBJPTR)ptr);
}

OBJPTR iless(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        BOOLEAN *ptr;
        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
                ptr[0] = (BOOLEAN)(realarg(self) < realarg(anInteger));
                return((OBJPTR)ptr);
        }
        ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
        ptr[0] = (BOOLEAN)((DALE_LONGEST)self[0] < (DALE_LONGEST)anInteger[0]);
        return((OBJPTR)ptr);
}

OBJPTR ilessequ(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        BOOLEAN *ptr;
        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
                ptr[0] = (BOOLEAN)(realarg(self) <= realarg(anInteger));
                return((OBJPTR)ptr);
        }
        ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
        ptr[0] = (BOOLEAN)((DALE_LONGEST)self[0] <= (DALE_LONGEST)anInteger[0]);
        return((OBJPTR)ptr);
}

OBJPTR igreater(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        BOOLEAN *ptr;
        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
                ptr[0] = (BOOLEAN)(realarg(self) > realarg(anInteger));
                return((OBJPTR)ptr);
        }
        ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
        ptr[0] = (BOOLEAN)((DALE_LONGEST)self[0] > (DALE_LONGEST)anInteger[0]);
        return((OBJPTR)ptr);
}

OBJPTR inotless(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        BOOLEAN *ptr;
        self = parameters[0];
        anInteger = parameters[1];
        if(realbin(self,anInteger)) {          /* manual 2.A.20 */
                ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
                ptr[0] = (BOOLEAN)(realarg(self) >= realarg(anInteger));
                return((OBJPTR)ptr);
        }
        ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
        ptr[0] = (BOOLEAN)((DALE_LONGEST)self[0] >= (DALE_LONGEST)anInteger[0]);
        return((OBJPTR)ptr);
}

OBJPTR iincr(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *ptr;
        OBJPTR *self;

        self = parameters[0];
        if(ClassSymbol(self)==dREAL) {          /* manual 2.A.20 */
                ptr = NewObject(dREAL,DALE_REAL_SLOTS*POINTERSIZE);
                SetRealVal(ptr,RealVal(self)+1.0);
                return(ptr);
        }
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] + 1);
        return(ptr);
}

OBJPTR idecr(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *ptr;
        OBJPTR *self;

        self = parameters[0];
        if(ClassSymbol(self)==dREAL) {          /* manual 2.A.20 */
                ptr = NewObject(dREAL,DALE_REAL_SLOTS*POINTERSIZE);
                SetRealVal(ptr,RealVal(self)-1.0);
                return(ptr);
        }
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] - 1);
        return(ptr);
}

OBJPTR iprint(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;

        self = parameters[0];
        if(ClassSymbol(self)==dREAL) {          /* manual 2.A.20 */
                realprint(RealVal(self));
                fflush(stdout);
                return(parameters[0]);
        }
        printf(DALE_LONGEST_FMT,(DALE_LONGEST)self[0]);
        fflush(stdout);
        return(parameters[0]);
}

OBJPTR ilprint(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;

        self = parameters[0];
        if(ClassSymbol(self)==dREAL) {          /* manual 2.A.20 */
                realprint(RealVal(self));
                putchar(EOL);
                fflush(stdout);
                return(parameters[0]);
        }
        printf(DALE_LONGEST_FMT,(DALE_LONGEST)self[0]);
        putchar(EOL);
        fflush(stdout);
        return(parameters[0]);
}

OBJPTR bprint(parameters)
        OBJPTR *parameters[];
{
        BOOLEAN *self;
        self = (BOOLEAN *)parameters[0];
        if(*self) printf("TRUE");
        else printf("FALSE");
        fflush(stdout);
        return(parameters[0]);
}

OBJPTR slprint(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;

        self = parameters[0];
        printf("%s\n",self);
        fflush(stdout);
        return(parameters[0]);
}

OBJPTR oprint(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;
        OBJPTR class;

        self = parameters[0];
        class = ClassSymbol(self);
        if(class == dSTRING)
                printf("%s",(char *)self);
        else if(class == dINTEGER)
                printf(DALE_LONGEST_FMT,(DALE_LONGEST)self[0]);
        else if(class == dREAL)
                realprint(RealVal(self));
        else if(class == dBOOLEAN)
                printf("%s",*((BOOLEAN*)self) ? "TRUE" : "FALSE");
        else
                printf("[%p]",(void*)self);
        fflush(stdout);
        return(parameters[0]);
}

OBJPTR new(parameters)
        OBJPTR *parameters[];
        /* self (parameters[0]) is a class definition object.
         * Create a new instance of that class with space for
         * its instance variables.
         */
{
        OBJPTR *class_def;
        OBJPTR *varlist;
        OBJPTR class_symbol;
        int nvars;

        class_def = (OBJPTR *)parameters[0];

        /* Get instance variable list from class_def[1] */
        varlist = (OBJPTR *)class_def[1];

        /* Get count of instance variables (varlist[1] = count) */
        if(varlist)
                nvars = (int)(long)varlist[1];
        else
                nvars = 0;

        /* Look up the class symbol by name so ClassSymbol() and
         * GetClass() work correctly on the new instance.
         * class_def[5] is the class name string (set in MkClass).
         */
        class_symbol = lookup(table, (char *)class_def[5]);

        /* Create new instance: nvars pointers worth of storage.
         * A run-time VALUE object (manual 2.A.17): counted, freed when
         * its last owner releases it.  Instance variable slots start
         * zeroed (NULL), so an unbound ivar reads as "unbound" instead
         * of garbage - binding them is the separate instance-variable
         * work (known issue 3). */
        {
                OBJPTR *inst;
                int i;
                inst = (OBJPTR *)NewObject(class_symbol,
                                           nvars * POINTERSIZE);
                for(i = 0; i < nvars; i++)
                        inst[i] = NULL;
                return((OBJPTR)inst);
        }
}

OBJPTR assign(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *address;
        OBJPTR *old;

        address = parameters[0][0];
        old = *address;
        /* the variable's slot owns its value (manual 2.A.17): take the
           new reference before giving up the old one - they may be the
           same object.  Rebinding a variable releases its previous
           value, so loops do not accumulate. */
        memretain(parameters[1]);
        if(old != NULL) memrelease(old);
        *address = parameters[1];
        return(parameters[1]);
}

OBJPTR sysdump(parameters)
        OBJPTR *parameters[];
{
        BOOLEAN *ptr;
        dump(table);
        ptr = (BOOLEAN *)NewObject(dBOOLEAN,POINTERSIZE);
        ptr[0] = 1;
        return((OBJPTR)ptr);
}

OBJPTR dumpend(parameters)
        OBJPTR *parameters[];
{
        /* Defer the symbol table dump to the end of execution: set
         * DumpFlag; main() calls dump(table) after parse() completes
         * when the flag is set.  Contrast sys dump (primitive 19),
         * which dumps immediately at the call point.  Returns self
         * so the send can be chained. */
        DumpFlag = TRUE;
        return(parameters[0]);
}


/* ---- bitwise and shift operators, primitives 22-27 (manual 2.A.16) --
   Operate on the full machine-width integer (DALE_LONGEST, dalearch.h),
   two's complement.  The parser treats them as ordinary binary
   messages; precedence comes from the binreassoc() pass (dale3.c,
   manual 2.A.14), and prefix ~ is sugar for the unary message
   bitnot.  Shift counts are defined: negative is an error; a count
   >= the machine width saturates (<< to 0, >> to the sign fill), so
   a shift means the same thing on every machine family.  Arguments
   must be integers: the evaluator does not type-check binary
   arguments, so each operator checks its own. */

static int intarg(o,who)
        OBJPTR *o;
        char *who;
{
        if(o == NULL || ClassSymbol(o) != dINTEGER) {
                printf("%s requires integer arguments\n",who);
                return(FALSE);
        }
        return(TRUE);
}

OBJPTR iand(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;
        DALE_LONGEST a,b;

        self = parameters[0];
        anInteger = parameters[1];
        if(!intarg(anInteger,"&")) return(NULL);
        a = (DALE_LONGEST)self[0];
        b = (DALE_LONGEST)anInteger[0];
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)(a & b);
        return(ptr);
}

OBJPTR ior(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;
        DALE_LONGEST a,b;

        self = parameters[0];
        anInteger = parameters[1];
        if(!intarg(anInteger,"|")) return(NULL);
        a = (DALE_LONGEST)self[0];
        b = (DALE_LONGEST)anInteger[0];
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)(a | b);
        return(ptr);
}

OBJPTR ixor(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;
        DALE_LONGEST a,b;

        self = parameters[0];
        anInteger = parameters[1];
        if(!intarg(anInteger,"^")) return(NULL);
        a = (DALE_LONGEST)self[0];
        b = (DALE_LONGEST)anInteger[0];
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)(a ^ b);
        return(ptr);
}

OBJPTR ishl(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;
        DALE_LONGEST a,b,bits;

        self = parameters[0];
        anInteger = parameters[1];
        if(!intarg(anInteger,"<<")) return(NULL);
        a = (DALE_LONGEST)self[0];
        b = (DALE_LONGEST)anInteger[0];
        if(b < 0) {
                printf("negative shift count\n");
                return(NULL);
        }
        bits = DALE_BITS(DALE_LONGEST);
        ptr = NewObject(dINTEGER,POINTERSIZE);
        if(b >= bits)
                /* every bit shifted out: saturate to zero, the same
                   answer on every machine family (no per-machine
                   count masking as bare hardware does) */
                ptr[0] = (OBJPTR)(DALE_LONGEST)0;
        else
                /* left shift wraps modulo the machine width, two's
                   complement, exactly like C's unsigned shifts */
                ptr[0] = (OBJPTR)(DALE_LONGEST)((DALE_ULONGEST)a << b);
        return(ptr);
}

OBJPTR ishr(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;
        DALE_LONGEST a,b,bits;

        self = parameters[0];
        anInteger = parameters[1];
        if(!intarg(anInteger,">>")) return(NULL);
        a = (DALE_LONGEST)self[0];
        b = (DALE_LONGEST)anInteger[0];
        if(b < 0) {
                printf("negative shift count\n");
                return(NULL);
        }
        bits = DALE_BITS(DALE_LONGEST);
        ptr = NewObject(dINTEGER,POINTERSIZE);
        if(b >= bits)
                /* arithmetic right shift saturates to the sign fill:
                   all ones for a negative value, zero otherwise */
                ptr[0] = (OBJPTR)((a < 0) ? (DALE_LONGEST)-1
                                          : (DALE_LONGEST)0);
        else
                /* arithmetic shift, as on every two's-complement
                   target (the machines Dale runs on) */
                ptr[0] = (OBJPTR)(a >> b);
        return(ptr);
}

OBJPTR ibitnot(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr;

        self = parameters[0];
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)(~(DALE_LONGEST)self[0]);
        return(ptr);
}

/* ---- machine architecture introspection, primitives 28-35 -----------
   The width, in bits, of each fixed-width family member on THIS
   machine, from the dalearch.h profile -- comparable across the
   8/16/32/64-bit families.  Class methods on sys (basedefs.d);
   manual 2.A.15. */

OBJPTR charbits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_CHAR)));
}

OBJPTR shortbits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_SHORT)));
}

OBJPTR intbits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_INT)));
}

OBJPTR longbits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_LONG)));
}

OBJPTR longestbits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_LONGEST)));
}

OBJPTR addrbits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_INTPTR)));
}

OBJPTR floatbits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_FLOAT)));
}

OBJPTR doublebits(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(DALE_BITS(DALE_DOUBLE)));
}

/* ---- live object count, primitive 36 (manual 2.A.17) ----------------
   The number of Dale objects alive right now, as a counted integer.
   Includes the integer this message itself returns.  Class method on
   sys (basedefs.d); the regression tests use it to prove that loops
   and closed scopes return their objects. */

OBJPTR liveobjs(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum(MemLive));
}


/* ---- arrays, byte buffers, sizeof and the memory mode, primitives
   37-49 (manual 2.A.18) ----------------------------------------------
   An array is ONE counted allocation: N object slots, all NULL (nil)
   at birth.  A slot owns its element: at:put: retains the new value
   and releases the old occupant, and the dying array releases every
   slot (memrelease, dalemem.c).  A byte buffer is ONE counted
   allocation of N zeroed bytes.  Neither has parser syntax - the
   creation primitives make them.  The element/byte count is derived
   from the header's allocation size, so bounds checks need no extra
   slot.  sizeof and address work on ANY Dale object.  peek:/poke: are
   the raw memory access the safe/dangerous mode governs. */

/* payloadcount - slots (array) or bytes (byte buffer) in the object,
   from its allocation size: payload follows header and class pointer */
static DALE_LONGEST payloadcount(o)
        OBJPTR *o;
{
        MEMHDR *h;
        h = MEMHDRPTR(o);
        if(ClassSymbol((OBJPTR)o) == dARRAY)
                return((DALE_LONGEST)((h->mh_size - MEMHDRSZ
                                       - POINTERSIZE) / POINTERSIZE));
        return((DALE_LONGEST)(h->mh_size - MEMHDRSZ - POINTERSIZE));
}

OBJPTR anew(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *anInteger,*arr;
        DALE_LONGEST n,i;

        anInteger = parameters[1];
        if(!intarg(anInteger,"array new:")) return(NULL);
        n = (DALE_LONGEST)anInteger[0];
        if(n < 0 || n > (DALE_LONGEST)(2147483647/POINTERSIZE)) {
                printf("array new: size out of range\n");
                return(NULL);
        }
        arr = (OBJPTR *)NewObject(dARRAY,(int)(n*POINTERSIZE));
        for(i=0;i<n;i++)
                arr[i] = NULL;   /* every slot starts nil */
        return((OBJPTR)arr);
}

OBJPTR ael(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        DALE_LONGEST i;

        self = parameters[0];
        anInteger = parameters[1];
        if(ClassSymbol((OBJPTR)self) != dARRAY) {
                printf("at: receiver must be an array\n");
                return(NULL);
        }
        if(!intarg(anInteger,"at:")) return(NULL);
        i = (DALE_LONGEST)anInteger[0];
        memindex("at:",i,payloadcount(self));
        /* an unwritten slot is NULL - the caller sees "evaluated to
           NULL"; write a slot before reading it (manual 2.A.18) */
        return(self[i]);
}

OBJPTR aelput(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger,*aValue,*old;
        DALE_LONGEST i;

        self = parameters[0];
        anInteger = parameters[1];
        aValue = parameters[5];   /* second keyword argument (2.A.8) */
        if(ClassSymbol((OBJPTR)self) != dARRAY) {
                printf("at:put: receiver must be an array\n");
                return(NULL);
        }
        if(!intarg(anInteger,"at:put:")) return(NULL);
        i = (DALE_LONGEST)anInteger[0];
        memindex("at:put:",i,payloadcount(self));
        /* the slot owns its element (2.A.17): take the new reference
           before giving up the old one - they may be the same object */
        memretain(aValue);
        old = (OBJPTR *)self[i];
        if(old != NULL) memrelease(old);
        self[i] = (OBJPTR)aValue;
        return((OBJPTR)aValue);
}

OBJPTR bnew(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *anInteger;
        OBJPTR buf;
        DALE_LONGEST n;

        anInteger = parameters[1];
        if(!intarg(anInteger,"bytes new:")) return(NULL);
        n = (DALE_LONGEST)anInteger[0];
        if(n < 0 || n > (DALE_LONGEST)2000000000) {
                printf("bytes new: size out of range\n");
                return(NULL);
        }
        buf = NewObject(dBYTES,(int)n);
        memset((char *)buf,0,(size_t)n);   /* zeroed at birth */
        return(buf);
}

OBJPTR bbyte(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger;
        DALE_LONGEST i;

        self = parameters[0];
        anInteger = parameters[1];
        if(ClassSymbol((OBJPTR)self) != dBYTES) {
                printf("byteAt: receiver must be a byte buffer\n");
                return(NULL);
        }
        if(!intarg(anInteger,"byteAt:")) return(NULL);
        i = (DALE_LONGEST)anInteger[0];
        memindex("byteAt:",i,payloadcount(self));
        return(MkTmpNum((DALE_LONGEST)((unsigned char *)self)[i]));
}

OBJPTR bbyteput(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*anInteger,*aByte;
        DALE_LONGEST i;

        self = parameters[0];
        anInteger = parameters[1];
        aByte = parameters[5];   /* second keyword argument (2.A.8) */
        if(ClassSymbol((OBJPTR)self) != dBYTES) {
                printf("byteAt:put: receiver must be a byte buffer\n");
                return(NULL);
        }
        if(!intarg(anInteger,"byteAt:put:")) return(NULL);
        if(!intarg(aByte,"byteAt:put:")) return(NULL);
        i = (DALE_LONGEST)anInteger[0];
        memindex("byteAt:put:",i,payloadcount(self));
        ((unsigned char *)self)[i] =
                (unsigned char)((DALE_LONGEST)aByte[0] & 0xFF);
        return((OBJPTR)aByte);
}

OBJPTR acount(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;

        self = parameters[0];
        if(ClassSymbol((OBJPTR)self) != dARRAY
           && ClassSymbol((OBJPTR)self) != dBYTES) {
                printf("count receiver must be an array or byte buffer\n");
                return(NULL);
        }
        return(MkTmpNum(payloadcount(self)));
}

/* sizeof - the FULL allocation in bytes: memory header, class pointer
   and all payload, as recorded in the header at birth (2.A.18) */
OBJPTR osizeof(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;

        self = parameters[0];
        return(MkTmpNum((DALE_LONGEST)MEMHDRPTR(self)->mh_size));
}

/* address - the machine address of the object's payload, as an
   integer: the starting point for raw peek:/poke: arithmetic */
OBJPTR oaddr(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum((DALE_LONGEST)(DALE_INTPTR)parameters[0]));
}

/* peek: - the raw byte at a machine address.  Safe mode validates the
   address against the live-allocation registry; dangerous mode reads
   unchecked, exactly like C (manual 2.A.18) */
OBJPTR speek(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *anAddress;
        DALE_LONGEST a;

        anAddress = parameters[1];
        if(!intarg(anAddress,"peek:")) return(NULL);
        a = (DALE_LONGEST)anAddress[0];
        memcheck(a,1,"peek");
        return(MkTmpNum((DALE_LONGEST)
                        *(unsigned char *)(DALE_INTPTR)a));
}

/* poke:byte: - write the low 8 bits of aByte at a machine address.
   Same safe/dangerous split as peek: */
OBJPTR spoke(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *anAddress,*aByte;
        DALE_LONGEST a;

        anAddress = parameters[1];
        aByte = parameters[5];   /* second keyword argument (2.A.8) */
        if(!intarg(anAddress,"poke:byte:")) return(NULL);
        if(!intarg(aByte,"poke:byte:")) return(NULL);
        a = (DALE_LONGEST)anAddress[0];
        memcheck(a,1,"poke");
        *(unsigned char *)(DALE_INTPTR)a =
                (unsigned char)((DALE_LONGEST)aByte[0] & 0xFF);
        return((OBJPTR)aByte);
}

/* memsafe - the current memory mode: 1 safe, 0 dangerous */
OBJPTR smodeq(parameters)
        OBJPTR *parameters[];
{
        return(MkTmpNum((DALE_LONGEST)MemSafe));
}

/* memsafe: - flip the memory mode at run time: nonzero safe, zero
   dangerous.  The registry is maintained from the start, so flipping
   to safe mid-program checks against every object alive then */
OBJPTR smodes(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *anInteger;

        anInteger = parameters[1];
        if(!intarg(anInteger,"memsafe:")) return(NULL);
        MemSafe = ((DALE_LONGEST)anInteger[0] != 0) ? TRUE : FALSE;
        return((OBJPTR)parameters[0]);
}
