/* SafeViolateIndex.d - safe-mode violation: index out of bounds,
   driven by the -safe command-line option (2.A.18)

   EXPECTED OUTCOME: run WITH the -safe option, the interpreter
   prints a safe-memory diagnostic naming the operation, the index
   and the count, then halts with exit status 1.  This file is not a
   suite - a halted file cannot continue, so the violation stands
   alone.  (Run WITHOUT -safe it is in dangerous mode and the
   unchecked read silently returns garbage - that contrast is the
   point of the mode dial.)

       cd code && ./dale -safe ../tests/SafeViolateIndex.d
       echo $?    # 1, with the diagnostic above
*/

#include "basedefs.d"

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        var arr object.
        "mode (1 when -safe is given): " print;
        (sys memsafe) lprint;
        arr <- array new: 3;
        "about to read slot 5 of a 3-slot array" lprint;
        arr at: 5;
        "SHOULD NOT REACH HERE" lprint;
      $)

endclass.

(Main new) run;
