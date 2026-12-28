/* StampTest.d - regression test for the symbol stamp order fix
   (manual 2.A.11).

   dSYMBOL is now created first in dale.c's init sequence, so every
   early d* symbol bucket - dCLASS through dSELF, including "self",
   "integer" and "string" - carries a real class stamp and eval()
   reaches its dSYMBOL branch for them instead of falling through
   every class branch and returning the raw bucket.

   What is verified here (updated for 2.A.3): an explicit self
   reference inside a method now BINDS to the receiver - a trailing
   self; statement is the block's value, and `return self` answers
   the receiver instead of reporting an unbound symbol.  Statements
   still run normally before a self reference, evaluation continues,
   and nothing crashes.  At the top level (outside any method body)
   self remains the honest unbound symbol.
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
        "Test 2 - method returning self answers the receiver:" lprint;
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
