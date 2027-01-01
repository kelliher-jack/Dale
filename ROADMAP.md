# Dale Roadmap — From 1984 Interpreter to Data Abstraction Language Environment

**Version:** 1.0 — November 2026
**Written against:** `main` at `ff2cea6` — 21 source files, ~3,600 lines of interpreter
code (4,045 including the unbuilt test.c and headers), ten .d files in tests/
(nine programs plus the basedefs.d include), and the manual.

Dale's name — **D**ata **A**bstraction **L**anguage **E**nvironment — is the design
brief. This document is the engineering plan for actually becoming it.

---

## 1. The goals

Five goals, as stated by the system designer:

**G1 — Dual-mode.** Dale should be both an interpreted and a compiled language.
The interpreter is the development loop; the compiler produces the deployable
artifact.

**G2 — Environment.** A programming environment with incremental compilation
running in the background — edit, and the affected parts recompile without
being asked.

**G3 — C-like, for real systems.** C/C++-like rather than Rust-like, so it is
usable for firmware, kernel, and system programming: predictable cost, explicit
control, no hidden runtime.

**G4 — A strictness dial for memory.** When memory-management primitives are
used, the language can be strict (Rust-like). When plain malloc is right —
controller apps where size and speed are critical — the programmer decides how
strict the abstractions are.

**G5 — AI-assisted optimization of abstractions.** The environment optimizes
higher-level abstractions: a list that is normally a doubly-linked list becomes
a singly-linked list if the program doesn't need the second direction, or an
array/vector if that does better. The AI looks at the higher-level Dale code,
picks the appropriate data structure or control structure from a library — or
creates a new one as the project develops — so the system designer never has to
worry about optimized implementations.

## 2. Cheapest credible path (summary)

| Goal | Path | Phases |
|---|---|---|
| G1 dual-mode | Dale-to-C transpiler over a typed IR; interpreter remains as dev mode | 1, 3 |
| G2 environment | Module system + reentrant frontend + daemon with hot reload | 2, 4 |
| G3 systems language | Static types, fixed-width ints, bitwise ops, records/arrays, FFI, freestanding core | 1, 3 |
| G4 strictness dial | Allocator strategies + per-module strictness attribute; borrow check on strict modules | 5 |
| G5 AI selection | Protocols + contracts + collection library + usage profiling, then a deterministic selector, then the AI agent tier on top | 6 |

Full scope is a multi-year effort (all sizes below are rough single-contributor
estimates, not commitments). Every phase ships standalone value, and the
interpreter keeps working at the end of every phase — this project's style:
one feature, one commit, tests green.

## 3. Where the code is today

### 3.1 What exists (verified against the source)

**v1.2 note (Nov 2026):** memory management landed — reference-counted
lifetimes in code/dalemem.c (manual 2.A.17): statement-end temporaries,
scope-close activation frames, sys liveobjects (primitive 36), the
ExprToList head-node leak fixed, methods now return values not frame
references. Regression: fulltest 70/70, tests/MemoryTest.d 9/9. The
memory strictness dial (strict vs malloc modes) can now be built on
counted lifetimes; reference cycles remain the known gap (mark-sweep
is the answer, MemLive is its hook).

**v1.3 note (Dec 2026):** arrays, byte buffers, sizeof, and the memory
strictness dial landed (manual 2.A.18) — array/bytes classes with
index access over counted slots (elements die with their array),
sizeof reading the allocation size now recorded in every MEMHDR, and
the safe/dangerous memory mode (G4): -safe on the command line or
sys memsafe:/memsafe at run time, with raw peek:/poke: validated
against a live-allocation registry threaded through MEMHDR; dangerous
mode stays unchecked, C-style. Message dispatch now disambiguates
first-keyword overloads (at: vs at:put:) by peeking at the send's
second keyword. Regression: fulltest 70/70, MemoryTest 9/9, new
tests/ArrayTest.d 25/25 and tests/SafeModeTest.d 11/11, plus three
SafeViolate*.d halt cases.

**v1.3.1 note (Dec 2026):** brace block delimiters landed (manual
2.A.19) - { and } are token-level aliases for ($ and $): either
opener pairs with either closer, they nest and mix freely, and the
preprocessor blank-pads braces exactly as it pads ( ) ; so brace
code can be written tight.  Two pre-existing crashes found and
fixed on the way: blockvar() dereferenced a NULL currentmsg for
any top-level expression parsed before the first method
definition, and keyword() swallowed a brace block in argument
position as a one-character keyword (the ($ form was always safe
by accident - keyword()'s '(' guard bounced it into
parameter()/primary()).  Regression: fulltest 70/70, MemoryTest
9/9, ArrayTest 25/25, SafeModeTest 11/11, new tests/BraceTest.d
15/15, plus the nine individual suites.

**v1.3.2 note (Dec 2026):** the regression matrix is an automated gate
— `run_tests.sh` at the repo root does a clean build, runs all 17
maintained suites, diffs each against golden output in tests/expected/
and checks exit codes (SafeViolate trio exits 1; SafeModeTest without
-safe; SafeViolateIndex with it). Raw-address debug printfs are
normalized (0x... → 0xADDR) so goldens are ASLR-stable; `--update`
regenerates goldens after an intended behavior change (Phase 0 item 6).

**v1.4 note (Dec 2026):** instance variables landed (manual 2.A.3,
Phase 1 item 1 — the long-open feature). Inside a method body an
identifier resolves locals → parameters → self → the class's ivar
list; an ivar hit compiles to an _instance node (the previously
unused stamp) that eval() resolves to a _address of the receiver's
slot, so read, <- and ++/-- flow through the existing machinery.
Slots own their values (2.A.17 discipline); a dying instance
releases every slot (the same dying-container walk arrays use);
reference cycles through ivars remain the refcounting limit. The
census half of Phase 0 item 5 also landed: `-census` (one stderr
line per live object) and a LIVE OBJECT CENSUS section in every
dump() (by-class perm/runtime histogram + MemLive cross-check) —
the `sys free:` primitive half remains open. Regression: 19/19
suites (new tests/InstanceTest.d 14/14 and
tests/InstanceDeathTest.d 8/8; SimpleTest's last known-issue
diagnostics are gone — its golden is clean).

**v1.5 note (Jan 2027):** the C-style control-flow desugarer landed
(manual 2.A.21, Phase 1 item 9 first slice) — a new code/desugar.c
(~840 lines) runs at the fopen of every source file and #include,
whole-file, ahead of preproc.c/lex.c: statement-position
if / if-else / else-if chains / while / for rewrite into
base-Dale text ((c) ifTrue:, a fresh-boolean wrapper block for
else, ($ c; $) whileTrue:, a spliced init/loop/increment for for),
C89 for-scoping, standalone `=` meaning `<-` inside constructs
(compound operators excluded), validate-then-commit rollback so
malformed constructs pass through for the parser to report, and
UTF-8 handled as identifier bytes so the signed-char ctype macros
never see it (the sigma slice's seam).  Parser, evaluator and
dump untouched; a file without constructs keeps its original
stream, so all 20 pre-existing goldens stayed byte-stable when
CStyleTest (24/24, three parity MATCHes against literal base
forms) joined the gate at 21/21.  The Σ/Π quantifier notation is
the item's second slice, on the same machinery.

Sizes (v1.1): eval.c 517, daleprm.c 491, dale3.c 418, preproc.c 334,
ctype.c 266, dalearch.h 254, dump.c 246, make.c 233, dale.c 195, dale2.c 194,
dale1.c 183, dale.h 180, dale4.c 146, lex.c 122, hash.c 109, xtdio.c 107,
lists.c 66, objprim.c 60, hash.h 55, symtbl.c 53, lists.h 53, expr.c 7 —
about 3,750 lines of interpreter .c plus ~540 of headers, and the unbuilt
test.c (406). tests/ holds the ten maintained .d files (nine programs plus
basedefs.d, consolidated by fulltest.d) and eleven 1984-era scratch files.

What it does well:

- **A complete hand-written recursive-descent parser** (dale1-4.c) for
  classes, methods, blocks, and keyword messages — recently hardened with
  multi-line comments, #include, n-ary keyword messages, non-local return,
  ++/--, and block control flow.
- **A working tree-walking interpreter** (eval.c): dispatch on class stamps,
  message send resolved through the receiver's class with structural pattern
  matching, environment frames, non-local return.
- **A clean object model for its size**: every object is a malloc block with a
  one-word hidden stamp header (objprim.c — NewInstance writes the stamp and
  returns the pointer past it; ClassSymbol steps back one word). FreeInstance
  exists, and the evaluator frees its own transient expression-list nodes.
- **An embryonic incremental loop**: parse() in dale1.c processes one
  statement at a time — class definitions are stored, top-level expressions
  are evaluated immediately. Dale has always been a read-eval-print loop, not
  a batch compiler. This is the seed G2 grows from.
- **Lexer extensibility**: the #dipthong directive defines new one- and
  two-character operators at runtime — 1984 Dale was already an extensible
  language, and a C-like Dale needs that operator vocabulary for bitwise and
  shift work.
- **FFI scaffolding**: external/internal method markers and the
  `primitive call N` mechanism — a fixed 50-entry C function table
  (procedure[] in dale.c, indices 0-49). The shape of a real FFI,
  currently hardwired.
- **A machine architecture profile** (dalearch.h, Nov 2026): the
  fixed-width family selected per machine class by K&R-safe #ifdef
  ladders, DALE_LONGEST as the address-word integer, runtime width
  introspection (sys charbits...doublebits), and full machine-width
  arithmetic with the bitwise and shift operators on the full C
  precedence ladder — the G3 arithmetic base, done (manual 2.A.15,
  2.A.16).
- **Debugging infrastructure**: dump() walks the entire symbol table in
  human-readable form (opt-in since Nov 2026: `sys dumpend` / `-dumptable`),
  and -L echoes preprocessed lines.

### 3.2 The five foundational gaps

| Goal | What exists today | The foundational gap |
|---|---|---|
| G1 interpreted + compiled | Tree-walking interpreter only; the "AST" is built from the same stamped objects the runtime uses | No typed IR, no backend — and codegen needs static type and layout information that does not exist yet |
| G2 environment | Batch main(); statement-at-a-time REPL inside parse() | One global symbol table and global parser state — not reentrant, no modules, no dependency graph, no daemon to host background work |
| G3 C-like systems language | C-ish syntax heritage, _address, external markers, #dipthong; machine-width integers, the dalearch.h fixed-width profile with runtime width introspection, and bitwise/shift operators (Nov 2026); instance variables on user classes (Dec 2026, 2.A.3); real-number
   literals and arithmetic with C-like mixed promotion (Dec 2026,
   2.A.20) | Static types, typed fixed-width classes (int8/16/32/64 as stamped types), records, layout control, real FFI, freestanding mode |
| G4 strictness dial | Reference-counted lifetimes (2.A.17): statement-end temporaries, frame-close locals, escaping values owned by slots; arrays/bytes with slot ownership (2.A.18); the safe/dangerous raw-access dial (2.A.18) | No free primitive, no collector (cycles), no arena, no ownership analysis — and no module boundary to attach a strictness attribute to |
| G5 AI structure selection | Classes, single inheritance, dynamic send — the name is the intent | No protocols/abstract types with hidden representation, no contracts or cost models, no collection library, no usage profiling, no selection machinery, no agent integration point |

### 3.3 Code-level limitations found in this review

1. **Integer arithmetic truncates to 32 bits** — RESOLVED (Nov 2026, commit
   b415d9e, manual 2.A.15): every primitive cast through (int) and the literal
   scanner accumulated in an int. Now DALE_LONGEST — the machine address-word
   integer from dalearch.h — throughout, with runtime width introspection.
   The typed fixed-width classes (int8/16/32/64 as stamped types) remain
   Phase 1 item 3.
2. **No bitwise operators or shifts at all** — RESOLVED (Nov 2026, commit
   b415d9e, manual 2.A.16): & | ^ << >> and prefix ~ (bitnot) as primitives
   22-27 on the full C precedence ladder, with cross-machine-defined shift
   semantics (saturating counts, two's-complement wrap).
3. **No records/structs, no generics, no protocols** (confirmed
   against the manual and grammar). The only aggregate is the class
   instance — and its instance variables are IMPLEMENTED as of
   Dec 2026 (manual 2.A.3: ivar references resolve to receiver-slot
   addresses; slots own their values; a dying instance releases
   them). Packed value records with explicit layout remain open
   (Phase 1 item 5).
4. **No lifetime management for user objects.** All 14 FreeInstance call
   sites are in eval.c, freeing the evaluator's own expression-list nodes;
   no free primitive exists and there is no collector — every integer produced
   by every arithmetic step is a fresh malloc that nothing reclaims. Fine for
   batch scripts; fatal for long-running system code.
5. **One global symbol table** (table[tblsize], 128 buckets) shared by
   classes, methods, and globals; #include is textual splicing. No modules, no
   namespaces, no separate compilation — the prerequisite for incremental
   anything.
6. **The frontend is not reentrant.** line, lptr, mptr, id, mline,
   currentclass, currentmsg, domain, cmode are globals (dale.h). No background
   parse or compile can run beside another. This is the direct blocker for
   G2.
7. **Message send is a scan, not a dispatch table.** The receiver's class is
   resolved and its method list is searched with structural pattern matching,
   walking the superclass chain — no vtable, no inline cache. Acceptable in
   the interpreter; the compiler needs a dispatch strategy.
8. **Known parser issues** (manual 2.A): reserved words match by prefix, so
   identifiers cannot start with return/var/instance/... (2.A.12); a parse
   error such as a missing semicolon silently discards the next
   top-level statement; `return` must be the last statement of its block.
9. **K&R C throughout** — implicit int returns, old-style parameter
   declarations. It compiles on modern gcc (the 64-bit port is done), but
   growth (threads, the daemon, cgen) argues for gradual modernization to
   prototyped C.
10. **Strings are raw NUL-terminated char\*** — C-like by inheritance, good
    for G3; note for Phase 6 that there is no length-carrying string type.

## 4. Target architecture

```
                    +------------------------------------------------+
                    |              DALE ENVIRONMENT (daemon)        |
                    |   watch files . schedule jobs . hot reload    |
                    |   inspect state (dump/inspector) . AI tier    |
                    +-----------------------+------------------------+
                                            |  module graph, build jobs
                                            |
  .d source --> lexer --> parser --> sema --> typed IR ---+---> interpreter (eval.c)
   (lex.c)    (preproc) (dale1-4)  (new)     (new: ir.c)  |     dev mode, profiling
                                                        +---> cgen.c --> C --> cc --> native
                                                                (every cross target)
  runtime:  libdale (primitives as C functions, class metadata, allocators)
  analysis: typecheck . usage profile . borrow check (strict modules)
            representation selector (rules + cost model + profile)
  AI tier:  explain / propose / synthesize --> verification gates --> patch
```

**D1 — Compile through C first.** The first native backend is a Dale-to-C
transpiler, not LLVM. C compilers exist for every target Dale wants —
firmware, kernels, cross toolchains; Dale code stays inspectable at the C
level; and it matches the language's C-like temperament. A direct LLVM
backend is Phase 7, optional, once the IR exists.

**D2 — A typed IR separate from runtime objects.** Today the parse tree is
built from the same stamped objects the evaluator uses. Compilation needs a
typed, serializable intermediate representation with layout decisions
(value/reference, size, alignment, member offsets). sema produces it; eval
and cgen both consume it.

**D3 — Modules before the compiler.** Incremental compilation, hot reload,
the strictness attribute, and representation selection all attach to module
boundaries. The global table becomes a module registry.

**D4 — The interpreter is forever.** It is the dev loop, the profiling
instrumentation point, and the semantic reference the compiler is tested
against (parity harness: the same .d program, both modes, outputs must match).

**D5 — A deterministic core under the AI layer.** Structure selection must
work with rules + cost models + profiling alone. The AI tier advises,
explains, and synthesizes — but always passes the same verification gates
(contract tests, benchmarks, configured human approval). No AI-dependent
correctness.

**D6 — Strictness is a per-module dial, not a language-wide religion.**
unchecked (manual malloc/free, C-like) | arena | traced (dev only) | owned
(Rust-like, statically enforced). Cross-module boundaries get explicit
transfer semantics.

**D7 — dump() is a first-class facility throughout.** It grows from
symbol-table dump into the environment's object inspector — the human window
into live state.

## 5. The phases

### Phase 0 — Stabilize the base  (estimate: M)

**Goal:** the 1984 core is correct, quiet, and test-automated — a safe
foundation for everything after. Every later phase refactors the parser or
evaluator; known correctness issues must not be carried forward.

1. Delimiter-aware reserved-word matching in lex.c reserved() and preproc.c
   match() — fixes 2.A.12; identifiers may start with reserved words.
2. Error recovery in dale1.c: on a statement-level error, resynchronize to
   the next statement instead of silently swallowing it. Every error must be
   visible.
3. An operator precedence hierarchy — DONE Nov 2026: the C-like hierarchy
   is implemented (manual 2.A.14, commit 3d63697) and SimpleTest test 15
   passes (15/15); PrecedenceTest.d and fulltest.d guard it.
4. Full-width integer arithmetic — DONE Nov 2026 (commit b415d9e, manual
   2.A.15): dalearch.h + DALE_LONGEST throughout, regression-tested through
   9223372036854775807 (fulltest.d machineWidth).
5. A `sys free: anObject` primitive plus an allocation census in dump()
   (objects live, per class, total bytes). FreeInstance already exists at
   the C level — expose it, and make the leak visible. HALF DONE Dec 2026
   (with 2.A.3): the census exists — a LIVE OBJECT CENSUS section in
   every dump() (per class: perm/runtime counts, registry-vs-MemLive
   cross-check) plus the -census option for object-by-object detail on
   stderr. The `sys free:` primitive remains open (in a counted world a
   free is a release; reference cycles are the real reason to want it).
6. run_tests.sh — DONE Dec 2026: the automated gate, at the repo root.
   Clean build, then all maintained suites (21 as of the 2.A.21 change)
   run and diffed against
   golden output in tests/expected/ (created by the same script's
   --update mode), with exit codes checked: the SafeViolate trio must
   halt with exit 1, SafeModeTest runs without -safe, SafeViolateIndex
   with -safe. Address-valued debug printfs are normalized (0x... →
   0xADDR) so goldens are ASLR-stable. basedefs.d (an include file,
   not a suite) and the 1984-era scratch files are excluded; the gate
   prints a reminder for any tests/*.d the matrix does not cover.

**Exit criteria:** all test programs green under the harness (SimpleTest
test 15 resolved or documented by item 3); no silent statement swallowing; an
identifier named `returnsSelf` parses; arithmetic is 64-bit (DONE — 2.A.15);
the dump() census accounts for every live object.

### Phase 1 — The system-language core  (estimate: L)

**Goal:** Dale can express real firmware-shaped programs — G3, the language
core everything else compiles.

1. **Instance variables (2.A.3)** — DONE Dec 2026 (manual 2.A.3): self
   binds to the receiver inside method bodies (frame slot 0, last-resort
   so locals and parameters shadow it); ivar references compile to
   _instance nodes (the previously unused stamp) that eval() resolves
   to _addresses of the receiver's slots, so read, <- and ++/-- flow
   through the existing machinery; slots own their values and a dying
   instance releases them; own-class only — inherited ivars come with
   the inheritance work. (The original sketch — "eval binds self for
   the dSELF symbol; MkClass gains per-class layout; access compiles
   to slot reads" — was overtaken by what the code already had:
   class() has always stored the ivar triples, and new: sizes the
   payload to them.) The original case for priority stands: nothing
   downstream — types, layout, collections, the compiler — makes
   sense without object state.
2. Static types, opt-in and inferred: annotations on variables, parameters,
   returns; a sema pass (new sema.c) checks annotated code at build time;
   unannotated code stays dynamic. Advisory first, enforced per module from
   Phase 2 on.
3. The fixed-width integer family — int8/16/32/64 and unsigned as typed,
   stamped classes with C-like promotion rules. The profile side is done
   (dalearch.h + the sys width methods, 2.A.15); what remains is the typed
   language surface on top of it.
4. Bitwise and shift operators — DONE Nov 2026 (commit b415d9e, manual
   2.A.16): & | ^ ~ << >> as primitives 22-27 on the full C ladder.
5. char/byte type; fixed-size arrays (`var a integer[10].`); packed value
   records with explicit layout. This adds the layout facet to MkClass —
   value vs reference, size, alignment, member offsets — the same facet the
   compiler consumes in Phase 3.
6. sizeof/alignof as primitives.
7. Real FFI: external declarations binding arbitrary C symbols by name
   (dlsym in interp mode; extern declarations emitted by the compiler).
   Generalizes procedure[] from a fixed table of 21 to a declared, open
   registry.
8. Freestanding runtime core (dalemin): the primitives and object machinery
   with no stdio dependency, for -ffreestanding targets.
9. C-style control-flow surface syntax via a source desugarer —
   FIRST SLICE DONE Jan 2027 (manual 2.A.21, CStyleTest 24/24,
   gate 21/21): if / if-else / else-if chains / while / for are
   implemented in code/desugar.c exactly as sketched below, with
   two refinements the review called for and three it discovered:
   else-if arms emit as `__cN ifFalse: ($ <recursively desugared
   inner if>; $)` (a bare chain as the ifFalse: argument would be
   swallowed as an n-ary keyword send, 2.A.4); the desugarer
   supplies the statement `;` a C writer omits — every statement
   needs its terminator, even the last one in a block
   (sexpression, dale3.c), so `if (c) {a} nextstmt;` and a
   construct ending a block both parse; the `=`→`<-` rule applies
   to C-style bodies as well as for-headers (a C-style body
   written with `=` must not half-parse), never touching
   `==`/`!=`/`<=`/`>=` by neighbor check; a tight `($` right
   after a construct's `(` fails validation — that statement is
   1984 text and passes through; and the word scanner treats
   bytes ≥ 0x80 as identifier characters, so UTF-8 source never
   reaches the signed-char ctype macros (the sigma slice's seam).
   The remaining half of this item — the Σ/Π quantifier notation
   — is the second slice, on the same machinery.

   The design as reviewed (Dec 2026), kept as the record: a new
   code/desugar.c rewrites statement-position `if`/`while`/`for` into
   canonical base-Dale text ahead of preproc.c/lex.c; the parser,
   evaluator, and dump are untouched. It is a whole-file pass hooked at
   the two fopen sites (main's source file and doinclude()'s, so
   #include'd files desugar too), because C-style headers and bodies run
   across lines and the line-at-a-time preprocessor cannot look ahead.
   Ground rules verified against the live interpreter (Dec 2026 review):

   - `if (c) {a}` → `(c) ifTrue: {a}`. With `else`: evaluate c once into
     a fresh boolean in a wrapper block, then send it ifTrue:/ifFalse: —
     a chained `ifTrue: A ifFalse: B` does not work today (verified:
     ifTrue: answers its block's value, so the ifFalse: receiver is not
     a boolean). An optional ~15-line eval.c fix makes the chain form
     work and simplifies the else desugar; independent, testable on
     its own.
   - `while (c) {b}` → `($ c; $) whileTrue: {b}` — the receiver must be
     a block: the condition is re-evaluated every pass.
   - `for (i = 0; i < n; i = i + 1) {b}` → `i <- 0; ($ i < n; $)
     whileTrue: { b; i <- i + 1 };` spliced in place — C89-style
     scoping (i pre-declared, the loop leaks it as C's does), the
     header `=` read as `<-`.
   - Braces already mean blocks (2.A.19), so only the keyword and the
     ordering change; all three C-style shapes are hard parse errors
     today (verified: `missing ;`, `closing parin expected`), so no
     existing program can regress — and text outside recognized
     constructs passes through verbatim, keeping existing goldens
     byte-stable.
   - Statement position is the only trigger: `if` is not reserved
     (reserved() is return/var/instance/endclass/external/primitive/
     internal/goto/label), so `foo if (x) {y}` mid-expression parses
     today and must not be rewritten.
   - A quote/comment-aware scanner matches `)` and `}` by depth count
     and rewrites nested constructs recursively; `-nodesugar` runs old
     sources unfiltered, and `-L` already echoes the desugared lines.

   Second slice, same machinery: quantifier notation. Linear form
   first — `Σ(i; 1; n; i*i)` desugars to a wrapper block (fresh integer
   accumulator, whileTrue: loop, the accumulator as the last
   statement), so it works as an expression:
   `sum <- Σ(i; 1; n; i*i);`. `Π(i; 1; n; i*i)` is the same template
   with `*`, accumulator seeded to 1. Unicode sub/superscripts
   (Σᵢ₌₁ⁿ i*i — design syntax only) are sugar over the linear form,
   deferred until it proves out; a real-valued Σ is a documented
   follow-up (an always-real accumulator would print integer sums with
   the forced .0 of 2.A.20). Non-ASCII is owned at this layer, period:
   the lexer cannot see Σ today (ch is a signed char and alpha()
   indexes _ctype_[1+(c)], so a 0xCE byte indexes before the table —
   undefined behavior); the fix is not teaching the 1984 ctype tables
   UTF-8 but having the desugarer consume UTF-8 and emit pure ASCII.

   Why desugar rather than a grammar change: one canonical core form.
   The Phase 3 compiler and the Phase 6 selector analyze
   whileTrue:-plus-blocks no matter which surface produced it —
   surface stays pluggable, core stays small, every future surface
   form is one desugar rule instead of a grammar change. Tests:
   tests/CStyleTest.d, each C-style form paired with its literal
   base-Dale expansion and outputs diffed (the parity gate); a Σ suite
   with the second slice; goldens via run_tests.sh --update; manual
   2.A.21.

**Exit criteria:** a Dale program that manipulates bits in typed records with
instance state runs green, and its objects are visible in the dump() census.

### Phase 2 — Modules and reentrancy  (estimate: M–L)

**Goal:** separate compilation units and a frontend that can run in the
background — the prerequisite for G2 and the attach point for strictness and
representation selection.

1. A module is a namespace with its own table; `import` at module level
   (keep #include as legacy textual splicing). The global table becomes a
   module registry; cycles are detected.
2. The reentrancy refactor: lexer/parser state (line, lptr, mptr, id, mline,
   dip1/dip2, currentclass, currentmsg, domain, cmode) moves into a context
   struct. Mechanical, touches every parser file — the Phase 0 harness
   protects it.
3. The `strictness:` module attribute exists and is advisory.
4. `dale build`: executes the module graph — topological rebuild of affected
   units only.

**Exit criteria:** two modules where one imports the other; touching the
imported module reprocesses only it; two parses run concurrently (the
technical gate for background compilation).

### Phase 3 — Native through C  (estimate: L)

**Goal:** G1 — the same language, compiled.

1. The typed IR (ir.c), produced by sema; make.c constructors become IR
   builders.
2. cgen.c: emit portable C11 linking libdale — the primitives as C
   functions plus class metadata for dynamic sends.
3. Dispatch strategy: static calls where types are known; stamp-based table
   dispatch where a send is dynamic (the stamp survives as the dynamic
   protocol).
4. The parity harness: every .d test runs interpreted and compiled; outputs
   must match.
5. A cross-compile demo: a host binary plus an arm-none-eabi freestanding
   build of the Phase 1 sample.

**Exit criteria:** SimpleTest and the Phase 1 sample compile and run natively
with output identical to the interpreter; the ARM build links.

### Phase 4 — The environment  (estimate: M–L)

**Goal:** G2 — incremental compilation in the background, a live image.

1. The dale daemon: inotify file watching, a background job scheduler over
   the module graph, incremental rebuild of affected modules.
2. Hot reload: redefine a class or method in a running image; existing
   instances keep their shape until an explicit migration hook runs —
   Smalltalk-style swap semantics.
3. dump() becomes a queryable inspector (`sys inspect: class Foo`), with
   structured output for the daemon — D7.
4. Protocol: JSON-RPC over stdio/socket first, LSP later; `dale watch` as
   the CLI front end.

**Exit criteria:** edit a method in a watched project — the log shows only
its module recompiling in the background, and the running image picks it up.

### Phase 5 — The memory strictness dial  (estimate: L)

**Goal:** G4 — the programmer chooses how strict memory is, per module.

1. Allocator strategies: manual (malloc/free, today's default), arena /
   region (request-scoped), traced (dev only), owned.
2. The `strictness:` attribute turns real:

```
module kernelheap strictness: manual.   /* C-like: malloc/free, no checks  */
module drivers   strictness: arena.     /* request-scoped regions          */
module usb       strictness: owned.     /* Rust-like: enforced at build    */
```

3. owned mode: affine types and borrow checking on the IR; strict modules
   must be fully statically typed; destructors / RAII; the interpreter
   enforces dynamically with warnings as best effort — static enforcement
   happens at build.
4. Cross-boundary transfer semantics between modules of different
   strictness (the ownership equivalent of an unsafe-boundary discipline).

**Exit criteria:** the same program builds in unchecked mode with zero
overhead and in owned mode rejects a use-after-move at build time; a
long-running interpreted program holds a flat memory profile in manual (with
`sys free:`) and arena modes.

### Phase 6 — Data abstraction and AI-assisted selection  (estimate: L — the differentiator)

**Goal:** G5 — the environment picks (or synthesizes) the right
representation so the designer never optimizes by hand. Built bottom-up:

1. Protocols / abstract classes: a message set with a hidden representation,
   bound to a concrete class at module link time — the abstraction the
   language is named for.
2. Contracts: pre/post conditions, invariants, and complexity annotations on
   protocol methods — asserted at runtime in interp mode, compiled into
   generated tests in build mode.
3. The collection library, written once abstractly — Sequence,
   OrderedCollection, Map, Set — with multiple representations each:
   singly-linked list, doubly-linked list, dynamic array (vector), ring
   buffer, hash table, B-tree.
4. Usage analysis: a static pass (which selectors are sent, iteration shape,
   index access, cardinality hints) plus dynamic profiling counters in the
   interpreter — eval.c is the natural instrumentation point.
5. The deterministic selector: cost model times usage profile chooses the
   representation at module build, logs the rationale, and always allows a
   programmer override.
6. The same machinery for control structure and algorithms — sorting first:
   insertion / merge / introsort / counting, selected by N-profile and
   comparator cost. Control-structure selection is algorithm selection; it
   needs only the same cost-contract plumbing.
7. The AI agent tier, in the daemon: (a) explains and challenges selections;
   (b) synthesizes a new representation as Dale source implementing the
   protocol when no library representation fits the profile; (c) generates
   its contract test suite and benchmark; (d) submits it as a patch. Anything
   the agent produces passes the same gates — protocol conformance, contract
   tests pass, benchmark beats or matches the incumbent, and human approval
   where configured. Every selection lands in an audit trail inspectable
   through the inspector.

Sketch of the designer's experience (design syntax, not implemented):

```
class SensorLog extends Sequence.   /* abstract: ordered, iterate forward */

/* after a build, the environment reports:
   SensorLog: representation = singly-linked list
   rationale: forward iteration only, no index access,
              no tail deletion, median cardinality 64
   alternatives rejected: doubly-linked list (+8 bytes per node),
                          vector (no index access observed)
   override: class SensorLog representation: vector.            */
```

**Exit criteria:** a program using abstract Sequence gets a vector when it
only iterates and indexes; the report explains why; an agent-proposed custom
representation passes its generated tests and is adopted as a normal reviewed
patch.

### Phase 7 — Optional long-range  (estimate: XL)

A direct LLVM backend; a bytecode VM for a faster portable interpreter;
self-hosting the compiler in Dale; image persistence. None of the five goals
requires this phase — it exists because a language that compiles through C
eventually wants its own backend.

## 6. Current files: survive, extend, or new

| File (lines) | Fate | Phase |
|---|---|---|
| lex.c (117), preproc.c (334) | survive; delimiter fix, module import | 0, 2 |
| dale1-4.c + expr.c (782) | survive; error recovery, reentrancy refactor | 0, 2 |
| make.c (233) | extend: layout facet, then IR builders | 1, 3 |
| eval.c (517) | survives forever: reference interpreter, profiling instrumentation | 4, 6 |
| symtbl.c (53), hash.c (109) | extend: per-module registry | 2 |
| dump.c (244) | extend: allocation census (Phase 0), queryable inspector | 0, 4 |
| objprim.c (60) | extend: allocation tracking, layouts | 0, 1 |
| daleprm.c (289) | extends into the libdale runtime and the open FFI | 1, 3 |
| dale.c (178) | becomes the batch driver and daemon entry | 4 |
| xtdio.c (107), ctype.c (266), lists.c (66) | survive as-is | — |
| test.c (406) | a standalone C test program, not part of the build (no test.o); keep as reference | — |
| desugar.c, sema.c, ir.c, cgen.c, borrow.c, usage.c, select.c, daemon | NEW | 1–6 |

Nearly all of today's ~3,600 lines survive. The plan adds components beside
the 1984 core rather than replacing it.

## 7. Risks and open design questions

1. **Borrow checking grafted onto an optionally-typed dynamic language** is
   the riskiest component (Phase 5). Mitigation: owned modules must be fully
   statically typed; the check runs on the IR at build; the interpreter never
   claims full enforcement (dynamic checks and warnings only).
2. **Hot reload versus strict memory** — owned objects cannot silently cross
   a module swap. Mitigation: migration hooks are explicit; strict modules
   reload conservatively (restart, not swap).
3. **AI proposals that are wrong or subtly non-conformant.** Mitigation: D5 —
   the deterministic core always works offline; verification gates on
   everything; audit trail; approval configurable per project.
4. **The reentrancy refactor touches every parser file.** Mitigation: Phase
   0's automated harness runs before and after; the change is mechanical
   (globals into a context struct).
5. **K&R heritage versus growth.** Mitigation: modernize to prototyped C
   file by file as each is touched; keep the 1984 style where it is
   harmless.
6. **Scope** — this is years of work for one contributor. Mitigation: phases
   ship standalone value, and the order above is also the order of value per
   effort.

Open design questions:

- Value vs reference semantics — proposal: classes are references (today's
  model), the new packed records are values. Confirm in Phase 1.
- The error model for compiled code: the interpreter continues on error;
  native code needs a real model. Proposal: errno-style results plus
  optional traps — C-like, not exceptions. Decide in Phase 3.
- How much dynamism compiled code retains: proposal — dynamic sends are
  legal anywhere but annotated, so cgen knows where table dispatch is
  required, and the cost stays visible in the build report.
- Image vs source as truth: proposal — source is truth, the running image is
  a cache; reload always re-derives from source. Keeps version control
  meaningful.
- ABI versioning for hot-swapped modules (Phase 4) and for representation
  swap boundaries (Phase 6).

## 8. Immediate next steps (PR-sized, in order)

1. Floats — DONE Dec 2026 (manual 2.A.20): real literals
   (digits '.' digits with an optional e-exponent; the fraction
   point is required, so '.' keeps its terminator job everywhere
   else), stamp-polymorphic arithmetic with C-like mixed promotion
   (integer/integer results unchanged; % integer-only, a real
   operand is an error), %g printing with the point forced on
   whole reals, DALE_REAL_SLOTS union storage. Gate 20/20
   (FloatTest added; the startup "real" stamp shifted every dump
   census by +2 — DumpTest's golden regenerated and reviewed).
2. C-style control-flow surface syntax — FIRST SLICE DONE Jan 2027
   (manual 2.A.21, Phase 1 item 9): if / if-else / else-if / while /
   for via the source desugarer (code/desugar.c at every fopen),
   CStyleTest 24/24 with three parity MATCHes, gate 21/21, every
   pre-existing golden byte-stable (the pass-through is structural).
   REMAINING: the Σ/Π quantifier notation (Phase 1 item 9's second
   slice) — `Σ(i; 1; n; i*i)` as an expression form on the same
   desugarer machinery, the UTF-8 seam already in place.
3. `sys free:` — the remaining half of Phase 0 item 5 (the census half
   landed with 2.A.3, Dec 2026); FreeInstance is already there, and in a
   counted world a free is a release.
4. Delimiter-aware reserved words — Phase 0 item 1.
5. Typed fixed-width classes (int8/16/32/64) — Phase 1 item 3, building on
   the dalearch.h profile and the width introspection that already landed.

Each is one session of work in this project's rhythm: implement,
regression-test every program, update the manual and known-issues, commit,
push.
