/* ReturnTest.d - non-local return: return exits the enclosing method */

#include "basedefs.d"

class rt
  superclass: object

  instance methods:
   external

    early
      ($
        var r integer.
        r <- 0;
        (1 < 2) ifTrue:
          ($
            return 42;
          $);
        "ERROR - statements after return must not run" lprint;
        r <- 99;
        r;
      $)

    loopReturn
      ($
        var t integer.
        t <- 0;
        ($ t < 100; $) whileTrue:
          ($
            t ++;
            t > 3 ifTrue:
              ($
                return t;
              $);
          $);
        "ERROR - loop should have exited via return" lprint;
        1000;
      $)

    helper
      ($
        return 7;
      $)

    caller
      ($
        var v integer.
        v <- ((rt new) helper);
        "helper returned, caller continued, v = " print;
        v lprint;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        "Test 1 - early return from ifTrue: block = " print;
        ((rt new) early) lprint;
        "Test 2 - return exits whileTrue: loop = " print;
        ((rt new) loopReturn) lprint;
        "Test 3 - return exits only the inner method: " print;
        (rt new) caller;
        "All return tests completed" lprint;
      $)

endclass.

(Main new) run;
