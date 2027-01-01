#include "stdio.h"
#include "dale.h"

/*
 * Desugarer Module (manual 2.A.21) - statement-position C-style
 * control flow rewritten into canonical base-Dale text, ahead of
 * preproc.c and lex.c.
 *
 * FILES: desugar.c
 *
 * EXTERNAL PROCEDURES:
 *   FILE *dsOpen(f)   - the hook at every source fopen site (dale.c
 *                       main and preproc.c doinclude): swap the
 *                       freshly opened stream for its rewritten form
 *                       when the file contains C-style if/while/for,
 *                       return the stream unchanged otherwise.
 *
 * The pass is whole-file (C-style headers and bodies run across
 * lines; the line-at-a-time preprocessor cannot look ahead).  It
 * copies text verbatim except at validated constructs:
 *
 *   if (c) {a}            ->  (c) ifTrue: {a}
 *   if (c) {a} else {b}   ->  ($ var __cN boolean.
 *                               __cN <- (c);
 *                               __cN ifTrue: {a};
 *                               __cN ifFalse: {b} $)     (c once)
 *   ... else if ...       ->  the else arm is a block wrapping the
 *                               recursively desugared inner if
 *   while (c) {b}         ->  ($ c; $) whileTrue: {b}  (block
 *                               receiver: the condition re-runs
 *                               every pass, Smalltalk semantics)
 *   for (i; c; s) {b}     ->  i; ($ c; $) whileTrue: { b; s };
 *                               spliced in place, C89 scoping
 *
 * Statement position is the only trigger: a forward state machine
 * marks it after ';', '.', '{', '($' and at region start; any other
 * significant token clears it.  if/while/for are not reserved words
 * (lex.c reserved() is return/var/instance/endclass/external/
 * primitive/internal/goto/label), so 'obj if (x) {y}' mid-expression
 * and 'var if integer.' keep their 1984 meaning.  A construct that
 * does not fully validate is rolled back and left untouched - the
 * parser then reports the error in the original text.
 *
 * Inside a validated construct (header parts and body) a standalone
 * '=' means assignment and is rewritten to '<-' - never the tail of
 * ==, !=, <=, >= (neighbor characters are checked), and never
 * inside strings or comments.  Text outside constructs passes
 * through byte-identical, so a source with no C-style control flow
 * keeps its original stream and every existing golden stays stable.
 *
 * The rewrite target is base-Dale text only: braces already mean
 * blocks (manual 2.A.19), ifTrue:/ifFalse:/whileTrue: already exist
 * (evaluator built-ins), and a block statement evaluates when sent,
 * which is what makes the ($ ... $) else-wrapper execute.  The
 * parser, evaluator and dump are untouched.  Non-ASCII is owned at
 * this layer by design (manual 2.A.21): the lexer's signed-char
 * ctype indexing cannot see it, so bytes >= 0x80 are identifier
 * characters HERE (dsWordChar/dsWordStart below never index the
 * ctype table with a negative byte) - they copy verbatim, never act
 * as delimiters, and never match a trigger word.  Future surface
 * forms beyond ASCII (the sigma/pi quantifier notation) are consumed
 * at this layer and emitted as pure ASCII.
 */

int DesugarOn = TRUE;   /* FALSE with -nodesugar */

static char *dsOut;     /* rewrite output buffer */
static int  dsOutN;     /* chars used */
static int  dsOutCap;   /* chars allocated */
static int  dsChanged;  /* TRUE once any construct is emitted */
static int  dsCounter;  /* fresh __cN temporary, per file */

static void dsScan();
static char *dsRegion();

/* ---------------- word characters ---------------- */

/* Non-ASCII bytes are word characters here (the desugarer owns
   UTF-8).  dsWordStart answers whether a word begins at c, and
   dsWordChar whether c continues one - the ctype macros are only
   ever given ASCII (their signed-char indexing on a 0x80+ byte
   would read before the table). */
static int dsWordStart(c)
  char c;
{
  if(c & 0x80) return TRUE;
  return (alpha(c) || numeric(c)) ? TRUE : FALSE;
}

static int dsWordChar(c)
  char c;
{
  if(c == '-') return TRUE;        /* identifiers continue with '-',
                                      as in lex.c identifier() */
  if(c & 0x80) return TRUE;
  return an(c) ? TRUE : FALSE;
}

/* ---------------- output buffer ---------------- */

/* dsGrow(need): make room for need more chars (exits on OOM - the
   desugarer runs before any error machinery exists). */
static void dsGrow(need)
  int need;
{
  char *nb;
  int cap;
  cap = dsOutCap ? dsOutCap : 4096;
  while(cap < dsOutN + need + 1) cap *= 2;
  if(cap == dsOutCap) return;
  nb = (char *)realloc(dsOut, (size_t)cap);
  if(nb == NULL) {
    fprintf(stderr, "desugar: out of memory\n");
    exit(1);
  }
  dsOut = nb;
  dsOutCap = cap;
}

static void dsEmit(c)
  char c;
{
  dsGrow(1);
  dsOut[dsOutN++] = c;
  dsOut[dsOutN] = 0;
}

/* dsEmitN(a, b): emit the slice [a, b) verbatim. */
static void dsEmitN(a, b)
  char *a, *b;
{
  while(a < b) dsEmit(*a++);
}

static void dsEmitStr(s)
  char *s;
{
  while(*s) dsEmit(*s++);
}

static void dsEmitNum(n)
  int n;
{
  char b[24];
  int i = 23;
  b[i--] = 0;
  if(n <= 0) b[i--] = '0';
  while(n > 0) { b[i--] = '0' + n % 10; n /= 10; }
  dsEmitStr(&b[i+1]);
}

/* dsRoll(mark): roll the output back to mark - the rollback half of
   validate-then-commit (a failed construct leaves no trace). */
static char *dsRoll(mark)
  int mark;
{
  dsOutN = mark;
  dsOut[dsOutN] = 0;
  return NULL;
}

/* ---------------- literal skipping ---------------- */

/* skipPast(p): p at a string quote or a comment opener; returns the
   pointer past the literal, or NULL if it never closes.  Dale
   strings have no escape convention (quote to quote). */
static char *skipPast(p)
  char *p;
{
  if(*p == '"') {
    p++;
    while(*p && *p != '"') p++;
    if(*p == 0) return NULL;
    return p + 1;
  }
  if(*p == '/' && p[1] == '*') {
    p += 2;
    while(*p) {
      if(*p == '*' && p[1] == '/') return p + 2;
      p++;
    }
    return NULL;
  }
  return p + 1;
}

/* nextNonspace(p): the next significant char at or after p
   (whitespace and comments are transparent), or NULL at region
   end. */
static char *nextNonspace(p)
  char *p;
{
  while(*p) {
    if(*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { p++; continue; }
    if(*p == '/' && p[1] == '*') {
      p = skipPast(p);
      if(p == NULL) return NULL;
      continue;
    }
    return p;
  }
  return NULL;
}

/* ---------------- delimiters ---------------- */

/* parenEnd(p): p just inside a '('.  Returns the pointer at the
   matching ')' - nesting, strings and comments counted - or NULL.
   The '(' of a nested ($ ... $) block pairs with its ')' here, so
   block literals inside a condition stay balanced. */
static char *parenEnd(p)
  char *p;
{
  int depth = 1;
  char *q = p;
  while(*q) {
    if(*q == '"' || (*q == '/' && q[1] == '*')) {
      q = skipPast(q);
      if(q == NULL) return NULL;
      continue;
    }
    if(*q == '(') { depth++; q++; continue; }
    if(*q == ')') {
      depth--;
      if(depth == 0) return q;
      q++;
      continue;
    }
    q++;
  }
  return NULL;
}

/* blockMatch(p): p just inside a block opener.  Returns the pointer
   at the matching closer, counting either form of opener and closer
   at any depth - they alias (manual 2.A.19) - or NULL. */
static char *blockMatch(p)
  char *p;
{
  int depth = 1;
  char *q = p;
  while(*q) {
    if(*q == '"' || (*q == '/' && q[1] == '*')) {
      q = skipPast(q);
      if(q == NULL) return NULL;
      continue;
    }
    if(*q == '{') { depth++; q++; continue; }
    if(*q == '(' && q[1] == '$') { depth++; q += 2; continue; }
    if(*q == '}') {
      depth--;
      if(depth == 0) return q;
      q++;
      continue;
    }
    if(*q == '$' && q[1] == ')') {
      depth--;
      if(depth == 0) return q;
      q += 2;
      continue;
    }
    q++;
  }
  return NULL;
}

/* dsBlock(q, i1, i2, after): q at a block opener ('{' or '($').
   On success the interior is [*i1, *i2) and *after is past the
   closer; the closer's own spelling decides the skip length. */
static int dsBlock(q, i1, i2, after)
  char *q, **i1, **i2, **after;
{
  char *b, *e;
  if(*q == '{') b = q + 1;
  else if(*q == '(' && q[1] == '$') b = q + 2;
  else return FALSE;
  e = blockMatch(b);
  if(e == NULL) return FALSE;
  *i1 = b;
  *i2 = e;
  if(*e == '}') *after = e + 1;
  else *after = e + 2;          /* the '$)' closer */
  return TRUE;
}

/* forHeader(p, s1, s2, s3): p just inside a '('.  Splits a C-style
   for header at its two top-level semicolons; on success *s1 is at
   the first, *s2 at the second, *s3 at the closing ')'.  Semicolons
   inside nested parentheses are not separators (depth counted). */
static int forHeader(p, s1, s2, s3)
  char *p, **s1, **s2, **s3;
{
  int depth = 1, stage = 0;
  char *q = p;
  while(*q) {
    if(*q == '"' || (*q == '/' && q[1] == '*')) {
      q = skipPast(q);
      if(q == NULL) return FALSE;
      continue;
    }
    if(*q == '(') { depth++; q++; continue; }
    if(*q == ')') {
      depth--;
      if(depth == 0) {
        if(stage != 2) return FALSE;   /* not a 3-part header */
        *s3 = q;
        return TRUE;
      }
      q++;
      continue;
    }
    if(*q == ';' && depth == 1) {
      if(stage == 0)      { *s1 = q; stage = 1; }
      else if(stage == 1) { *s2 = q; stage = 2; }
      else return FALSE;                /* more than two ';' */
      q++;
      continue;
    }
    q++;
  }
  return FALSE;
}

/* ---------------- regions ---------------- */

/* dsStrDup(a, b): a fresh NUL-terminated copy of the slice [a, b). */
static char *dsStrDup(a, b)
  char *a, *b;
{
  char *s;
  int n = (int)(b - a);
  s = (char *)malloc((size_t)n + 1);
  if(s == NULL) return NULL;
  memcpy(s, a, (size_t)n);
  s[n] = 0;
  return s;
}

/* dsSlice(a, b): the [a, b) slice trimmed at both ends; NULL when
   only whitespace.  The text is copied, never translated - that is
   the condition's treatment (an expression, where a bare '=' stays
   an error rather than becoming an assignment). */
static char *dsSlice(a, b)
  char *a, *b;
{
  while(a < b && (*a == ' ' || *a == '\t' || *a == '\n' || *a == '\r')) a++;
  while(b > a && (b[-1] == ' ' || b[-1] == '\t' ||
                  b[-1] == '\n' || b[-1] == '\r')) b--;
  if(a >= b) return NULL;
  return dsStrDup(a, b);
}

/* dsBody(i1, i2): the interior of a C-style construct body,
   recursively desugared (nested constructs included, C-style '='
   translation on) and guaranteed to end in a ';' so it can sit as
   the last statement of the emitted block - the parser requires the
   terminator even before a closing $) or } (dale3.c sexpression). */
static char *dsBody(i1, i2)
  char *i1, *i2;
{
  char *s, *r;
  int n;
  s = dsStrDup(i1, i2);
  if(s == NULL) return NULL;
  r = dsRegion(s, TRUE, TRUE);
  free(s);
  if(r == NULL) return NULL;
  n = (int)strlen(r);
  while(n > 0 && (r[n-1] == ' ' || r[n-1] == '\t' ||
                  r[n-1] == '\n' || r[n-1] == '\r')) n--;
  if(n > 0 && r[n-1] != ';') {
    n = (int)strlen(r);
    r = (char *)realloc(r, (size_t)n + 2);
    if(r == NULL) return NULL;
    r[n] = ';';
    r[n+1] = 0;
  }
  return r;
}

/* dsRegion(s, stmt, inC): run the scan loop over the NUL-terminated
   region s into a fresh buffer and return it (malloc'd).  stmt: the
   region starts in statement position.  inC: a standalone '=' means
   assignment and becomes '<-' (the interior of a validated C-style
   construct; the top-level file scan passes FALSE). */
static char *dsRegion(s, stmt, inC)
  char *s;
  int stmt, inC;
{
  char *saveOut = dsOut;
  int saveN = dsOutN, saveCap = dsOutCap;
  char *r;
  dsOut = NULL;
  dsOutN = 0;
  dsOutCap = 0;
  dsGrow(1);
  dsScan(s, stmt, inC);
  r = dsOut;
  dsOut = saveOut;
  dsOutN = saveN;
  dsOutCap = saveCap;
  return r;
}

/* ---------------- constructs ---------------- */

/* dsCondOK(q): q is the char just inside a construct's header '('.
   Rejects the two shapes that are not C-style: a tight '($' (the
   '(' is then a BLOCK opener and the statement is 1984 text - 'if
   ($ x $) ...' - that must not be rewritten) and an empty condition
   ('if () {}' is no more valid in C than in Dale; failing the
   construct leaves the parser to report it in the original text). */
static int dsCondOK(q)
  char *q;
{
  char *n;
  if(*q == '$') return FALSE;      /* '($' right after the '(' */
  n = nextNonspace(q);
  if(n == NULL || *n == ')') return FALSE;   /* empty condition */
  return TRUE;
}

/* dsIf(p): p just past the word 'if' (statement position was
   verified by the caller).  Emits the rewrite and returns the
   pointer past the whole construct (an else-chain included), or
   NULL with the output rolled back - an unvalidated construct is
   left for the parser to report in the original text.  The final
   statement ';' is NOT emitted here; ensureStmtEnd() owns it. */
static char *dsIf(p)
  char *p;
{
  char *q, *c1, *c2, *i1, *i2, *after, *e1, *e2, *eafter, *eq, *eq2;
  char *body = NULL, *ebody = NULL, *innerEnd, *cond;
  int mark = dsOutN, n, elseKind = 0;

  q = nextNonspace(p);
  if(q == NULL || *q != '(') return dsRoll(mark);
  if(!dsCondOK(q + 1)) return dsRoll(mark);
  c1 = q + 1;
  c2 = parenEnd(c1);
  if(c2 == NULL) return dsRoll(mark);
  cond = dsSlice(c1, c2);
  if(cond == NULL) return dsRoll(mark);
  q = nextNonspace(c2 + 1);
  if(q == NULL) { free(cond); return dsRoll(mark); }
  if(!dsBlock(q, &i1, &i2, &after)) { free(cond); return dsRoll(mark); }
  body = dsBody(i1, i2);
  if(body == NULL) { free(cond); return dsRoll(mark); }

  /* an else?  'else' must be the whole word, and it must introduce
     a block or another if - anything else fails the construct */
  eq = nextNonspace(after);
  if(eq != NULL && strncmp(eq, "else", 4) == 0
     && !dsWordChar(eq[4])) {
    eq2 = nextNonspace(eq + 4);
    if(eq2 != NULL && strncmp(eq2, "if", 2) == 0
       && !dsWordChar(eq2[2])) {
      q = nextNonspace(eq2 + 2);
      if(q == NULL || *q != '(') {
        free(cond); free(body);
        return dsRoll(mark);
      }
      elseKind = 1;               /* else if ... : recurse below */
    }
    else if(eq2 != NULL && (*eq2 == '{' || (*eq2 == '(' && eq2[1] == '$'))) {
      if(!dsBlock(eq2, &e1, &e2, &eafter)) {
        free(cond); free(body);
        return dsRoll(mark);
      }
      ebody = dsBody(e1, e2);
      if(ebody == NULL) {
        free(cond); free(body);
        return dsRoll(mark);
      }
      elseKind = 2;               /* else { ... } */
    }
    else {
      free(cond); free(body);     /* 'else' with no valid arm */
      return dsRoll(mark);
    }
  }

  if(elseKind == 0) {
    /* the no-else form: the condition is an expression, evaluated
       exactly once as the receiver */
    dsEmit('(');
    dsEmitStr(cond);
    dsEmitStr(") ifTrue: {\n");
    dsEmitStr(body);
    dsEmitStr("\n}");
  }
  else {
    /* with else: the condition must be evaluated ONCE and drive both
       arms, so it is parked in a fresh block-local boolean.  (A
       chained 'x ifTrue: A ifFalse: B' does not work: ifTrue:
       answers its block's value, so ifFalse:'s receiver would not
       be a boolean - manual 2.A.21.) */
    n = ++dsCounter;
    dsEmitStr("($ var __c");
    dsEmitNum(n);
    dsEmitStr(" boolean.\n");
    dsEmitStr("  __c");
    dsEmitNum(n);
    dsEmitStr(" <- (");
    dsEmitStr(cond);
    dsEmitStr(");\n");
    dsEmitStr("  __c");
    dsEmitNum(n);
    dsEmitStr(" ifTrue: {\n");
    dsEmitStr(body);
    dsEmitStr("\n  };\n");
    dsEmitStr("  __c");
    dsEmitNum(n);
    dsEmitStr(" ifFalse: ");
    if(elseKind == 2) {
      dsEmitStr("{\n");
      dsEmitStr(ebody);
      dsEmitStr("\n  }");
      after = eafter;
    }
    else {
      /* the else-if arm: a block wrapping the recursively desugared
         inner if (an argument must be a block, not a bare message
         chain, or ifFalse: would swallow it as an n-ary keyword
         send) */
      dsEmitStr("($ ");
      innerEnd = dsIf(eq2 + 2);
      if(innerEnd == NULL) {
        free(cond); free(body);
        return dsRoll(mark);
      }
      dsEmit(';');
      dsEmitStr(" $)");
      after = innerEnd;
    }
    /* the ifFalse: statement is the wrapper's last: it needs its
       ';' before $) like every statement in a block */
    dsEmitStr(";\n$)");
  }
  free(cond);
  free(body);
  free(ebody);
  dsChanged = TRUE;
  return after;
}

/* dsWhile(p): p just past the word 'while'.  The receiver must be a
   condition BLOCK ($ c; $) - whileTrue: keeps it unevaluated and
   re-runs it every pass - so the condition's side effects repeat,
   exactly as C's. */
static char *dsWhile(p)
  char *p;
{
  char *q, *c1, *c2, *i1, *i2, *after, *body, *cond;
  int mark = dsOutN;

  q = nextNonspace(p);
  if(q == NULL || *q != '(') return dsRoll(mark);
  if(!dsCondOK(q + 1)) return dsRoll(mark);
  c1 = q + 1;
  c2 = parenEnd(c1);
  if(c2 == NULL) return dsRoll(mark);
  cond = dsSlice(c1, c2);
  if(cond == NULL) return dsRoll(mark);
  q = nextNonspace(c2 + 1);
  if(q == NULL) { free(cond); return dsRoll(mark); }
  if(!dsBlock(q, &i1, &i2, &after)) { free(cond); return dsRoll(mark); }
  body = dsBody(i1, i2);
  if(body == NULL) { free(cond); return dsRoll(mark); }

  dsEmitStr("($ ");
  dsEmitStr(cond);
  dsEmitStr("; $) whileTrue: {\n");
  dsEmitStr(body);
  dsEmitStr("\n}");
  free(cond);
  free(body);
  dsChanged = TRUE;
  return after;
}

/* dsFor(p): p just past the word 'for'.  Emits

       init;
       ($ cond; $) whileTrue: {
       body
       incr;
       }

   spliced in place: C89 scoping (the index is pre-declared and
   leaks to the enclosing scope, as C's does), the increment runs
   after the body and before the next condition test, an empty init
   or increment is skipped, and an empty condition is C's 'true'
   (1 < 2 - Dale has no true literal).  init and incr are translated
   regions ('=' -> '<-'); the condition is an expression and stays
   verbatim. */
static char *dsFor(p)
  char *p;
{
  char *h, *q, *s1, *s2, *s3, *i1, *i2, *after, *body;
  char *part, *tpart;
  int mark = dsOutN;

  h = nextNonspace(p);
  if(h == NULL || *h != '(') return dsRoll(mark);
  if(h[1] == '$') return dsRoll(mark);  /* '($' block opener, not a
                                           C-style header */
  if(!forHeader(h + 1, &s1, &s2, &s3)) return dsRoll(mark);
  q = nextNonspace(s3 + 1);
  if(q == NULL) return dsRoll(mark);
  if(!dsBlock(q, &i1, &i2, &after)) return dsRoll(mark);
  body = dsBody(i1, i2);
  if(body == NULL) return dsRoll(mark);

  /* init: a translated region, emitted as its own statement */
  part = dsSlice(h + 1, s1);
  if(part != NULL) {
    tpart = dsRegion(part, FALSE, TRUE);
    free(part);
    if(tpart == NULL) { free(body); return dsRoll(mark); }
    dsEmitStr(tpart);
    free(tpart);
    dsEmitStr(";\n");
  }

  /* the loop: condition block receiver, body block argument */
  dsEmitStr("($ ");
  part = dsSlice(s1 + 1, s2);
  if(part != NULL) {
    dsEmitStr(part);
    free(part);
  }
  else
    dsEmitStr("1 < 2");           /* C: a missing condition is true */
  dsEmitStr("; $) whileTrue: {\n");
  dsEmitStr(body);

  /* the increment: after the body, before the next test, inside the
     loop block - and terminated, for the empty-body case */
  part = dsSlice(s2 + 1, s3);
  if(part != NULL) {
    dsEmit('\n');
    tpart = dsRegion(part, FALSE, TRUE);
    free(part);
    if(tpart == NULL) { free(body); return dsRoll(mark); }
    dsEmitStr(tpart);
    free(tpart);
    dsEmit(';');
  }

  dsEmitStr("\n}");
  free(body);
  dsChanged = TRUE;
  return after;
}

/* ---------------- the pass ---------------- */

/* ensureStmtEnd(p): a construct has been fully emitted and ends at
   p in the source.  The rewritten construct is one statement, and
   every statement needs its ';' - even the last one in a block
   (dale3.c sexpression demands it before $) or }).  Append it
   unless the source already provides the next one. */
static void ensureStmtEnd(p)
  char *p;
{
  char *q = nextNonspace(p);
  if(q != NULL && *q == ';') return;
  dsEmit(';');
}

/* dsScan(p, stmt, inC): the pass itself.  Copies the region p
   verbatim except for statement-position C-style constructs,
   maintaining the statement-position state: TRUE at region start
   and after ';', '.', '{' and '($'; any other significant token
   clears it.  That state is what makes the rewrite safe: if, while
   and for are ordinary identifiers everywhere else, and the
   C-style shapes never parsed, so no 1984 program can be affected. */
static void dsScan(p, stmt, inC)
  char *p;
  int stmt, inC;
{
  char word[linesize];
  char *q, *n, *end;
  char prev;
  int i;

  while(*p) {
    if(*p == '"') {
      /* a string is verbatim: quotes protect their contents, so
         C-style text inside a string never triggers */
      q = skipPast(p);
      if(q == NULL) { dsEmitStr(p); return; }
      dsEmitN(p, q);
      p = q;
      stmt = FALSE;
      continue;
    }
    if(*p == '/' && p[1] == '*') {
      /* a comment is verbatim and transparent to the state */
      q = skipPast(p);
      if(q == NULL) { dsEmitStr(p); return; }
      dsEmitN(p, q);
      p = q;
      continue;
    }
    if(*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
      dsEmit(*p++);
      continue;
    }
    if(*p == ';' || *p == '.' || *p == '{') {
      dsEmit(*p++);
      stmt = TRUE;
      continue;
    }
    if(*p == '}') { dsEmit(*p++); stmt = FALSE; continue; }
    if(*p == '(' && p[1] == '$') {
      dsEmit(*p++);
      dsEmit(*p++);
      stmt = TRUE;                /* first statement of a block */
      continue;
    }
    if(*p == '$' && p[1] == ')') {
      dsEmit(*p++);
      dsEmit(*p++);
      stmt = FALSE;               /* a block ends: no statement */
      continue;
    }
    if(*p == '(' || *p == '$') { dsEmit(*p++); stmt = FALSE; continue; }
    if(*p == '=' && inC) {
      /* C-style assignment: a standalone '=' becomes '<-'.  Never
         the tail of ==, !=, <=, >= - the neighbor characters say
         which - and strings and comments never reach here. */
      prev = (dsOutN > 0) ? dsOut[dsOutN-1] : 0;
      if(prev == '=' || prev == '<' || prev == '>' || prev == '!'
         || p[1] == '=')
        dsEmit(*p++);             /* part of a compound operator */
      else {
        dsEmitStr("<-");
        p++;
      }
      stmt = FALSE;
      continue;
    }
    if(dsWordStart(*p)) {
      i = 0;
      q = p;
      while(*q && dsWordChar(*q) && i < linesize - 1)
        word[i++] = *q++;
      word[i] = 0;
      if(i == linesize - 1 && *q && dsWordChar(*q)) {
        /* an overlong run: not a trigger word; the rest re-scans */
        dsEmitStr(word);
        p = q;
        stmt = FALSE;
        continue;
      }
      if(stmt
         && (strcmp(word, "if") == 0 || strcmp(word, "while") == 0
             || strcmp(word, "for") == 0)) {
        n = nextNonspace(q);
        if(n != NULL && *n == '(') {
          if(strcmp(word, "if") == 0)         end = dsIf(q);
          else if(strcmp(word, "while") == 0) end = dsWhile(q);
          else                                end = dsFor(q);
          if(end != NULL) {
            ensureStmtEnd(end);
            p = end;
            stmt = TRUE;
            continue;
          }
          /* validation failed: emit the word, scan on from here -
             the construct passes through untouched */
        }
      }
      dsEmitStr(word);
      p = q;
      stmt = FALSE;
      continue;
    }
    dsEmit(*p++);
    stmt = FALSE;
  }
}

/* ---------------- file hook ---------------- */

/* dsReadAll(f): the whole file in one fresh NUL-terminated buffer,
   or NULL on allocation failure. */
static char *dsReadAll(f)
  FILE *f;
{
  int cap = 8192, n = 0, c;
  char *b, *nb;
  b = (char *)malloc((size_t)cap);
  if(b == NULL) return NULL;
  while((c = getc(f)) != EOF) {
    if(n + 2 > cap) {
      nb = (char *)realloc(b, (size_t)cap * 2);
      if(nb == NULL) { free(b); return NULL; }
      b = nb;
      cap *= 2;
    }
    b[n++] = (char)c;
  }
  b[n] = 0;
  return b;
}

/* dsOpen(f): the desugarer hook, called at every source fopen site.
   Reads f, rewrites it, and returns the stream the interpreter
   should read instead: f itself - rewound, byte-identical - when
   nothing changed, else a tmpfile() carrying the rewritten text
   (closed and deleted by the interpreter's own fclose at EOF).
   Banner lines, #include paths and file-name echoes are untouched:
   only the byte stream swaps.  stdin is never passed here (it
   cannot be re-read).  A file whose text contains no statement-
   position if/while/for keeps its original stream, which is what
   keeps every pre-existing golden byte-stable. */
FILE *dsOpen(f)
  FILE *f;
{
  char *buf, *text;
  FILE *tf;

  if(!DesugarOn) return f;
  buf = dsReadAll(f);
  if(buf == NULL) { rewind(f); return f; }
  rewind(f);                      /* the pass-through position */
  dsChanged = FALSE;
  dsCounter = 0;
  text = dsRegion(buf, TRUE, FALSE);
  free(buf);
  if(text == NULL) return f;
  if(!dsChanged) { free(text); return f; }
  tf = tmpfile();
  if(tf == NULL) { free(text); return f; }
  fputs(text, tf);
  free(text);
  rewind(tf);
  return tf;
}
