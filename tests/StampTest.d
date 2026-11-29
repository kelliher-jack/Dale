/* StampTest.d - regression test for the symbol stamp order fix
   (manual 2.A.11).

   dSYMBOL is now created first in dale.c's init sequence, so every
   early d* symbol bucket - dCLASS through dSELF, including "self",
   "integer" and "string" - carries a real class stamp and eval()
   reaches its dSYMBOL branch for them instead of falling through
   every class branch and returning the raw bucket.

   What is verified here: an explicit self reference inside a method
   now reports itself honestly as an unbound symbol (a visible
   warning instead of silently evaluating to the raw self bucket),
   evaluation continues normally, a method can still return self,
   and nothing crashes.  Binding self to the current receiver is the
   follow-up work that comes with instance variables (manual 2.A.3).
*/
#include "basedefs.d"

class StampTest
  superclass: object

  instance methods:
   external

    usesSelf
      ($
        var i integer.
        i <- 41;
        "Test 1 - statements run before a self reference: " print;
        i lprint;
        self;
      $)

    yieldsSelf
      ($
        "Test 2 - method returning self still returns: " print;
        return self;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        (StampTest new) usesSelf;
        (StampTest new) yieldsSelf;
        "Test 3 - execution continued after both: " print;
        "ok" lprint;
        "All stamp tests completed" lprint;
      $)

endclass.

Main new run;
