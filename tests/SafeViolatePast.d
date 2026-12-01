/* SafeViolatePast.d - safe-mode violation: PAST the end (2.A.18)

   EXPECTED OUTCOME: the interpreter prints a safe-memory diagnostic
   naming the operation, the offending address and the nearest live
   object, then halts with exit status 1.  This file is not a suite -
   a halted file cannot continue, so the violation stands alone.

       cd code && ./dale ../tests/SafeViolatePast.d
       echo $?    # 1, with the diagnostic above
*/

#include "basedefs.d"

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        var buf object; a integer; b integer.
        sys memsafe: 1;
        buf <- bytes new: 8;
        a <- buf address;
        b <- a + 8;
        "about to peek one byte PAST the buffer's end" lprint;
        sys peek: b;
        "SHOULD NOT REACH HERE" lprint;
      $)

endclass.

(Main new) run;
