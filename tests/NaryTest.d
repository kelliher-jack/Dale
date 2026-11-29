/* NaryTest.d - n-ary (multi-argument keyword) message evaluation */

#include "basedefs.d"

class math
  superclass: object

  instance methods:
   external

    sumTo: $ limit by: $ step
      ($
        var t integer; acc integer.
        t <- 0;
        acc <- 0;
        ($ t + step <= limit; $) whileTrue:
          ($
            t <- t + step;
            acc <- acc + t;
          $);
        acc;
      $)

    larger: $ a than: $ b
      ($
        var r integer.
        r <- b;
        a > b ifTrue:
          ($
            r <- a;
          $);
        r;
      $)

    sum: $ a with: $ b and: $ c
      ($
        a + b + c;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        "Test 1 - sumTo: 10 by: 3 (3+6+9) = " print;
        ((math new) sumTo: 10 by: 3) lprint;
        "Test 2 - larger: 3 than: 9 = " print;
        ((math new) larger: 3 than: 9) lprint;
        "Test 3 - larger: 9 than: 3 = " print;
        ((math new) larger: 9 than: 3) lprint;
        "Test 4 - sum: 2 with: 3 and: 4 = " print;
        ((math new) sum: 2 with: 3 and: 4) lprint;
        "All n-ary tests completed" lprint;
      $)

endclass.

(Main new) run;
