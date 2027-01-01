#include "stdio.h"
#include "dale.h"

int inbyte();
int inchar();
void do_inline();

/* TRUE while preprocess() is scanning the body of a comment that
   spans line boundaries.  While set, a freshly read line is comment
   text: doinclude() must not treat an #include directive found there
   as a real directive (files are spliced in only outside comments). */
static int incomment = 0;

/*
 * Preprocessor Module
 *
 * FILES: preproc.c
 *
 * EXTERNAL PROCEDURES:
 *  boolean match(lit)          char *lit;
 *  void blanks()
 *  int inbyte()
 *  int inchar()
 *  void do_inline()
 *
 */

/*
 * keepch(c) stores the charactor <c> in the temporary work space
 * macro-expanding line input buffer <mline>.
 */

int keepch(c)
  char c;
{
  mline[mptr]=c;
  if(mptr<mpmax)mptr++;
  return c;
}

/*
 * preprocess() - preprocesses the current line input buffer.
 * excess leading spaces are striped off and dipthongs are recognized
 * and surrounded by blanks.
 */

void preprocess()

{

    int k,flag;

  mptr=lptr=0;
  while(ch)
    {
      if(ch=='\r') { inchar(); continue; }
      if(an(ch)) keepch(gch);
      else if(ch==' ') keepch(gch);
      else if(ch==quote)
        {
          keepch(gch);
          while(ch!=quote)
            {
              if(ch)
                keepch(gch);
              else
                {
                  error("missing quote");
                  keepch(quote);
                  break;
                }
            }
          keepch(gch);
        }
      else if((ch=='/')&(nch=='*'))
        {
          inchar();
          inchar();
          incomment = TRUE;
          while((ch!='*') | (nch!='/'))
            {
              if(ch==0)
                {
                  /* End of line inside the comment.  Refill the buffer
                     WITHOUT consuming a character: inchar() would call
                     do_inline() and then return (and thereby consume)
                     the first character of the new line, which used to
                     destroy a closing marker that started the next
                     line.  After the refill, loop back and re-test
                     ch/nch at the start of the fresh line. */
                  do_inline();
                  if(eof)break;
                  continue;
                }
              inchar();
              if(eof)break;
            }
          incomment = FALSE;
          inchar();
          inchar();
        }
      else
        {
          flag=TRUE;
          for(k=0;k<dip2ptr;k++)
            if(ch==dip2[k++] && nch==dip2[k])
              {
                keepch(' ');
                keepch(gch);
                keepch(gch);
                keepch(' ');
                flag=FALSE;
                break;
              }
          if(flag)
            {
              flag=TRUE;
              for(k=0;k<dip1ptr;k++)
                if(ch==dip1[k])
                  {
                    keepch(' ');
                    keepch(gch);
                    keepch(' ');
                    flag=FALSE;
                    break;
                  }
               if(flag) keepch(gch);
            }
        }
    }
  keepch(0);
  if(mptr>=mpmax)
    error("line too long");
  lptr=0;
  strcpy(line,mline);
  mptr=strlen(line)+2;
  if (OptionL) {
        fputs(line,stdout);
        putchar(EOL);
  }
}

int streq(str1,str2)
  char str1[],str2[];
 {
  int k;
  k=0;
  while (str2[k])
    { if((str1[k])!=(str2[k]))return 0;
    k++;
    }
  return k;
 }

int match(lit)
  char *lit;
 {
  int k;

  blanks();
  if ((k=streq(line+lptr,lit)))
    {
      lptr=lptr+k;
      return 1;
    }
   return 0;
}

void blanks()
{

        while(1) {
                while(ch==0) {
                        do_inline();
                preprocess();
                if(eof)break;
                }
            if(ch==' '){(void)gch;}
            else if(ch==tabchar){(void)gch;}
            else if(ch=='\r'){(void)gch;}
            else return;
        }
}

int inbyte()
{
  while(line[lptr]==0)
   {
    if (eof) return 0;
    do_inline();
    preprocess();
   }
  return gch;
}

int inchar()
{
  if(line[lptr]==0) do_inline();
  if(eof) return 0;
  return(gch);
}

/*
 * #include "file" support.
 *
 * doinclude() examines the freshly read line.  If it is an
 * #include directive the named file is opened and becomes the
 * active input file (inp2); the file being left is suspended on a
 * small stack so includes may nest.  The file name is resolved
 * relative to the directory of the file containing the directive
 * (absolute paths also work).  Returns TRUE if the line was an
 * #include directive (and must not be delivered to the parser),
 * FALSE for an ordinary line.
 */

#define INCMAX 5                 /* max nested include files */
#define INCMESG 120

static FILE *incstack[INCMAX];        /* suspended include files */
static char incdir[INCMAX][DIRSIZE];  /* their directories */
static int incdepth = 0;              /* number of suspended files */
static char incmsg[INCMESG];          /* error message buffer */

static int doinclude()
  {
    char name[100],path[DIRSIZE],*p,*q;
    FILE *f;

    if(incomment) return(FALSE);  /* inside a comment: this line is
                                     comment text, not a directive */
    p = line;
    while(*p==' ' || *p=='\t') p++;
    if(*p != '#') return(FALSE);
    p++;
    if(strncmp(p,"include",7) != 0) return(FALSE);
    p += 7;
    while(*p==' ' || *p=='\t') p++;
    if(*p != '"')
      { error("#include expects \"file\""); kill(); return(TRUE); }
    p++;
    q = name;
    while(*p && *p!='"' && (q-name) < 99) *q++ = *p++;
    if(*p != '"' || q==name)
      { error("bad #include file name"); kill(); return(TRUE); }
    *q = 0;
    /* absolute path, else relative to the including file's dir */
    if(name[0]=='/') strcpy(path,name);
    else if(srcdir[0]) sprintf(path,"%s/%s",srcdir,name);
    else strcpy(path,name);
    if((f=fopen(path,"r"))==NULL)
      {
        sprintf(incmsg,"can't open include file %s",path);
        error(incmsg);
        kill();
        return(TRUE);
      }
    if(incdepth >= INCMAX)
      {
        fclose(f);
        error("#include nested too deep");
        kill();
        return(TRUE);
      }
    /* the desugarer applies to included files too (manual 2.A.21):
       same pass, same rules, spliced in at this point.  dsOpen
       returns f unchanged unless the file carries a construct. */
    f = dsOpen(f);
    /* suspend the current include file (the main file is never
       suspended; it stays in inp) */
    if(inp2 != NULL)
      {
        incstack[incdepth] = inp2;
        strcpy(incdir[incdepth],srcdir);
        incdepth++;
      }
    inp2 = f;
    /* srcdir becomes the directory of the included file */
      { char *sl;
        sl = strrchr(path,'/');
        if(sl==NULL) srcdir[0]=0;
        else { strncpy(srcdir,path,(int)(sl-path)); srcdir[sl-path]=0; }
      }
    return(TRUE);
  }

/*
 * do_inline() - Precondition before calling: current charactor <ch or gch> in
 * the line input buffer <line> is a 0. i.e. the buffer is empty.
 * 
 * do_inline fills the line input buffer <line> from the currently active input
 * file.  It fills the buffer until a eol is reached or the buffer is full.
 * If the } of the source file is reached the global var eof is set to
 * 1  i.e. TRUE
 */

void do_inline()
 {
  int k;
  FILE *unit;

  while(1)
   {
    if(eof) return;
    if((unit=inp2)==NULL) unit=inp;
    kill();
    while((k=getc(unit))!=EOF)
     {
      if((k==EOL)||(lptr>=linemax)) break;
      line[lptr++]=k;
     }
    line[lptr]=0;  /* append null */
    /* #include "file" directive - splice the named file in at this
       point; the directive line itself is never delivered to the
       parser */
    if(doinclude())
      { kill(); continue; }
    if(k==EOF)
     {
      fclose(unit);
      if(inp2){
        if(incdepth>0) {          /* resume the suspended include file */
          inp2=incstack[--incdepth];
          strcpy(srcdir,incdir[incdepth]);
        }
        else {                    /* resume the main source file */
          inp2=NULL;
          strcpy(srcdir,maindir);
        }
      }
      else {eof=1; inp=NULL;}
     }
    if(lptr)
     {
      lptr=0;
      return;
     }
   }
 }
