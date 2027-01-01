#include "stdio.h"
#include "dale.h"
#include "hash.h"
 
  char dip1[dipsize],dip2[dipsize],quote;
  int  dip1ptr,dip2ptr;
  char line[linesize];
  char mline[linesize];
  char id[linesize];
  int  OptionL;  /* command line options */
  int  DumpFlag; /* TRUE => dump(table) after parse() - set by the
                    sys dumpend primitive or -dumptable option */
  int  MemSafe;  /* TRUE => safe memory mode: raw address accesses and
                    array/byte indices are bounds-checked (manual
                    2.A.18) - set by the -safe option, flipped at run
                    time by the sys memsafe: primitive */
  int  CensusFlag; /* TRUE => memcensus() after parse() - one stderr
                      line per live object, by class name: the
                      end-of-run residue (leak diagnosis) */
  int  lptr,mptr;
  int  errcnt,
           eof,
       cmode;

  FILE  *inp,    /* source input file id   */
        *outp, /* output file id         */
        *inp2;   /* aux file id (includes) */

  char  maindir[DIRSIZE];  /* directory of the main source file */
  char  srcdir[DIRSIZE];   /* directory of the file being read  */
    
  OBJPTR *currentclass;
  OBJPTR *currentmsg;
  OBJPTR *currentobject;  /* current object in eval print loop */

  int domain;

  char *dCLASS,*dMETHODS,*dSTRING,*dFUNCTION,*dBLOCK,*dCODE,*dDALE;
  char *dVARIABLES,*dMSG,*dEXPR,*dRETURN,*dASIGN,*dINTEGER,*dSELF;
  char *dLABEL,*dGOTO,*dVAR,*dPARAMETER,*dPRIM,*dSYMBOL,*dINSTANCE;
  char *dEXPRLIST,*dBOOLEAN,*dADDR,*dARRAY,*dBYTES,*dREAL;

  OBJPTR iadd(),isub(),imult(),idiv(),imod(),iequ(),inotequ(),iless();
  OBJPTR ilessequ(),igreater(),inotless(),iincr(),idecr(),iprint();
  OBJPTR ilprint(),bprint(),slprint(),oprint(),assign(),sysdump(),new(),dumpend();
  OBJPTR iand(),ior(),ixor(),ishl(),ishr(),ibitnot();
  OBJPTR charbits(),shortbits(),intbits(),longbits(),longestbits();
  OBJPTR addrbits(),floatbits(),doublebits();
  OBJPTR liveobjs();
  OBJPTR anew(),ael(),aelput(),bnew(),bbyte(),bbyteput(),acount();
  OBJPTR osizeof(),oaddr(),speek(),spoke(),smodeq(),smodes();
  OBJPTR (*procedure[])() = {
        iadd,isub,imult,idiv,imod,iequ,inotequ,iless,
        ilessequ,igreater,inotless,iincr,idecr,iprint,
        ilprint,bprint,slprint,oprint,assign,sysdump,new,dumpend,
        /* bitwise and shift operators, 22-27 (manual 2.A.16) */
        iand,ior,ixor,ishl,ishr,ibitnot,
        /* machine architecture widths, 28-35 (manual 2.A.15) */
        charbits,shortbits,intbits,longbits,longestbits,
        addrbits,floatbits,doublebits,
        /* live object count, 36 (manual 2.A.17) */
        liveobjs,
        /* arrays, byte buffers, sizeof and the memory mode,
           37-49 (manual 2.A.18) */
        anew,ael,aelput,bnew,bbyte,bbyteput,acount,
        osizeof,oaddr,speek,spoke,smodeq,smodes
  };

  OBJPTR table[tblsize];
  

/*
 * Top level of DALE interpreter
 * (C) 1983 Jack S. Kelliher
 */

main(argc,argv)
     int argc;
     char *argv[];

{

  int i;
  char s[120],t[120];  
  FILE *fopen();

  init_table(table,tblsize);

  /* initialization of predefined diphthongs (,),;,($ and } */
  /* dip1 holds the single-character delimiters preprocess()
     blank-pads so they lex as their own tokens even written tight.
     '&' has been there since 1984; '|' '^' '~' joined it with the
     bitwise operators (manual 2.A.16); '{' '}' joined as block
     delimiters aliasing ($ and $) (manual 2.A.19).  Two-character
     operators (== != <= >= ++ -- << >>) are not padded: they must
     stay space-delimited tokens, as they always have. */
  dip1[0]='(';
  dip1[1]=')';
  dip1[2]=';';
  dip1[3]='&';
  dip1[4]='$';
  dip1[5]='|';
  dip1[6]='^';
  dip1[7]='~';
  dip1[8]='{';
  dip1[9]='}';
  dip1ptr=10;
  dip2[0]='(';
  dip2[1]='$';
  dip2[2]='$';
  dip2[3]=')';
  dip2[4]='<';
  dip2[5]='-';
  dip2ptr=6;
  quote='"';

  /* _symbol must be created FIRST: insert() stamps every new bucket
     with the class of the dSYMBOL global, so any bucket added before
     this line carries a NULL class stamp.  Until Nov 2026 dSYMBOL was
     the 21st add, leaving dCLASS through dSELF (15 buckets, including
     "self", "integer" and "string") unstamped, so eval() fell through
     every class branch for them (manual 2.A.11).  The _symbol bucket
     itself gets a NULL stamp - harmless, it is only ever compared
     against, never evaluated. */
  dSYMBOL=add(table,"_symbol");
  dCLASS=add(table,"_class");
  dMETHODS=add(table,"_methods");
  dSTRING=add(table,"string");
  dFUNCTION=add(table,"_function");
  dCODE=add(table,"_code");
  dDALE=add(table,"_dale");
  dBLOCK=add(table,"_block");
  dVARIABLES=add(table,"_variables");
  dMSG=add(table,"_msg");
  dEXPR=add(table,"_expr");
  dEXPRLIST=add(table,"_exprlist");   
  dRETURN=add(table,"_return");
  dASIGN=add(table,"_asign");
  dINTEGER=add(table,"integer");
  dSELF=add(table,"self");
  dLABEL=add(table,"_label");
  dGOTO=add(table,"_goto");
  dVAR=add(table,"_var");
  dPARAMETER=add(table,"_parameter");
  dPRIM=add(table,"_primitive");
  dINSTANCE=add(table,"_instance");
  dBOOLEAN=add(table,"boolean");
  dADDR=add(table,"_address");
  /* the array and byte-buffer classes (manual 2.A.18): stamped on
     objects created by the array new: / bytes new: primitives; the
     class definitions arrive when the program's own "class array" /
     "class bytes" declarations (basedefs.d) fill these same buckets */
  dARRAY=add(table,"array");
  dBYTES=add(table,"bytes");
  /* the real-number class (manual 2.A.20): stamped on the objects
     MkFloat/MkTmpFloat build and on what the polymorphic arithmetic
     primitives return; the class definition arrives when a program's
     own "class real" declaration (FloatTest.d) fills this same
     bucket */
  dREAL=add(table,"real");

  inp=inp2=NULL;
  currentobject=NULL;

  lptr=mptr=errcnt=eof=cmode=0;
  OptionL=0;
  DumpFlag=0;
  MemSafe=0;
      
  fputs("\f",stderr);
  fputs("                                   DALE\n",stdout);
  fputs("                    Copyright (C) 1984 Jack S. Kelliher\n",stdout);
  fputs("                           All Rights Reserved\n\n",stdout);

  for (i=1;i<argc;i++) {
    getarg(i,s,100,argc,argv);
    /* command line options - recognized anywhere among the args,
       skipped as file names */
    if(strcmp(s,"-dumptable")==0) { DumpFlag=TRUE; continue; }
    if(strcmp(s,"-L")==0)         { OptionL=TRUE;  continue; }
    if(strcmp(s,"-safe")==0)      { MemSafe=TRUE;  continue; }
    if(strcmp(s,"-census")==0)    { CensusFlag=TRUE; continue; }
    if(strcmp(s,"-nodesugar")==0) { DesugarOn=FALSE; continue; }
    /* normalize(s,"D"); */
    strcpy(t,s);
    /* record the source file's directory for #include resolution */
    { char *sl;
      sl=strrchr(s,'/');
      if(sl==NULL) maindir[0]=0;
      else { strncpy(maindir,s,(int)(sl-s)); maindir[sl-s]=0; }
    }
    strcpy(srcdir,maindir);
    if ((inp=fopen(s,"r"))==NULL) {
      fprintf(stdout,"  can't open file %s\n",s);
      exit(1);
    }
    /* the desugarer (manual 2.A.21): statement-position C-style
       if/while/for rewritten into base-Dale text before the pipeline
       sees it.  dsOpen returns this same stream, rewound and
       byte-identical, unless the file actually carries a construct -
       so every banner, include path and pre-existing golden is
       untouched.  -nodesugar (above) keeps a file raw. */
    inp = dsOpen(inp);
    s[find(s,100,'.')]=0;
    normalize(s,"IMM");
/*      if ((outp=fopen(s,"w"))==NULL) {
                putc(EOL,stdout);
                fputs(" can't open ",stdout);
                fputs(s,stdout);
                exit(1);
        }
*/
    printf("\n  %s -> %s\n\n",t,s);
    parse();
    putchar(EOL);
    ersum();

    /* dump the symbol table when requested — the .d source set
       DumpFlag via the sys dumpend primitive, or -dumptable was
       given on the command line.  Shows all classes, their
       instance variables, methods, and code blocks (manual
       2.A.13).  The flag is sticky: it stays set for any later
       files named on the same command line. */
    if(DumpFlag) dump(table);

    /* census of every live allocation, by class name, on stderr:
       the end-of-run residue (manual 2.A.3 leak diagnosis).  stderr
       on purpose - it never touches a golden. */
    if(CensusFlag) memcensus();

    if(inp) fclose(inp);
/*      fclose(outp); */
  }
/*      if (inp == NULL) {  */
  if (argc <= 1) {
    inp = stdin;
    parse();
    ersum();
  }
/*      }                   */
  return 0;
}
