#include "stdio.h"
#include "dale.h"

sexpression(slist,index,searchptr,offset)
int *index,*offset;
OBJPTR searchptr;
OBJPTR slist[];
  {
      OBJPTR ptr;
    while(1) {
      if((ptr=expression(searchptr,offset,*index))==FALSE) return(FALSE);
      slist[(*index)++]=ptr;
      if(*index > 46) {
        *index = 46;
        error("too many statments");
      }
      if(!match(";")) {
        e4(); /* missing ; */
      }
    }
    return(TRUE);
  }

statements(slist,index,searchptr,offset)
int *index,*offset;
OBJPTR searchptr;
OBJPTR slist[];
  {
      OBJPTR *ptr;
    sexpression(slist,index,searchptr,offset);
    if(match("return")) {
      OBJPTR *rptr;
      if((ptr=expression(searchptr,offset,*index))==NULL) {
        e3(); /* expression expected */
        return(TRUE);
      }
      /* wrap the expression in a _return marker so the evaluator can
         unwind out of the enclosing method (non-local return) */
      rptr=NewInstance(dRETURN,2*POINTERSIZE);
      rptr[0]=ptr;
      rptr[1]=NULL;
      slist[(*index)++]=rptr;
      if(!match(";"))
        e4(); /* missing ; */
      return(TRUE);
    }
    ptr=NewInstance(dEXPR,2*POINTERSIZE);
    ptr[0]=dSELF;
    ptr[1]=NULL;
    slist[(*index)++]=ptr;
    return(TRUE);
  }

message(list,idx,searchptr,offset)
int *idx,*offset;
OBJPTR searchptr;
OBJPTR list[];
  {
      /* global char id[] */
      OBJPTR *ptr;
    if(!keyword(id)) return(FALSE);
    if((ptr=blockvar(id,searchptr)))
      list[(*idx)++]=ptr;
    else
      list[(*idx)++]=add(table,id);
    if(message(list,idx,searchptr,offset)) return(TRUE);
    if(parameter(list,idx,searchptr,offset)) return(TRUE);
    return(TRUE);
  }

parameter(list,idx,searchptr,offset)
int *idx,*offset;
OBJPTR searchptr;
OBJPTR list[];
  {
    if(!primary(list,idx,searchptr,offset)) return(FALSE);
    message(list,idx,searchptr,offset);
    return(TRUE);
  }

primary(list,idx,searchptr,offset)
int *idx,*offset;
OBJPTR searchptr;
OBJPTR list[];
  {
      DALE_LONGEST num;
      int i;
          OBJPTR *ptr;
      /* global char id[] */
    /* prefix complement: ~ x is sugar for the unary message
       x bitnot on the integer class (primitive 27, manual 2.A.16).
       It binds tighter than any binary operator, so the operand is
       a single primary: ~ ~ x nests through this recursion, and a
       bigger expression takes parentheses: ~ (a + b). */
    if(match("~")) {
      if(!primary(list,idx,searchptr,offset)) {
        error("~ requires an operand");
        return(TRUE);
      }
      list[(*idx)++]=add(table,"bitnot");
      return(TRUE);
    }
    if(identifier(id)) {
      if((ptr=blockvar(id,searchptr)))
        list[(*idx)++]=ptr;
      else
        list[(*idx)++]=add(table,id);
      return(TRUE);
    }
    else if((i=number(&num))) {
      /* 1: integer literal -> MkNum.  2: real literal (manual
         2.A.20) -> MkFloat, the value in lexreal */
      if(i==2) list[(*idx)++]=MkFloat(lexreal);
      else     list[(*idx)++]=MkNum(num);
      return(TRUE);
    }
    else if(block(&ptr,searchptr,offset)) {
      list[(*idx)++]=ptr;
      return(TRUE);
    }
    else if(match("(")) {
      if((ptr=expression(searchptr,offset,*idx))==FALSE) {
        e3();  /* expression expected */
        return(TRUE);
      }
      list[(*idx)++]=ptr;
      if(!match(")")) {
        error("closing parin expected");
        return(TRUE);
      }
      return(TRUE);
    }
    else if(ch==quote) {
      gch;
      i=0;
      while(ch!=quote)
        id[i++]=gch;
      gch;
      id[i]=NULL;
      list[(*idx)++]=MkString(id,i);
    }
    else
      return(FALSE);
  }

/* blockstruct [0]=number of statements            */
/*             [1]=pointer to variable list        */
/*             [2...n]=pointers to statement lists */

block(ptr,searchptr,offset)
    int *offset;
    OBJPTR searchptr;
    OBJPTR *ptr;
  {
      int size;
      OBJPTR list[48],vptr;

    printf("block(0x%lx, 0x%lx, 0x%lx)\n",ptr,searchptr,offset); fflush(stdout);          
    size=0;
    /* a block opens with ($ or { and closes with $) or } - the two
       forms are aliases, so they nest and mix freely (manual 2.A.19) */
    if(!match("($") && !match("{")) return(FALSE);
    vardeclaration(list,&size,offset);
    vptr=MkInstance(list,size,searchptr);
    printf("MkInstance returned 0x%lx searchptr\n",vptr); fflush(stdout);    
    size=0;
    statements(list,&size,vptr,offset);
    if(!match("$)") && !match("}"))
      error("$) or } expected");
    *ptr=MkBlock(vptr,list,size);
    return(TRUE);
  }

vardeclaration(list,size,offset)
int *size,*offset;
OBJPTR list[];
  {
    *size=0;
    if(!match("var")) return(FALSE);
    if(!varlist(list,32,size,offset))
      e2(); /* missing variable name */
    if(!match("."))
      error("missing period");
    return(TRUE);
  }

varlist(list,max,index,offset)
int max,*index;
OBJPTR list[];
int *offset;
  {
      /* global char id[] */

    if(!identifier(id)) return(FALSE);
    list[*index]=add(table,id);
    if(identifier(id)) list[*index+1]=add(table,id);
    else list[*index+1]=add(table,"object");
    list[*index+2] = (OBJPTR)*offset;
    (*offset)++;
    if(*index<max-3) *index = *index + 3;
    else error("too many variables");
    if(!match(";")) return(TRUE);
    if(!varlist(list,max,index,offset)) {
      e2(); /* missing variable name */
      return(TRUE);
    }
    return(TRUE);
  }

domainswitch()
  {
    if(match("external")) {
      domain=EXTERNAL;
      return(TRUE);
    }
    else if(match("internal")) {
      domain=INTERNAL;
      return(TRUE);
    }
    else return(FALSE);
  }

methods(list,max,index)
  int max,*index;
  OBJPTR list[];

  {
      int size,offset;
      OBJPTR blockptr;
      OBJPTR msgs[32];

      
    size=0;
    offset=0;
    if(!mpattern(msgs,&size)) return(0);
    MkMsg(msgs,size,list,*index);
    printf("msgs size %d index %d\n",size, *index);
    fflush(stdout);
    currentmsg=list[*index];
    argtypelist();
    *index = *index+2;
    if(*index >= max) {
      error("too many methods");
      (*index)-=2;
    }
    if(block(&blockptr,NULL,&offset)) MkProc(blockptr,list,*index-1);
    else if(primitive(&blockptr)) MkProc(blockptr,list,*index-1);
    /* currentmsg is live only while the method's own pattern and
       body are being parsed: blockvar() resolves identifiers against
       it (parameter names, and since 2.A.3 the self binding).  Clear
       it here so a top-level statement can never resolve against the
       stale pattern of the last method parsed - until now an
       identifier matching a parameter name of the most recently
       parsed method silently misbound to that method's frame slot at
       the top level. */
    currentmsg=NULL;
    return(1);
  }

fmethod()
  {
      int index,offset;
      OBJPTR blockptr;
      OBJPTR msgs[4];
    offset=0;
    if(!ppattern(msgs,&index)) return(0);
    MkMsg(msgs,index,msgs,index); /*fix later*/
    argtypelist();
    if(block(&blockptr,NULL,&offset)) { MkProc(NULL,NULL,NULL); return(1); }
    if(primitive()) { MkProc(NULL,NULL,NULL); return(1); }
    return(1);
  }


argtypelist()
  {
      int size;
      int offset;
      OBJPTR list[64];
    offset=0;
    return(varlist(list,64,&size,&offset));
  }


#include "hash.h"   /* STRPTR - symbol bucket string index, for the pass below */

/*
 *  Binary operator precedence - manual 2.A.14.
 *
 *  message() appends expression elements FLAT, one element per
 *  token, and the evaluator walks them left to right - so before
 *  this pass x + y * z evaluated as (x + y) * z.  binreassoc()
 *  runs at parse time, just before MkExpr(), and re-associates
 *  chains of the binary operators below into a C-like hierarchy:
 *  an operator that binds tighter than the one in hand is pulled
 *  into a nested sub-expression (MkExpr) as the right-hand operand.
 *  Operators at the same level stay flat in the chain, which the
 *  evaluator walks left to right, so every level is
 *  left-associative, as in C.  Parentheses already nest through
 *  primary()'s "(" case, and anything that is not a table operator
 *  below - unary selectors, keyword messages, ++/--, operands -
 *  is copied through unchanged, so the only programs whose results
 *  change are those that mixed operators of different levels
 *  without parentheses.
 *
 *      level 8 (tightest):  *  /  %
 *      level 7:             +  -
 *      level 6:             <<  >>
 *      level 5:             <  <=  >  >=
 *      level 4:             ==  !=
 *      level 3:             &
 *      level 2:             ^
 *      level 1 (loosest):   |
 *
 *  The evaluator needs no change: a nested expression element in a
 *  binary argument slot is evaluated by the same eval() recursion
 *  that already handles parenthesized sub-expressions and the right
 *  side of <-.  A table operator reaches the element list only as
 *  a symbol bucket stamped dSYMBOL, which is what isbinop() tests,
 *  so integers, strings, variables and sub-expressions are never
 *  mistaken for operators.  Table operators must be space-delimited
 *  tokens, as they always have been (keyword() reads to the next
 *  blank).
 */

static int binprec(sel)
  char *sel;
{
  if(strcmp(sel,"*")==0 || strcmp(sel,"/")==0 || strcmp(sel,"%")==0)
    return(8);
  if(strcmp(sel,"+")==0 || strcmp(sel,"-")==0)
    return(7);
  if(strcmp(sel,"<<")==0 || strcmp(sel,">>")==0)
    return(6);
  if(strcmp(sel,"<")==0 || strcmp(sel,"<=")==0
     || strcmp(sel,">")==0 || strcmp(sel,">=")==0)
    return(5);
  if(strcmp(sel,"==")==0 || strcmp(sel,"!=")==0)
    return(4);
  if(strcmp(sel,"&")==0)
    return(3);
  if(strcmp(sel,"^")==0)
    return(2);
  if(strcmp(sel,"|")==0)
    return(1);
  return(0);
}

/*  selstr - the name string of a dSYMBOL symbol bucket  */
static char *selstr(e)
  OBJPTR e;
{
  return((char *)((OBJPTR *)e)[STRPTR]);
}

/*  isbinop - is e a binary-operator selector from the table above?  */
static int isbinop(e)
  OBJPTR e;
{
  if(e == NULL) return(0);
  if(ClassSymbol(e) != dSYMBOL) return(0);
  return(binprec(selstr(e)) != 0);
}

/*
 *  binrun - copy one run of table operators starting at list[i]
 *  into out at *poutn.  When the operator AFTER the argument binds
 *  tighter than the operator in hand, the argument and that tighter
 *  run become a nested sub-expression (recursive call with the
 *  minimum level raised past the current operator); operators at
 *  the same or lower level end the run and are left for the caller.
 *  Returns the index of the first unconsumed element.
 */
static int binrun(list,n,out,poutn,i,min)
  OBJPTR list[],out[];
  int n,*poutn,i,min;
{
  OBJPTR sub[48];
  int subn,lvl;

  while(i+1 < n && isbinop(list[i])
        && (lvl = binprec(selstr(list[i]))) >= min) {
    out[(*poutn)++] = list[i];              /* the operator */
    if(i+3 < n && isbinop(list[i+2])
       && binprec(selstr(list[i+2])) > lvl) {
      /*  tighter operator follows the argument:
          x + y * z  becomes  x + (y * z)                    */
      subn = 0;
      sub[subn++] = list[i+1];
      i = binrun(list,n,sub,&subn,i+2,lvl+1);
      out[(*poutn)++] = MkExpr(sub,subn);
    }
    else {
      out[(*poutn)++] = list[i+1];          /* plain argument */
      i += 2;
    }
  }
  return(i);
}

/*
 *  binreassoc - re-associate the binary operators of one
 *  expression element list (list[0] is the subject, the message
 *  tokens follow).  Called from expression() just before MkExpr().
 *  A list with no table operators is left untouched.
 */
int binreassoc(list,count)
  OBJPTR list[];
  int *count;
{
  OBJPTR out[48];
  int n,outn,i,j,found;

  n = *count;
  found = 0;
  for(i=1;i<n;i++)
    if(isbinop(list[i])) { found = 1; break; }
  if(!found) return(0);

  outn = 0;
  out[outn++] = list[0];                    /* the subject */
  i = 1;
  while(i < n) {
    if(isbinop(list[i]) && i+1 < n)
      i = binrun(list,n,out,&outn,i,1);
    else
      out[outn++] = list[i++];              /* not a table operator */
  }
  for(j=0;j<outn;j++) list[j] = out[j];
  *count = outn;
  return(0);
}
