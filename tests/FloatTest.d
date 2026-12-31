/* FloatTest.d - real-number literals and arithmetic (manual 2.A.20).

   Reals are DALE_REAL, the interpreter's preferred real from the
   dalearch.h fixed-width family (double on this port).  A real
   literal is digits '.' digits with an optional e-exponent - the
   fraction point is required, so '.' keeps its 1984 job as the
   declaration and statement terminator everywhere else.

   The arithmetic primitives are polymorphic: either operand real
   makes the operation real (the other side is promoted, C-like);
   two integers keep machine-width integer behavior, and % stays
   integer-only.  Printing is %g: six significant digits, trailing
   zeros trimmed, exponent form for large or small magnitudes - and
   a whole-number real always shows its point (4.0, never "4").
*/

#include "basedefs.d"

class real
  superclass: object
  instance variables:
    aReal _real.

  instance methods:
    external

    + $ aReal
      primitive call 0

    - $ aReal
      primitive call 1

    * $ aReal
      primitive call 2

    / $ aReal
      primitive call 3

    == $ aReal
      primitive call 5

    != $ aReal
      primitive call 6

    < $ aReal
      primitive call 7

    <= $ aReal
      primitive call 8

    > $ aReal
      primitive call 9

    >= $ aReal
      primitive call 10

    ++
      primitive call 11

    --
      primitive call 12

    print
      primitive call 13

    lprint
      primitive call 14

endclass.

class RealBox
  superclass: object
  instance variables:
    value real.

  instance methods:
   external

    set: $ aReal
      ($
        value <- aReal;
      $)

    show
      ($
        "Test 23 - a real held in an instance variable (3.5): " print;
        value print;
      $)

endclass.

class FloatTest
  superclass: object

  instance methods:
   external

    literals
      ($
        var r real.
        r <- 3.14;
        "Test 1 - Real literal (3.14): " print;
        r print;
        r <- 4.0;
        "Test 2 - Whole real keeps its point (4.0): " print;
        r print;
        r <- -2.5;
        "Test 3 - Negative real (-2.5): " print;
        r print;
        r <- 1.5e3;
        "Test 4 - Exponent form (1.5e3 = 1500.0): " print;
        r print;
        r <- 2.5e-2;
        "Test 5 - Negative exponent (2.5e-2 = 0.025): " print;
        r print;
        r <- 1000000.0;
        "Test 6 - Large magnitude goes exponential (1000000.0): " print;
        r print;
        r <- 0.1 + 0.2;
        "Test 7 - Print rounds to six significant digits (0.1 + 0.2): " print;
        r lprint;
      $)

    arithmetic
      ($
        var a real; b real; c real.
        a <- 1.5;
        b <- 2.25;
        c <- a + b;
        "Test 8 - Addition (1.5 + 2.25 = 3.75): " print;
        c print;
        c <- a - b;
        "Test 9 - Subtraction (1.5 - 2.25 = -0.75): " print;
        c print;
        c <- a * b;
        "Test 10 - Multiplication (1.5 * 2.25 = 3.375): " print;
        c print;
        c <- 7.5 / 2.5;
        "Test 11 - Division (7.5 / 2.5 = 3.0): " print;
        c print;
        c <- 1.0 / 3.0;
        "Test 12 - Repeating fraction (1.0 / 3.0): " print;
        c print;
        c <- 10.0 / 4;
        "Test 13 - Real-valued division (10.0 / 4 = 2.5): " print;
        c print;
      $)

    mixed
      ($
        var i integer; r real; m real; b boolean.
        i <- 1;
        r <- 2.5;
        m <- i + r;
        "Test 14 - Mixed addition, integer receiver (1 + 2.5 = 3.5): " print;
        m print;
        m <- r + i;
        "Test 15 - Mixed addition, real receiver (2.5 + 1 = 3.5): " print;
        m print;
        i <- 7 / 2;
        "Test 16 - Integer division unchanged (7 / 2 = 3): " print;
        i print;
        m <- 7.0 / 2;
        "Test 17 - Mixed division (7.0 / 2 = 3.5): " print;
        m print;
        b <- (5 == 5.0);
        "Test 18 - Mixed equality (5 == 5.0): " print;
        b print;
        b <- (5 < 5.1);
        "Test 19 - Mixed comparison (5 < 5.1): " print;
        b print;
      $)

    incdec
      ($
        var r real.
        r <- 2.5;
        r ++;
        "Test 20 - Increment (2.5++ = 3.5): " print;
        r print;
        r --;
        "Test 21 - Decrement (3.5-- = 2.5): " print;
        r print;
      $)

    realvars
      ($
        var x real.
        x <- 1.25;
        "Test 22 - Real local variable (1.25 * 2 = 2.5): " print;
        x * 2 print;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    runTests
      ($
        var box RealBox.
        "=====================================" print;
        "DALE Real Number Test Suite" print;
        "=====================================" print;
        " " print;

        (FloatTest new) literals;
        " " print;
        (FloatTest new) arithmetic;
        " " print;
        (FloatTest new) mixed;
        " " print;
        (FloatTest new) incdec;
        " " print;
        (FloatTest new) realvars;
        " " print;
        box <- (RealBox new);
        box set: 3.5;
        box show;
        " " print;

        "=====================================" print;
        "All real tests completed!" print;
        "=====================================" print;
      $)

endclass.

Main new runTests;
