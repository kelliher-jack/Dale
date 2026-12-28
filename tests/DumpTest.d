/* DumpTest.d - verifies the debugging dump facilities (manual 2.A.13):

     sys dump      primitive call 19 - dumps the symbol table
                                    IMMEDIATELY, at the call point
     sys dumpend   primitive call 21 - sets DumpFlag; the symbol
                  table is dumped at the END of execution, after
                  parse() completes and the error summary prints

   There is also a command line opt-in that needs no source change:

     ./dale -dumptable file.d

   Without sys dumpend or -dumptable, no dump is printed at all.
   Note: this test prints TWO full symbol table dumps (one at the
   sys dump call, one at end of execution) - that is the point.
   Each dump ends with a LIVE OBJECT CENSUS section: the live
   registry aggregated by class - perm (permanent parser objects)
   vs runtime (counted live objects; nonzero at end of run is
   residue) - plus the registry-vs-MemLive cross-check line
   (manual 2.A.3).
*/
#include "basedefs.d"

class DumpTest
  superclass: object

  instance methods:
   external

    run
      ($
        var i integer.
        i <- 6;
        i <- i * 7;
        "Test 1 - arithmetic before any dump (6 * 7) = " print;
        i lprint;
        "Test 2 - sys dump prints the table at the call point: " print;
        "immediate dump follows" lprint;
        sys dump;
        "Test 3 - sys dumpend defers the dump to end of run: " print;
        "flag set, dump comes after the error summary" lprint;
        sys dumpend;
        "All dump tests completed" lprint;
      $)

endclass.

(DumpTest new) run;
