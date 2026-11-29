/* fulltest.d - THE consolidated Dale regression suite (Nov 2026).

   One program, one command, every regression:

       cd code && ./dale ../tests/fulltest.d

   It consolidates the coverage of the individual test files
   (SimpleTest, ControlFlowTest, NaryTest, ReturnTest, IncludeTest,
   CommentTest, StampTest, PrecedenceTest, MemoryTest) so a single
   run guards every feature.  The machineWidth, bitwise and shifts
   sections cover the machine-architecture profile (dalearch.h,
   manual 2.A.15) and the bitwise/shift operators (manual 2.A.16);
   the memoryMgmt section covers reference-counted lifetimes -
   statement-end temporaries and scope-close locals (dalemem.c,
   manual 2.A.17).  The individual files remain for focused runs,
   and DumpTest.d stays separate on purpose: its tests print full
   symbol tables and would drown these results.

   This file itself exercises #include (basedefs.d) and multi-line
   comments on the way through.  Adding a test: append it to the
   matching section method below, keep the numbering continuous,
   and update the final count line.  Numbering is manual - Dale
   has no reflection yet.

   Expected result: every Test line shows its documented value,
   the last line reads "All 70 tests completed", and the
   interpreter reports "No errors."

   The machineWidth values are for a 64-bit LP64 host (longestbits
   64, addrbits 64, longbits 64); on a 32-bit build of the same
   interpreter they report 32 and the wide-value tests wrap at the
   32-bit word - that is the point of the machine family profile.
*/
#include "basedefs.d"

/*  a multi-line comment immediately after the include, with the
    closing marker alone on its own line - the CommentTest
    regression case that used to swallow the rest of a file
*/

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
          ($ r <- a; $);
        r;
      $)

    sum: $ a with: $ b and: $ c
      ($
        a + b + c;
      $)

endclass.

class rt
  superclass: object

  instance methods:
   external

    early
      ($
        (1 < 2) ifTrue:
          ($
            return 42;
          $);
        "ERROR - statements after return must not run" lprint;
        99;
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

class FullTest
  superclass: object

  instance methods:
   external

    arithmetic
      ($
        var a integer; b integer; c integer.
        a <- 10;
        b <- 20;
        c <- a + b;
        "Test 1 - addition (10 + 20 = 30): " print;
        c lprint;
        a <- 50;
        b <- 15;
        c <- a - b;
        "Test 2 - subtraction (50 - 15 = 35): " print;
        c lprint;
        a <- 7;
        b <- 8;
        c <- a * b;
        "Test 3 - multiplication (7 * 8 = 56): " print;
        c lprint;
        a <- 100;
        b <- 4;
        c <- a / b;
        "Test 4 - division (100 / 4 = 25): " print;
        c lprint;
        a <- 17;
        b <- 5;
        c <- a % b;
        "Test 5 - modulo (17 % 5 = 2): " print;
        c lprint;
      $)

    comparisons
      ($
        var a integer; b integer; c boolean.
        a <- 5;
        b <- 5;
        c <- (a == b);
        "Test 6 - equal (5 == 5): " print;
        c print;
        " " lprint;
        a <- 5;
        b <- 10;
        c <- (a != b);
        "Test 7 - not equal (5 != 10): " print;
        c print;
        " " lprint;
        a <- 3;
        b <- 7;
        c <- (a < b);
        "Test 8 - less than (3 < 7): " print;
        c print;
        " " lprint;
        a <- 10;
        b <- 5;
        c <- (a > b);
        "Test 9 - greater than (10 > 5): " print;
        c print;
        " " lprint;
      $)

    increments
      ($
        var i integer.
        i <- 5;
        i ++;
        "Test 10 - increment (5++ = 6): " print;
        i lprint;
        i <- 10;
        i --;
        "Test 11 - decrement (10-- = 9): " print;
        i lprint;
      $)

    strings
      ($
        "Test 12 - string print: Hello World" print;
        " " lprint;
        "Test 13 - string lprint: This is a string literal" lprint;
      $)

    assignment
      ($
        var x integer; y integer; z integer.
        x <- 1;
        y <- 2;
        z <- x + y;
        "Test 14 - variables (x=1, y=2, z=x+y=3): " print;
        z lprint;
      $)

    expressions
      ($
        var a integer; b integer; c integer; ans integer.
        a <- 100;
        b <- 30;
        c <- 5;
        ans <- ((a - b) * c) / 5;
        "Test 15 - combined ((100-30)*5/5 = 70): " print;
        ans lprint;
        a <- 10;
        b <- 5;
        c <- 2;
        ans <- a + b * c;
        "Test 16 - precedence (10 + 5*2 = 20): " print;
        ans lprint;
        ans <- 2 + 3 * 4;
        "Test 17 - precedence (2 + 3*4 = 14): " print;
        ans lprint;
        ans <- 10 - 2 - 3;
        "Test 18 - left associative (10 - 2 - 3 = 5): " print;
        ans lprint;
        ans <- (2 + 3) * 4;
        "Test 19 - parentheses ((2 + 3) * 4 = 20): " print;
        ans lprint;
      $)

    controlFlow
      ($
        var i integer; sum integer.
        "Test 20 - ifTrue: true condition: " print;
        (5 < 10) ifTrue:
          ($ "ran" lprint; $);
        "Test 21 - ifTrue: false condition: " print;
        (5 > 10) ifTrue:
          ($ "ERROR - must not run" lprint; $);
        "skipped" lprint;
        "Test 22 - ifFalse: false condition: " print;
        (5 > 10) ifFalse:
          ($ "ran" lprint; $);
        "Test 23 - ifFalse: true condition: " print;
        (5 < 10) ifFalse:
          ($ "ERROR - must not run" lprint; $);
        "skipped" lprint;
        i <- 1;
        sum <- 0;
        ($ i < 6; $) whileTrue:
          ($
            sum <- sum + i;
            i ++;
          $);
        "Test 24 - whileTrue: sum 1..5 = " print;
        sum lprint;
        i <- 10;
        ($ i > 15; $) whileFalse:
          ($ i ++; $);
        "Test 25 - whileFalse: i runs to 16 = " print;
        i lprint;
      $)

    nary
      ($
        "Test 26 - sumTo: 10 by: 3 (3+6+9) = " print;
        ((math new) sumTo: 10 by: 3) lprint;
        "Test 27 - larger: 3 than: 9 = " print;
        ((math new) larger: 3 than: 9) lprint;
        "Test 28 - sum: 2 with: 3 and: 4 = " print;
        ((math new) sum: 2 with: 3 and: 4) lprint;
      $)

    nonLocalReturn
      ($
        "Test 29 - early return from ifTrue: block = " print;
        ((rt new) early) lprint;
        "Test 30 - return exits whileTrue: loop = " print;
        ((rt new) loopReturn) lprint;
        "Test 31 - return exits only the inner method: " print;
        (rt new) caller;
      $)

    machineWidth
      ($
        var wide integer; big integer.
        wide <- 4000000000;
        wide <- wide + wide;
        "Test 33 - machine-width addition (4e9 + 4e9 = 8000000000): " print;
        wide lprint;
        wide <- 1000000;
        wide <- wide * wide;
        "Test 34 - machine-width multiply (1e6 * 1e6 = 1000000000000): " print;
        wide lprint;
        big <- 9223372036854775807;
        "Test 35 - widest positive literal (9223372036854775807): " print;
        big lprint;
        wide <- 0 - 9223372036854775807;
        "Test 36 - widest negative value (0 - max = -9223372036854775807): " print;
        wide lprint;
        wide <- 8000000000;
        wide <- wide / 4;
        "Test 37 - machine-width division (8000000000 / 4 = 2000000000): " print;
        wide lprint;
        "Test 38 - sys charbits (8): " print;
        sys charbits lprint;
        "Test 39 - sys shortbits (16): " print;
        sys shortbits lprint;
        "Test 40 - sys intbits (32): " print;
        sys intbits lprint;
        "Test 41 - sys longbits (64): " print;
        sys longbits lprint;
        "Test 42 - sys longestbits (64): " print;
        sys longestbits lprint;
        "Test 43 - sys addrbits (64): " print;
        sys addrbits lprint;
        "Test 44 - sys floatbits (32) and doublebits (64): " print;
        sys floatbits print;
        " " print;
        sys doublebits lprint;
      $)

    bitwise
      ($
        var b integer.
        b <- 12 & 10;
        "Test 45 - bitwise and (12 & 10 = 8): " print;
        b lprint;
        b <- 12 | 10;
        "Test 46 - bitwise or (12 | 10 = 14): " print;
        b lprint;
        b <- 12 ^ 10;
        "Test 47 - bitwise xor (12 ^ 10 = 6): " print;
        b lprint;
        b <- ~ 12;
        "Test 48 - complement (~ 12 = -13): " print;
        b lprint;
        b <- ~ 0;
        "Test 49 - complement of zero (~ 0 = -1): " print;
        b lprint;
        b <- -1 & 255;
        "Test 50 - mask idiom (-1 & 255 = 255): " print;
        b lprint;
        b <- 6 & 4 | 1;
        "Test 51 - & binds tighter than | (6 & 4 | 1 = 5): " print;
        b lprint;
        b <- 1 | 2 ^ 3 & 4;
        "Test 52 - full ladder (1 | 2 ^ 3 & 4 = 3): " print;
        b lprint;
        b <- 0xFF & 0x0F;
        "Test 53 - hex literals (0xFF & 0x0F = 15): " print;
        b lprint;
      $)

    shifts
      ($
        var s integer.
        s <- 1 << 10;
        "Test 54 - left shift (1 << 10 = 1024): " print;
        s lprint;
        s <- 1024 >> 10;
        "Test 55 - right shift (1024 >> 10 = 1): " print;
        s lprint;
        s <- 1 << 62;
        "Test 56 - wide shift (1 << 62 = 4611686018427387904): " print;
        s lprint;
        s <- 1 << 63;
        "Test 57 - sign bit wrap (1 << 63 = -9223372036854775808): " print;
        s lprint;
        s <- -16 >> 2;
        "Test 58 - arithmetic right shift (-16 >> 2 = -4): " print;
        s lprint;
        s <- -1 >> 63;
        "Test 59 - sign fill (-1 >> 63 = -1): " print;
        s lprint;
        s <- 5 << 64;
        "Test 60 - shift count reaches width (5 << 64 = 0): " print;
        s lprint;
        s <- 1 << 2 + 3;
        "Test 61 - + binds tighter than << (1 << 2 + 3 = 32): " print;
        s lprint;
        s <- 3 << 4 << 2;
        "Test 62 - shifts left associative (3 << 4 << 2 = 192): " print;
        s lprint;
      $)

    memoryLoops
      ($
        var a integer; b integer; i integer; acc integer.

        /*  sys liveobjects (primitive 36) counts every Dale object
            alive.  Each memory test captures the count before and
            after a construct and asserts the EXACT delta, so a leak
            of one object per iteration fails the test.  Two things
            besides the construct under test appear in every delta:
            the before-capture's own integer (its variable slot keeps
            it alive, +1), and the value of the statement before the
            after-capture, which a block releases only at the NEXT
            statement - the sentinel statement 0; suppresses that one
            by leaving a permanent literal pending.               */

        /*  Test 63: about 2100 objects pass through the loop
            (intermediate integers, condition booleans, variable
            wrappers); the only survivors are the method's own two
            loop variables.                                       */
        i <- 0;
        acc <- 0;
        a <- sys liveobjects;
        ($ i < 300; $) whileTrue:
          ($
            i <- i + 1;
            acc <- acc + i;
          $);
        0;
        b <- sys liveobjects;
        "Test 63 - 300-iteration loop leaves only its variables (delta 3): " print;
        (b - a) == 3 print;
        " " lprint;
        "  and acc = 45150: " print;
        acc == 45150 print;
        " " lprint;

        /*  Test 64: each discarded statement's result is released at
            the next statement boundary - nothing accumulates.      */
        a <- sys liveobjects;
        1 + 2;
        3 * 4;
        5 - 1;
        0;
        b <- sys liveobjects;
        /*  Delta arithmetic for the second test in a method: the
            rebind of a releases the previous capture's integer during
            the capture statement (after the count is read), and the
            new one is created after - so paired captures cancel the
            capture integers and the delta is the residue alone.  */
        "Test 64 - discarded statements release their results (delta 0): " print;
        (b - a) == 0 print;
        " " lprint;
      $)

    memoryScopes
      ($
        var a integer; b integer; r integer.

        /*  Test 65: memoryHog binds two locals; they are released
            when its activation frame closes, not leaked with it.   */
        a <- sys liveobjects;
        (FullTest new) memoryHog;
        0;
        b <- sys liveobjects;
        "Test 65 - callee locals freed at scope close (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;

        /*  Test 66: a block's value escapes into r and survives;
            the block itself leaves nothing behind.                */
        a <- sys liveobjects;
        r <- ($ 40 + 2; $);
        0;
        b <- sys liveobjects;
        /*  Paired captures (see Test 64): delta = r's 42 alone. */
        "Test 66 - block result escapes into r (delta 1, r = 42): " print;
        (b - a) == 1 print;
        " " lprint;
        "  r = 42: " print;
        r == 42 print;
        " " lprint;
      $)

    memoryNested
      ($
        var a integer; b integer; x integer; k integer.

        /*  Test 67: the nested sub-results 3 and 7 die with the
            statement; only x's 21 survives.                        */
        a <- sys liveobjects;
        x <- (1 + 2) * (3 + 4);
        0;
        b <- sys liveobjects;
        "Test 67 - nested intermediates freed, x survives (delta 2, x = 21): " print;
        (b - a) == 2 print;
        " " lprint;
        "  x = 21: " print;
        x == 21 print;
        " " lprint;

        /*  Test 68: 100 instances created and discarded inside a
            loop - all 100 freed.                                  */
        k <- 0;
        a <- sys liveobjects;
        ($ k < 100; $) whileTrue:
          ($
            k <- k + 1;
            FullTest new;
          $);
        0;
        b <- sys liveobjects;
        /*  Paired captures: delta = k's final value alone. */
        "Test 68 - 100 discarded instances all freed (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;
      $)

    memoryStored
      ($
        var a integer; b integer; r2 integer; keep object.

        /*  Test 69: an instance stored into a variable is retained
            by its slot and survives the statement.                 */
        a <- sys liveobjects;
        keep <- FullTest new;
        0;
        b <- sys liveobjects;
        "Test 69 - stored instance survives (delta 2): " print;
        (b - a) == 2 print;
        " " lprint;

        /*  Test 70: a value returned from a method escapes into r2;
            the callee's frame and receiver are still released.     */
        a <- sys liveobjects;
        r2 <- (FullTest new) makes42;
        0;
        b <- sys liveobjects;
        /*  Paired captures: delta = r2's 42 alone. */
        "Test 70 - method return escapes into r2 (delta 1, r2 = 42): " print;
        (b - a) == 1 print;
        " " lprint;
        "  r2 = 42: " print;
        r2 == 42 print;
        " " lprint;
      $)

    memoryHog
      ($
        var x integer; y integer.
        x <- 41;
        y <- x + 1;
        0;
      $)

    makes42
      ($
        40 + 2;
      $)

    final
      ($
        /*  a multi-line comment inside the last method, spanning
            lines, with code on both sides of it - the CommentTest
            in-block case                                    */
        "Test 32 - code after in-block multi-line comment: " print;
        "ok" lprint;
        "All 70 tests completed" lprint;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    runTests
      ($
        "=====================================" print;
        "DALE Full Regression Suite" lprint;
        "=====================================" lprint;
        (FullTest new) arithmetic;
        (FullTest new) comparisons;
        (FullTest new) increments;
        (FullTest new) strings;
        (FullTest new) assignment;
        (FullTest new) expressions;
        (FullTest new) controlFlow;
        (FullTest new) nary;
        (FullTest new) nonLocalReturn;
        (FullTest new) machineWidth;
        (FullTest new) bitwise;
        (FullTest new) shifts;
        (FullTest new) memoryLoops;
        (FullTest new) memoryScopes;
        (FullTest new) memoryNested;
        (FullTest new) memoryStored;
        (FullTest new) final;
      $)

endclass.

Main new runTests;
