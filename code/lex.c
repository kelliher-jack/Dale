#include "stdio.h"
#include "dale.h"

/*
 * Lex Module
 *
 * FILES: lex.c
 *
 * EXTERNAL PROCEDURES:
 *  boolean number(val)      int val[];
 *  boolean identifier(id)   char id[];
 *  boolean keyword(id)      char id[];
 *
 */

int reserved(char *p);

/* lexreal - the value of the real literal number() just scanned
   (manual 2.A.20).  number() returns 2 for a real and leaves the
   value here: its DALE_LONGEST out-parameter cannot carry a
   DALE_REAL, and file-scope state is this codebase's idiom for
   lexer state (line, lptr, domain). */
DALE_REAL lexreal;

int number(val)
  DALE_LONGEST val[];
{
  DALE_LONGEST k;   /* the literal accumulates at machine width
                       (dalearch.h); values beyond the widest integer
                       wrap, as in C.  Was int - the 32-bit truncation
                       point for literals (manual 2.A.15). */
  DALE_REAL r,frac,scale;  /* a real literal (manual 2.A.20): the
                              integer part still accumulates in k at
                              machine width; fraction and exponent
                              accumulate in the preferred real */
  DALE_LONGEST e;          /* exponent magnitude, saturated below */
  int minus,base,esign,i;
  char c;
  k=1;              /* enter the sign-scan loop once; k doubles as its flag */
  minus=1;
  base=10;  /* start with base 10 */
  while(k){
    k=0;
    if(match("+"))k=1;
    if(match("-")){
      minus=(-minus);
      k=1;
    }
  }
  if(numeric(ch)==0)return 0;

  if(ch=='0'){
    gch; /* gobble 0 */
    c=ch; /* examine next char */
    if((c=='x') | (c=='X')){
      base=16;
      gch; /* gobble "x" */
    }
    else base=8;
  }

  while(1){
    c=ch;
    if(numeric(c))
      k=k*base+(c-'0');
    else if(base==16){
      if((c>='A') & (c <='F'))c=c-55;
      else if((c>='a') & (c <='f'))c=c-87;
      else break; /* not hex */
      k=k*base+c;
    }
    else break; /* not diget */
    inbyte(); /* gobble char */
  }
  /* real literal (manual 2.A.20): digits '.' digits [ e|E [+|-] digits ].
     The '.' must be followed by a digit - anywhere else '.' terminates
     declarations and statements, so 3. stays the integer 3 plus the
     terminator, and the digit-dot-digit lookahead changes no 1984
     program.  Hex (base 16) never continues into a fraction; base 8
     here only means a leading 0 (0.5 is the real 0.5).  Return 2:
     the value is in lexreal; val[0] still gets the (wrapped) integer
     part, so callers that only want a count or an index behave as
     before. */
  /* NOTE: numeric() returns the ctype _N BIT MASK (4), not 1 - so it
     must combine with && / || (truthiness), never with & (1 & 4 == 0).
     The 1984 code only ever tests numeric() standalone. */
  if((base!=16) && (ch=='.') && numeric(nch)) {
    gch;                        /* gobble '.' */
    frac=0.0; scale=1.0;
    while(numeric(ch)) {
      frac=frac*10.0+(double)(ch-'0');
      scale=scale*10.0;
      inbyte();                 /* gobble fraction digit */
    }
    r=(DALE_REAL)k+frac/scale;
    if((ch=='e') | (ch=='E')) {
      /* an exponent must be e+digits or e[+|-]digits - one char of
         lookahead on each side of the sign, the identifier() pattern */
      if(numeric(nch) ||
         (((nch=='+') || (nch=='-')) && numeric(line[lptr+2]))) {
        gch;                    /* gobble 'e' */
        esign=1;
        if((ch=='+') | (ch=='-')) {
          if(ch=='-') esign=(-1);
          gch;
        }
        e=0;
        while(numeric(ch)) {
          e=e*10+(ch-'0');
          inbyte();             /* gobble exponent digit */
        }
        /* saturate: past a few thousand the IEEE answer is infinity
           or zero anyway, and the cap bounds the scaling loop */
        if(e>4000) e=4000;
        for(i=0;i<((int)e);i++) {
          if(esign>0) r=r*10.0;
          else        r=r/10.0;
        }
      }
    }
    if(minus<0) r=(-r);
    lexreal=r;
    val[0]=k;
    return 2;
  }
  if (minus<0) k=(-k);
  val[0]=k;
  return 1;
}

int identifier(id)

  char id[];

{
    char *p;
    int  i;

  i=0;
  blanks();
  if(!alpha(ch)) return(FALSE);
  p=line+lptr;
  if (reserved(p))
    return(FALSE);
  id[i++]=gch;
  while((ch=='-')|an(ch))
    id[i++]=gch;
  id[i]='\0';
  return(TRUE);
}

int keyword(id)

  char id[];

{

    char *p;
    int  i;

  i=0;
  blanks();
  /* '{' and '}' join ( ) ; in the guard list: a brace block in
     argument position after a keyword must bounce out of here into
     parameter()/primary() so block() can parse it.  ($ blocks were
     always safe by accident - the '(' guard caught them; braces
     need their own guard (manual 2.A.19). */
  if((ch==';')|(ch=='(')|(ch==')')|(ch==quote)|numeric(ch)|!ch
     |(ch=='{')|(ch=='}')) {
    return(FALSE);
  }
  p=line+lptr;
  if(reserved(p))
    return(FALSE);
  id[i++]=inbyte();
  while((ch!=' ') && (ch!=0))
    id[i++]=inbyte();
  id[i]='\0';
  return(TRUE);
}

int reserved(p)
char *p;
{
  if(streq(p,"return") | streq(p,"var") | streq(p,"instance") |
      streq(p,"endclass") | streq(p,"external") | streq(p,"primitive") |
      streq(p,"internal") | streq(p,"goto") | streq(p,"label"))
    return(TRUE);
  else return(FALSE);
}

