#include "stdio.h"
#include "dale.h"
#include "hash.h"
/* lists.h is included here for LIST macros, but it also defines inline
 * functions that end up in eval.o.  expr.c must NOT be linked because
 * those same functions would then be duplicated. */
#include "lists.h"

OBJPTR findprimary();
OBJPTR evalexpr();
OBJPTR evalblock();

/* MAXPARAMS and MAXLOCALS are now defined in dale.h */

/* OBJPTR (*procedure[])();  is the array of primitive C procedures */  
/*          for dale primitives.  */


/* conventions  parameters[0] always refers to self */
/* assume that strings only refer to class or function objects */
/*   all other vars have been resolved into local var reference objects, */
/*   parameter reference objects or instance var reference  objects. */

OBJPTR eval(object,parameters,locals)
        OBJPTR *parameters[];
        OBJPTR *locals[];
        OBJPTR *object;

{
        OBJPTR *class;

        if(object == NULL) {
                printf("expression evaluated to NULL\n");
                return(NULL);
        }
        if((class=ClassSymbol(object)) == dSYMBOL) {
                if(object[OBJPR] == NULL)
                        printf("unbound symbol %s\n",object[STRPTR]);
                return(object[OBJPR]);
        }
        else if (class == dVAR) {
                        OBJPTR *addr;
                addr = NewInstance(dADDR,POINTERSIZE);
                addr[0] = &locals[(int)object[1]];
                return(addr);
        }
        else if (class == dADDR) {
                        OBJPTR *address;
            /* eval object at that address */
                address = object[0];
                return(eval(*address,parameters,locals));
        }
        else if (class == dPARAMETER) {
                return(parameters[(int)object[1]]);
        }
        else if (class == dEXPR) {
                return(evalexpr(ExprToList(object),locals));
        }
        else if (class == dEXPRLIST) {
                return(evalexpr(object,locals));
        }
        else if (class == dPRIM) {
                return((*procedure[(int)(long)object[0]])(parameters));
        }
        else if (class == dBLOCK) {
                return(evalblock(object,parameters,locals));
        }
        else {
                return(object);
        }
}
                
/* blockarg - consume the next expression element as a BLOCK argument for
 * a control-flow form, WITHOUT evaluating it first (so the block runs only
 * when the form decides it should).  If the element is not literally a
 * block (e.g. a variable holding one), it is evaluated to obtain the
 * block.  Advances *pexpr past the argument.  Returns the block object,
 * or NULL (message printed) on error.
 */
static OBJPTR *blockarg(pexpr,parameters,locals,who)
        LIST *pexpr;
        OBJPTR *parameters[];
        OBJPTR *locals;
        char *who;
{
        LIST tmp;
        OBJPTR *blk;

        tmp = *pexpr;
        if(((*pexpr)=NEXT(*pexpr)) == NULL) {
                printf("missing block argument for %s\n",who);
                FreeInstance(tmp);
                return(NULL);
        }
        FreeInstance(tmp);
        blk = (OBJPTR *)GetValPtr(*pexpr);
        tmp = *pexpr;
        *pexpr = NEXT(*pexpr);
        FreeInstance(tmp);
        if (blk != NULL && ClassSymbol(blk) != dBLOCK) {
                blk = (OBJPTR *)eval(blk,parameters,locals);
                if (blk != NULL && ClassSymbol(blk) == dADDR)
                        blk = (OBJPTR *)eval(blk,parameters,locals);
        }
        if (blk == NULL || ClassSymbol(blk) != dBLOCK) {
                printf("%s requires a block argument\n",who);
                return(NULL);
        }
        return(blk);
}

OBJPTR evalexpr(expr,locals)
        LIST expr;
        OBJPTR *locals;  /* local vars environment  */

{
        OBJPTR *methodtemplate,*methodblock,*class,*classym;
        OBJPTR *parameters[MAXPARAMS],*newlocals[MAXLOCALS];
        OBJPTR *primarymsg;
        OBJPTR *subjaddr;   /* address of subject variable, for ++/-- */
        OBJPTR *argblk;     /* block argument for control-flow forms */
        OBJPTR *condblk;    /* condition block for whileTrue:/whileFalse: */
        OBJPTR *cond;       /* current loop condition value */
        LIST tmp;
        int i,env;
        int isTrueLoop;


        /* eval self to an object and assign to parameters[0] which     */
        /* always refers to self.                                                                       */
        /* Note the first link in a expression may have a garbage   */
        /* P or PREV pointer.                                                                           */
        /* environments don't change at invocation of a expression  */
        /* the environment is only changed when we enter a new          */
        /* class.                                                                                                       */

        /* Special case: if the subject is a block and the first message is
           whileTrue: or whileFalse:, keep the block UNEVALUATED so the
           condition can be re-evaluated on each loop iteration. */
        {
                OBJPTR *subj;
                LIST nxt;
                OBJPTR *m;

                subj = (OBJPTR *)GetValPtr(expr);
                nxt  = NEXT(expr);
                if (subj != NULL && nxt != NULL
                    && ClassSymbol(subj) == dBLOCK) {
                        m = (OBJPTR *)GetValPtr(nxt);
                        if (m != NULL && m[STRPTR] != NULL
                            && (strcmp((char *)m[STRPTR],"whileTrue:") == 0
                             || strcmp((char *)m[STRPTR],"whileFalse:") == 0))
                                parameters[0] = subj;  /* keep the block */
                        else
                                parameters[0] = eval(subj,parameters,locals);
                }
                else
                        parameters[0] = eval(subj,parameters,locals);
        }
        tmp = expr;
        expr = NEXT(expr);  /* strip off subject */
        FreeInstance(tmp);

        /* single object expressions (return the object) */
        while (expr != NULL) {
                primarymsg = GetValPtr(expr);
                subjaddr = NULL;  /* no variable address for this message yet */
                class = GetClass(parameters[0]);
                classym = ClassSymbol(parameters[0]);
                if(classym == dCLASS) {
                        env = XCLASS;
                        class = parameters[0]; /* self is a class */
                }
                else env = EXTERNAL;
                primarymsg=(GetValPtr(expr));
                /* special case for assignment operater and addresses */
                if (primarymsg == dASIGN) {
                        if (classym != dADDR) {
                                printf("illegal assignment must be a lval\n");
                                return(NULL);
                        }
                }
                else if (classym == dADDR) {
                        OBJPTR *address;
                    /* eval object at that address; remember the address
                       so ++/-- can write their result back in place */
                        subjaddr = parameters[0];
                        address = parameters[0][0];
                        if(*address == NULL) {
                                printf("unbound variable\n");
                                return(NULL);
                        }
                        parameters[0] = eval(*address,parameters,locals);
                        if(parameters[0] == NULL) {
                                printf("unbound variable\n");
                                return(NULL);
                        }
                        class = GetClass(parameters[0]);
                }

                /* refresh the receiver's class symbol after a possible
                   address dereference above */
                classym = ClassSymbol(parameters[0]);

                /* ---- block-based control flow (evaluator built-ins) ----
                   ifTrue: / ifFalse: take a boolean receiver and a block
                   argument; the block runs only when the condition matches.
                   whileTrue: / whileFalse: take a condition BLOCK receiver
                   (re-evaluated each iteration, Smalltalk-style) and a
                   body block argument.                                   */
                if (strcmp((char *)primarymsg[STRPTR],"ifTrue:") == 0
                 || strcmp((char *)primarymsg[STRPTR],"ifFalse:") == 0) {
                        int wantTrue =
                          (strcmp((char *)primarymsg[STRPTR],"ifTrue:") == 0);

                        if (parameters[0] == NULL
                            || ClassSymbol(parameters[0]) != dBOOLEAN) {
                                printf("%s receiver must be a boolean\n",
                                        wantTrue ? "ifTrue:" : "ifFalse:");
                                return(NULL);
                        }
                        if ((argblk = blockarg(&expr,parameters,locals,
                                        wantTrue ? "ifTrue:" : "ifFalse:"))
                                        == NULL)
                                return(NULL);
                        if ((*((BOOLEAN *)parameters[0])) ? wantTrue
                                                         : !wantTrue)
                                parameters[0] =
                                        (OBJPTR *)eval(argblk,parameters,
                                                       locals);
                        /* otherwise the boolean itself is the result */
                        continue;
                }
                if (strcmp((char *)primarymsg[STRPTR],"whileTrue:") == 0
                 || strcmp((char *)primarymsg[STRPTR],"whileFalse:") == 0) {
                        isTrueLoop =
                          (strcmp((char *)primarymsg[STRPTR],"whileTrue:")
                                        == 0);

                        if (parameters[0] == NULL
                            || ClassSymbol(parameters[0]) != dBLOCK) {
                                printf("%s receiver must be a condition"
                                       " block, e.g. ($ i < 10; $) %s"
                                       " ($ ... $)\n",
                                        isTrueLoop ? "whileTrue:"
                                                   : "whileFalse:",
                                        isTrueLoop ? "whileTrue:"
                                                   : "whileFalse:");
                                return(NULL);
                        }
                        condblk = parameters[0];
                        if ((argblk = blockarg(&expr,parameters,locals,
                                        isTrueLoop ? "whileTrue:"
                                                   : "whileFalse:"))
                                        == NULL)
                                return(NULL);
                        for(;;) {
                                cond = (OBJPTR *)eval(condblk,parameters,
                                                      locals);
                                if (cond == NULL) {
                                        printf("loop condition evaluated"
                                               " to NULL\n");
                                        return(NULL);
                                }
                                if (ClassSymbol(cond) == dADDR)
                                        cond = (OBJPTR *)eval(cond,
                                                        parameters,locals);
                                if (cond == NULL
                                    || ClassSymbol(cond) != dBOOLEAN) {
                                        printf("loop condition must be a"
                                               " boolean\n");
                                        return(NULL);
                                }
                                if (isTrueLoop
                                    ? (*((BOOLEAN *)cond) == 0)
                                    : (*((BOOLEAN *)cond) != 0))
                                        break;  /* condition no longer holds */
                                (void)eval(argblk,parameters,locals);
                        }
                        parameters[0] = cond;  /* final condition value */
                        continue;
                }
                if ((methodtemplate = findprimary(class,primarymsg[STRPTR],
                                                  &methodblock,env)) == NULL) {
                        printf("primary message %s not found for class %s\n",
                                        primarymsg[STRPTR], class ? (char*)class[5] : "(unknown)");
                        return(NULL);
                }
                if (methodtemplate[1])
                        if(methodtemplate[4]) {
                                printf("n-ary parameters not implemented yet\n");
                                return(NULL);
                        }
                        else {  /* binary operater */
                                tmp = expr;
                                if((expr=NEXT(expr)) == NULL) {
                                        printf("missing parameter for %s message\n",
                                                        primarymsg[STRPTR]);
                                        FreeInstance(tmp);
                                        return(NULL); /* make a error object rem free list */
                                }
                                FreeInstance(tmp);
                                /* eval parameter in current environment */
                                parameters[1] = eval(GetValPtr(expr),parameters,locals);
                        if(ClassSymbol(parameters[1])==dADDR)
                                parameters[1] = eval(parameters[1],parameters,locals);
                                tmp = expr;
                                expr=NEXT(expr);
                                FreeInstance(tmp);
                                /* eval method in a new environment */
                                for(i=0;i<MAXLOCALS;i++)
                                        newlocals[i] = NULL;
                                parameters[0] = eval(methodblock,parameters,newlocals);
                        }
                else {  /* template consists of only a primary message */
                        tmp = expr;
                        expr=NEXT(expr);
                        FreeInstance(tmp);
                        for(i=0;i<MAXLOCALS;i++)
                                newlocals[i] = NULL;
                        parameters[0] = eval(methodblock,parameters,newlocals);
                }

                /* ++/-- sent to a variable: write the new value back
                   into the variable's slot (in-place update) */
                if (subjaddr != NULL && parameters[0] != NULL
                    && (strcmp(primarymsg[STRPTR],"++") == 0
                     || strcmp(primarymsg[STRPTR],"--") == 0)) {
                        OBJPTR *slot;
                        slot = (OBJPTR *)subjaddr[0];
                        *slot = parameters[0];
                }
        }
        return(parameters[0]);
}

OBJPTR evalblock(block,parameters,locals)
        OBJPTR *block,parameters[],locals[]; 

        /* environments don't change in invocation of a block */

{
        int ExprPtr;
        OBJPTR result;

        result = NULL;
        for(ExprPtr=2; ExprPtr < (int)block[0] + 2; ExprPtr++) {
                OBJPTR *e = (OBJPTR *)block[ExprPtr];
                /* Skip the implicit 'return self' expression that
                   statements() appends to every block: evaluating it
                   would clobber the result of the last user statement
                   (the 'self' symbol is not bound to the receiver in
                   this implementation).  It is recognizable as the
                   two-slot _expr [dSELF, NULL].  Blocks with an
                   explicit 'return' never get it appended. */
                if (e != NULL && ClassSymbol(e) == dEXPR
                    && e[0] == dSELF && e[1] == NULL)
                        continue;
                result = eval(e,parameters,locals);
        }
        return(result);
}

OBJPTR findprimary(aClass,PrimaryMsg,rtnblock,env)
        OBJPTR *aClass;
        OBJPTR PrimaryMsg;
        OBJPTR *rtnblock;
        int env;
{
        OBJPTR *ptr,*tmp;
        OBJPTR *super;
        int i;

        /* look through external methods only for now */

        if (aClass == NULL) return(NULL); /* debug only besure its their */

        ptr = aClass[env];
        if(ptr != NULL) {
                for(i = 1; i < (int)ptr[0]*2+1; i+=2) {
                        tmp=ptr[i];  /* tmp=ptr to template */
                        if(strcmp(PrimaryMsg,tmp[0]) == 0) {
                                *rtnblock = ptr[i+1];
                                return(tmp);
                        }
                }
        }
        /* not found in this class — follow superclass chain */
        super = aClass[0];
        if(super == NULL) return(NULL);
        if(super[OBJPR] == NULL) return(NULL);
        return(findprimary(super[OBJPR],PrimaryMsg,rtnblock,env));
}

