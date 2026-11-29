#include "stdio.h"
#include "dale.h"

extern void dump(OBJPTR table[]);

/* ---- integer arithmetic ---------------------------------------------
   Every integer value is machine-width (DALE_LONGEST, dalearch.h):
   64 bits on LP64/LLP64 hosts, 32 on ILP32, 16 on the small micros.
   The interpreter's old 32-bit truncation -- every operation went
   through (int) casts -- is gone; extraction is a single cast to
   the widest type.  manual 2.A.15. */

OBJPTR iadd(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self,*ptr,*anInteger;

        self = parameters[0];
        anInteger = parameters[1];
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
        ptr = NewObject(dINTEGER,POINTERSIZE);
        ptr[0] = (OBJPTR)((DALE_LONGEST)self[0] - 1);
        return(ptr);
}

OBJPTR iprint(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;

        self = parameters[0];
        printf(DALE_LONGEST_FMT,(DALE_LONGEST)self[0]);
        fflush(stdout);
        return(parameters[0]);
}

OBJPTR ilprint(parameters)
        OBJPTR *parameters[];
{
        OBJPTR *self;

        self = parameters[0];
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
