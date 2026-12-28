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
static OBJPTR evalexpr0();

/* non-local return state: set when a _return marker is evaluated;
   unwinds block/statement evaluation until the enclosing method's
   invocation site (or the top level) clears it */
int ReturnFlag = 0;
OBJPTR *ReturnValue = NULL;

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
                else memretain(object[OBJPR]);
                return(object[OBJPR]);
        }
        else if (class == dVAR) {
                        OBJPTR *addr;
                /* a fresh _address wrapper per reference - a run-time
                   VALUE object (manual 2.A.17).  The temporary stack
                   owns it until its statement ends, and it carries one
                   handoff reference for the caller. */
                addr = NewObject(dADDR,POINTERSIZE);
                addr[0] = &locals[(int)object[1]];
                tmppush(addr);
                memretain(addr);
                return(addr);
        }
        else if (class == dADDR) {
                        OBJPTR *address;
            /* eval object at that address */
                address = object[0];
                return(eval(*address,parameters,locals));
        }
        else if (class == dPARAMETER) {
                OBJPTR *pv;
                pv = parameters[(int)object[1]];
                if(pv != NULL) memretain(pv);
                return(pv);
        }
        else if (class == dINSTANCE) {
                OBJPTR *recv,*addr;
                MEMHDR *h;
                int off,slots;
                /* an instance variable reference (manual 2.A.3): the
                   name resolved, at parse time, to slot `off` of the
                   defining class's variable list (blockvar, make.c);
                   new: allocates one payload slot per ivar, so the
                   receiver's slot off is recv[off].  Wrap its address
                   in a _address value so read, <- and ++/-- all work
                   through the existing machinery (call-site deref,
                   assign, ++/-- write-back) exactly as block locals
                   do. */
                recv = parameters[0];
                if(recv == NULL) {
                        printf("instance variable %s with no receiver\n",
                               (char *)object[0]);
                        return(NULL);
                }
                if(ClassSymbol(recv) == dCLASS) {
                        printf("instance variable %s of a class method:"
                               " the receiver is a class, not an"
                               " instance\n",(char *)object[0]);
                        return(NULL);
                }
                off = (int)(long)object[1];
                /* bounds: the receiver's payload slot count comes from
                   its allocation header (new: sized it to its class's
                   ivar count) - this also rejects a receiver whose
                   class does not carry this ivar */
                h = MEMHDRPTR(recv);
                slots = (int)((h->mh_size - MEMHDRSZ - POINTERSIZE)
                              / POINTERSIZE);
                if(off < 0 || off >= slots) {
                        printf("instance variable %s not present in the"
                               " receiver\n",(char *)object[0]);
                        return(NULL);
                }
                addr = NewObject(dADDR,POINTERSIZE);
                addr[0] = &recv[off];
                tmppush(addr);
                memretain(addr);
                return(addr);
        }
        else if (class == dEXPR) {
                return(evalexpr(ExprToList(object),parameters,locals));
        }
        else if (class == dEXPRLIST) {
                return(evalexpr(object,parameters,locals));
        }
        else if (class == dPRIM) {
                OBJPTR *pv;
                pv = (OBJPTR *)(*procedure[(int)(long)object[0]])(parameters);
                if(pv != NULL) memretain(pv);
                return(pv);
        }
        else if (class == dBLOCK) {
                return(evalblock(object,parameters,locals));
        }
        else if (class == dRETURN) {
                /* non-local return: evaluate the wrapped expression,
                   then signal the enclosing method to unwind to its
                   caller */
                OBJPTR *rv;
                rv = (OBJPTR *)eval(object[0],parameters,locals);
                if(!ReturnFlag) {
                        ReturnFlag = 1;
                        ReturnValue = rv;
                }
                return((OBJPTR)rv);
        }
        else {
                if(object != NULL) memretain(object);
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
                tmpadopt(blk);
                if (blk != NULL && ClassSymbol(blk) == dADDR) {
                        blk = (OBJPTR *)eval(blk,parameters,locals);
                        tmpadopt(blk);
                }
        }
        if (blk == NULL || ClassSymbol(blk) != dBLOCK) {
                printf("%s requires a block argument\n",who);
                return(NULL);
        }
        return(blk);
}

OBJPTR evalexpr(expr,penv,locals)
        LIST expr;
        OBJPTR *penv;    /* enclosing frame, where parameter refs resolve */
        OBJPTR *locals;  /* local vars environment  */

{
        OBJPTR *parameters[MAXPARAMS],*newlocals[MAXLOCALS];
        OBJPTR r;
        int i;

        /* the frame built here doubles as the parameter array of any
           method invoked from this expression (evalexpr0 fills it in);
           start both halves clean so unfilled parameter slots read as
           NULL and the scope-close teardown below never reads garbage */
        for(i=0;i<MAXPARAMS;i++)
                parameters[i] = NULL;
        for(i=0;i<MAXLOCALS;i++)
                newlocals[i] = NULL;

        r = evalexpr0(expr,penv,locals,parameters,newlocals);

        /* scope close (manual 2.A.17): this activation frame owns the
           local variables of every method invoked from this
           expression; release them here, at the end of the
           activation */
        for(i=0;i<MAXLOCALS;i++) {
                if(newlocals[i]) {
                        memrelease(newlocals[i]);
                        newlocals[i] = NULL;
                }
        }
        return(r);
}

static OBJPTR evalexpr0(expr,penv,locals,parameters,newlocals)
        LIST expr;
        OBJPTR *penv;    /* enclosing frame, where parameter refs resolve */
        OBJPTR *locals;  /* local vars environment  */
        OBJPTR *parameters[];  /* invocation frame (zeroed by evalexpr) */
        OBJPTR *newlocals[];   /* this activation's local variable slots */

{
        OBJPTR *methodtemplate,*methodblock,*class,*classym;
        OBJPTR *invargs[MAXPARAMS];  /* send inputs, kept alive for the
                                        callee (a method may rebind its
                                        receiver or arguments mid-call) */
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

        /* the invocation frame arrives zeroed from evalexpr() */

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
                        else {
                                parameters[0] = eval(subj,penv,locals);
                                tmpadopt(parameters[0]);
                        }
                }
                else {
                        parameters[0] = eval(subj,penv,locals);
                        tmpadopt(parameters[0]);
                }
        }
        tmp = expr;
        expr = NEXT(expr);  /* strip off subject */
        FreeInstance(tmp);

        /* single object expressions (return the object) */
        while (expr != NULL) {
                if(ReturnFlag) return(ReturnValue);  /* unwind */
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
                        parameters[0] = eval(*address,penv,locals);
                        if(parameters[0] == NULL) {
                                printf("unbound variable\n");
                                return(NULL);
                        }
                        tmpadopt(parameters[0]);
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
                        if ((argblk = blockarg(&expr,penv,locals,
                                        wantTrue ? "ifTrue:" : "ifFalse:"))
                                        == NULL)
                                return(NULL);
                        if ((*((BOOLEAN *)parameters[0])) ? wantTrue
                                                         : !wantTrue) {
                                parameters[0] =
                                        (OBJPTR *)eval(argblk,penv,
                                                       locals);
                                /* adopt the value (its handoff
                                   reference becomes ours); on a
                                   non-local return the value and its
                                   reference ride up untouched */
                                if(!ReturnFlag)
                                        tmpadopt(parameters[0]);
                        }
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
                                       " block, e.g. ($ i < 10; $) or"
                                       " { i < 10; } %s"
                                       " ($ ... $) or { ... }\n",
                                        isTrueLoop ? "whileTrue:"
                                                   : "whileFalse:",
                                        isTrueLoop ? "whileTrue:"
                                                   : "whileFalse:");
                                return(NULL);
                        }
                        condblk = parameters[0];
                        if ((argblk = blockarg(&expr,penv,locals,
                                        isTrueLoop ? "whileTrue:"
                                                   : "whileFalse:"))
                                        == NULL)
                                return(NULL);
                        for(;;) {
                                cond = (OBJPTR *)eval(condblk,penv,
                                                      locals);
                                if(ReturnFlag) {
                                        if(cond != NULL
                                           && cond != ReturnValue)
                                                memrelease(cond);
                                        break;
                                }
                                if (cond == NULL) {
                                        printf("loop condition evaluated"
                                               " to NULL\n");
                                        return(NULL);
                                }
                                if (ClassSymbol(cond) == dADDR) {
                                        OBJPTR *cw;
                                        cw = cond;
                                        cond = (OBJPTR *)eval(cond,
                                                        penv,locals);
                                        memrelease(cw);
                                }
                                if (cond == NULL
                                    || ClassSymbol(cond) != dBOOLEAN) {
                                        memrelease(cond);
                                        printf("loop condition must be a"
                                               " boolean\n");
                                        return(NULL);
                                }
                                if (isTrueLoop
                                    ? (*((BOOLEAN *)cond) == 0)
                                    : (*((BOOLEAN *)cond) != 0))
                                        break;  /* condition no longer holds */
                                /* this iteration's condition object is
                                   done with - release it before the
                                   body runs (manual 2.A.17) */
                                memrelease(cond);
                                {
                                        OBJPTR *bd;
                                        bd = (OBJPTR *)eval(argblk,
                                                       penv,locals);
                                        if(ReturnFlag) {
                                                if(bd != NULL
                                                   && bd != ReturnValue)
                                                        memrelease(bd);
                                                break;
                                        }
                                        memrelease(bd);
                                }
                        }
                        /* the final condition value is the result; on
                           a non-local return that value (and its
                           reference) rides up untouched instead */
                        if(!ReturnFlag) {
                                parameters[0] = cond;
                                tmpadopt(cond);
                        }
                        continue;
                }
                /* multi-keyword disambiguation: peek one argument
                   ahead for a following keyword (arguments are exactly
                   one list element each), so a send whose first keyword
                   is overloaded - at: vs at:put: - binds to the method
                   whose template the send actually spells out */
                {
                        LIST l2;
                        OBJPTR *sym2;
                        OBJPTR kw2;

                        kw2 = NULL;
                        l2 = NEXT(expr);
                        if(l2 != NULL) l2 = NEXT(l2);
                        if(l2 != NULL) {
                                sym2 = (OBJPTR *)GetValPtr(l2);
                                if(sym2 != NULL
                                   && ClassSymbol((OBJPTR)sym2) == dSYMBOL
                                   && sym2[STRPTR] != NULL) {
                                        char *nm;
                                        int ln;
                                        nm = (char *)sym2[STRPTR];
                                        ln = strlen(nm);
                                        if(ln > 0 && nm[ln-1] == ':')
                                                kw2 = nm;
                                }
                        }
                        if ((methodtemplate = findprimary(class,
                                        primarymsg[STRPTR],kw2,
                                        &methodblock,env)) == NULL) {
                                printf("primary message %s not found for class %s\n",
                                        primarymsg[STRPTR], class ? (char*)class[5] : "(unknown)");
                                return(NULL);
                        }
                }
                if (methodtemplate[1])
                        if(methodtemplate[4]) {
                                /* n-ary keyword message.  The expression
                                   list interleaves keyword parts and
                                   arguments; argument j binds to
                                   parameters[template slot 4*j+1], the
                                   same slot blockvar() gives the method
                                   body's parameter references.  Limited
                                   to 5 arguments by MAXPARAMS. */
                                int pslot;
                                OBJPTR *kw;

                                /* first argument follows the message */
                                tmp = expr;
                                if((expr=NEXT(expr)) == NULL) {
                                        printf("missing parameter for %s message\n",
                                                        primarymsg[STRPTR]);
                                        FreeInstance(tmp);
                                        return(NULL);
                                }
                                FreeInstance(tmp);
                                parameters[1] = eval(GetValPtr(expr),
                                                     penv,locals);
                                tmpadopt(parameters[1]);
                                if(parameters[1] != NULL
                                   && ClassSymbol(parameters[1])==dADDR) {
                                        parameters[1] = eval(parameters[1],
                                                     penv,locals);
                                        tmpadopt(parameters[1]);
                                }
                                tmp = expr;
                                expr=NEXT(expr);
                                FreeInstance(tmp);
                                /* remaining keyword parts and arguments */
                                for(pslot=4;
                                    pslot+1 < MAXPARAMS
                                    && methodtemplate[pslot]!=NULL;
                                    pslot+=4) {
                                        if(expr == NULL) {
                                                printf("missing parameter for %s message\n",
                                                                primarymsg[STRPTR]);
                                                return(NULL);
                                        }
                                        kw = (OBJPTR *)GetValPtr(expr);
                                        if(kw == NULL
                                           || strcmp((char *)kw[STRPTR],
                                                     (char *)methodtemplate[pslot]) != 0) {
                                                printf("keyword %s expected in %s message\n",
                                                                (char *)methodtemplate[pslot],
                                                                primarymsg[STRPTR]);
                                                return(NULL);
                                        }
                                        tmp = expr;
                                        expr=NEXT(expr);
                                        FreeInstance(tmp);
                                        if(expr == NULL) {
                                                printf("missing parameter for %s message\n",
                                                                primarymsg[STRPTR]);
                                                return(NULL);
                                        }
                                        parameters[pslot+1] =
                                                eval(GetValPtr(expr),
                                                     penv,locals);
                                        tmpadopt(parameters[pslot+1]);
                                        if(parameters[pslot+1] != NULL
                                           && ClassSymbol(parameters[pslot+1])
                                                        ==dADDR) {
                                                parameters[pslot+1] =
                                                        eval(parameters[pslot+1],
                                                             penv,locals);
                                                tmpadopt(parameters[pslot+1]);
                                        }
                                        tmp = expr;
                                        expr=NEXT(expr);
                                        FreeInstance(tmp);
                                }
                                /* eval method in a new environment.
                                   Scope close (2.A.17): the frame's
                                   previous bindings are released here.
                                   The send inputs are kept alive for
                                   the callee (a method may rebind its
                                   receiver or arguments mid-call).  A
                                   result that is a variable-reference
                                   wrapper is dereferenced HERE, while
                                   the frame it points into is still
                                   alive: methods return values, not
                                   references into their own
                                   activation. */
                                for(i=0;i<MAXLOCALS;i++) {
                                        if(newlocals[i])
                                                memrelease(newlocals[i]);
                                        newlocals[i] = NULL;
                                }
                                for(i=0;i<MAXPARAMS;i++) {
                                        invargs[i]=parameters[i];
                                        if(invargs[i])
                                                memretain(invargs[i]);
                                }
                                { int pri = ReturnFlag;
                                parameters[0] = eval(methodblock,parameters,
                                                     newlocals);
                                if(ReturnFlag && !pri) {
                                        /* method exited via return */
                                        parameters[0] = ReturnValue;
                                        ReturnFlag = 0;
                                }
                                }
                                for(i=0;i<MAXPARAMS;i++)
                                        if(invargs[i])
                                                memrelease(invargs[i]);
                                if(!ReturnFlag) {
                                        if(parameters[0] != NULL
                                           && ClassSymbol(parameters[0])
                                                        == dADDR) {
                                                OBJPTR *rw;
                                                rw = parameters[0];
                                                parameters[0] =
                                                        eval(rw,penv,
                                                             locals);
                                                memrelease(rw);
                                        }
                                        tmpadopt(parameters[0]);
                                }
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
                                parameters[1] = eval(GetValPtr(expr),penv,locals);
                                tmpadopt(parameters[1]);
                        if(parameters[1] != NULL
                           && ClassSymbol(parameters[1])==dADDR) {
                                parameters[1] = eval(parameters[1],penv,locals);
                                tmpadopt(parameters[1]);
                        }
                                tmp = expr;
                                expr=NEXT(expr);
                                FreeInstance(tmp);
                                /* eval method in a new environment
                                   (frame release, input protection and
                                   wrapper deref as in the n-ary branch
                                   above - manual 2.A.17) */
                                for(i=0;i<MAXLOCALS;i++) {
                                        if(newlocals[i])
                                                memrelease(newlocals[i]);
                                        newlocals[i] = NULL;
                                }
                                for(i=0;i<MAXPARAMS;i++) {
                                        invargs[i]=parameters[i];
                                        if(invargs[i])
                                                memretain(invargs[i]);
                                }
                                { int pri = ReturnFlag;
                                parameters[0] = eval(methodblock,parameters,newlocals);
                                if(ReturnFlag && !pri) {
                                        /* method exited via return */
                                        parameters[0] = ReturnValue;
                                        ReturnFlag = 0;
                                }
                                }
                                for(i=0;i<MAXPARAMS;i++)
                                        if(invargs[i])
                                                memrelease(invargs[i]);
                                if(!ReturnFlag) {
                                        if(parameters[0] != NULL
                                           && ClassSymbol(parameters[0])
                                                        == dADDR) {
                                                OBJPTR *rw;
                                                rw = parameters[0];
                                                parameters[0] =
                                                        eval(rw,penv,
                                                             locals);
                                                memrelease(rw);
                                        }
                                        tmpadopt(parameters[0]);
                                }
                        }
                else {  /* template consists of only a primary message */
                        tmp = expr;
                        expr=NEXT(expr);
                        FreeInstance(tmp);
                        /* scope close + input protection + wrapper
                           deref as in the branches above (2.A.17) */
                        for(i=0;i<MAXLOCALS;i++) {
                                if(newlocals[i])
                                        memrelease(newlocals[i]);
                                newlocals[i] = NULL;
                        }
                        for(i=0;i<MAXPARAMS;i++) {
                                invargs[i]=parameters[i];
                                if(invargs[i])
                                        memretain(invargs[i]);
                        }
                        { int pri = ReturnFlag;
                        parameters[0] = eval(methodblock,parameters,newlocals);
                        if(ReturnFlag && !pri) {
                                /* method exited via return */
                                parameters[0] = ReturnValue;
                                ReturnFlag = 0;
                        }
                        }
                        for(i=0;i<MAXPARAMS;i++)
                                if(invargs[i])
                                        memrelease(invargs[i]);
                        if(!ReturnFlag) {
                                if(parameters[0] != NULL
                                   && ClassSymbol(parameters[0])
                                                == dADDR) {
                                        OBJPTR *rw;
                                        rw = parameters[0];
                                        parameters[0] =
                                                eval(rw,penv,locals);
                                        memrelease(rw);
                                }
                                tmpadopt(parameters[0]);
                        }
                }

                /* ++/-- sent to a variable: write the new value back
                   into the variable's slot (in-place update) */
                if (subjaddr != NULL && parameters[0] != NULL
                    && (strcmp(primarymsg[STRPTR],"++") == 0
                     || strcmp(primarymsg[STRPTR],"--") == 0)) {
                        OBJPTR *slot;
                        slot = (OBJPTR *)subjaddr[0];
                        /* in-place update: the variable's slot owns its
                           value - take the new reference before giving
                           up the old one (manual 2.A.17) */
                        memretain(parameters[0]);
                        if(*slot != NULL) memrelease(*slot);
                        *slot = parameters[0];
                }
        }
        if(ReturnFlag) return(ReturnValue);   /* unwind */
        memretain(parameters[0]);   /* handoff: one ref for our caller */
        return(parameters[0]);
}

OBJPTR evalblock(block,parameters,locals)
        OBJPTR *block,parameters[],locals[]; 

        /* environments don't change in invocation of a block */

{
        int ExprPtr, mark;
        OBJPTR *prev, *v;

        if(ReturnFlag) return(ReturnValue);  /* method already returned */
        prev = NULL;
        for(ExprPtr=2; ExprPtr < (int)block[0] + 2; ExprPtr++) {
                OBJPTR *e = (OBJPTR *)block[ExprPtr];
                /* Skip the implicit 'return self' expression that
                   statements() appends to every block: evaluating it
                   would clobber the result of the last user statement
                   with the value of the global self symbol.  It is
                   recognizable as the two-slot _expr [dSELF, NULL].
                   Blocks with an explicit 'return' never get it
                   appended.  Since 2.A.3 an in-method self reference
                   resolves to a _parameter node for slot 0 (the
                   receiver), so a real `self;` statement no longer
                   collides with this filter - only the parser's
                   implicit wrapper matches it now (a bare top-level
                   `self;` still does, and is skipped). */
                if (e != NULL && ClassSymbol(e) == dEXPR
                    && e[0] == dSELF && e[1] == NULL)
                        continue;
                mark = tmpmark();
                v = eval(e,parameters,locals);
                if(ReturnFlag) {
                        /* unwinding a return: release this (dead)
                           statement's temporaries, drop the value we
                           were holding, and pass the return value's
                           reference up untouched */
                        tmpdrop(mark);
                        memrelease(prev);
                        if(v != NULL && v != ReturnValue)
                                memrelease(v);
                        return(ReturnValue);
                }
                /* the block's value: take our own reference before
                   releasing the statement's, so the value survives the
                   drop; then release this statement's temporaries -
                   intermediate integers die here (manual 2.A.17) -
                   and let the previous statement's value go */
                memretain(v);
                memrelease(v);
                tmpdrop(mark);
                memrelease(prev);
                prev = v;
        }
        return((OBJPTR)prev);
}

OBJPTR findprimary(aClass,PrimaryMsg,kw2,rtnblock,env)
        OBJPTR *aClass;
        OBJPTR PrimaryMsg;
        OBJPTR kw2;   /* the send's second keyword string, or NULL -
                         disambiguates methods that share a first
                         keyword (at: vs at:put:); NULL keeps the old
                         first-match behavior */
        OBJPTR *rtnblock;
        int env;
{
        OBJPTR *ptr,*tmp;
        OBJPTR *super;
        OBJPTR *fb,*fbblk;   /* first same-named entry, if none fits better */
        int i;

        /* look through external methods only for now */

        if (aClass == NULL) return(NULL); /* debug only besure its their */

        fb = NULL;
        fbblk = NULL;
        ptr = aClass[env];
        if(ptr != NULL) {
                for(i = 1; i < (int)ptr[0]*2+1; i+=2) {
                        tmp=ptr[i];  /* tmp=ptr to template */
                        if(strcmp(PrimaryMsg,tmp[0]) != 0) continue;
                        /* the entry whose continuation the send spells
                           out wins (template slot 4 is the second
                           keyword; slot 1 is NULL on unary templates,
                           so the tmp[4] reads below never pass the
                           template's terminator) */
                        if(kw2 != NULL && tmp[1] != NULL
                           && tmp[4] != NULL
                           && strcmp(kw2,tmp[4]) == 0) {
                                *rtnblock = ptr[i+1];
                                return((OBJPTR)tmp);
                        }
                        if(kw2 == NULL
                           && (tmp[1] == NULL || tmp[4] == NULL)) {
                                *rtnblock = ptr[i+1];
                                return((OBJPTR)tmp);
                        }
                        if(fb == NULL) {
                                fb = tmp;
                                fbblk = (OBJPTR *)ptr[i+1];
                        }
                }
        }
        if(fb != NULL) { *rtnblock = (OBJPTR)fbblk; return((OBJPTR)fb); }
        /* not found in this class — follow superclass chain */
        super = aClass[0];
        if(super == NULL) return(NULL);
        if(super[OBJPR] == NULL) return(NULL);
        return(findprimary(super[OBJPR],PrimaryMsg,kw2,rtnblock,env));
}

