/* PrecedenceTest.d - C-like binary operator precedence (manual 2.A.14).

   Binary operators now bind by level, tightest first:
     *  /  %        (level 4)
     +  -           (level 3)
     <  <=  >  >=   (level 2)
     ==  !=         (level 1)
   All levels are left-associative; parentheses override as usual.
   Before this, Dale evaluated binary chains strictly left to
   right, so 2 + 3 * 4 gave 20, not 14.
*/
#include "basedefs.d"

class PrecedenceTest
  superclass: object

  instance methods:
   external

    run
      ($
        var a integer; t boolean; i integer; count integer.

        "Test 1 - * tighter than + (2 + 3 * 4 = 14): " print;
        a <- 2 + 3 * 4;
        a lprint;

        "Test 2 - * tighter than + (2 * 3 + 4 = 10): " print;
        a <- 2 * 3 + 4;
        a lprint;

        "Test 3 - left associative - (10 - 2 - 3 = 5): " print;
        a <- 10 - 2 - 3;
        a lprint;

        "Test 4 - left associative / (20 / 2 / 5 = 2): " print;
        a <- 20 / 2 / 5;
        a lprint;

        "Test 5 - mixed levels (2 + 3 * 4 - 6 / 2 = 11): " print;
        a <- 2 + 3 * 4 - 6 / 2;
        a lprint;

        "Test 6 - parentheses override ((2 + 3) * 4 = 20): " print;
        a <- (2 + 3) * 4;
        a lprint;

        "Test 7 - same level % and * left to right (6 % 4 * 2 = 4): " print;
        a <- 6 % 4 * 2;
        a lprint;

        "Test 8 - additive tighter than relational (1 + 2 == 3 is TRUE): " print;
        t <- 1 + 2 == 3;
        t print;
        " " lprint;

        "Test 9 - relational tighter than equality (1 < 2 == 3 < 4 is TRUE): " print;
        t <- 1 < 2 == 3 < 4;
        t print;
        " " lprint;

        "Test 10 - both sides regroup (2 * 3 + 4 * 5 = 26): " print;
        a <- 2 * 3 + 4 * 5;
        a lprint;

        "Test 11 - precedence with a variable (8 + 2 * 3 = 14): " print;
        a <- 8;
        a <- a + 2 * 3;
        a lprint;

        "Test 12 - precedence in a loop condition (i < 2 + 6 runs 8 times): " print;
        i <- 0;
        count <- 0;
        ($ i < 2 + 6; $) whileTrue:
          ($
            i ++;
            count ++;
          $);
        count lprint;

        "All precedence tests completed" lprint;
      $)

endclass.

(PrecedenceTest new) run;
