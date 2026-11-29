/* IncludeTest.d - verifies #include: the base classes come from basedefs.d */

#include "basedefs.d"

class IncludeTest
  superclass: object

  instance methods:
   external

    run
      ($
        var i integer; sum integer.
        i <- 1;
        sum <- 0;
        ($ i < 6; $) whileTrue:
          ($
            sum <- sum + i;
            i ++;
          $);
        "Test 1 - included classes, whileTrue sum 1..5 = " print;
        sum lprint;
        "Test 2 - included classes, in-place -- (i was 6) = " print;
        i --;
        i lprint;
        "Test 3 - included classes, arithmetic (7 * 8) = " print;
        7 * 8 lprint;
        "All include tests completed" lprint;
      $)

endclass.

(IncludeTest new) run;
