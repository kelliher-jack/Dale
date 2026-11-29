/* MemoryTest.d - reference-counted lifetimes (manual 2.A.17)

   sys liveobjects (primitive 36) returns the number of Dale objects
   alive right now.  Each test captures the count before and after a
   construct and asserts the EXACT delta, so a leak of one object per
   iteration fails the test.

   Delta arithmetic (one capture pair per method, so a is bound for
   the first time at the before-capture): the before-capture's own
   integer is created after its count is read and stays alive in a's
   slot, so it appears in the after-capture but not the before - a
   constant +1.  The sentinel statement 0; just before the
   after-capture leaves a permanent literal as the pending statement
   value (a block releases the previous statement's value only at the
   NEXT statement), so it adds nothing.  Everything else in the delta
   is the construct under test.

       cd code && ./dale ../tests/MemoryTest.d
*/

#include "basedefs.d"

class memtest
  superclass: object

  instance methods:
   external

    loopResidue
      ($
        var a integer; b integer; i integer; acc integer.
        i <- 0;
        acc <- 0;
        a <- sys liveobjects;
        ($ i < 2000; $) whileTrue:
          ($
            i <- i + 1;
            acc <- acc + i;
          $);
        0;
        b <- sys liveobjects;
        /*  delta 3: the capture integer (1) plus i's and acc's final
            values (2) - about 14000 objects passed through and were
            all released at their statement ends.                    */
        "Test 1 - 2000-iteration loop leaves only its variables (delta 3): " print;
        (b - a) == 3 print;
        " " lprint;
        "  acc = 2001000: " print;
        acc == 2001000 print;
        " " lprint;
      $)

    discardResidue
      ($
        var a integer; b integer.
        a <- sys liveobjects;
        1 + 2;
        3 * 4;
        5 - 1;
        6 & 3;
        7 | 8;
        0;
        b <- sys liveobjects;
        /*  delta 1: the capture integer only - every discarded
            statement's result is released at the next statement.   */
        "Test 2 - discarded statements release their results (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;
      $)

    scopeClose
      ($
        var a integer; b integer.
        a <- sys liveobjects;
        (memtest new) hog;
        0;
        b <- sys liveobjects;
        /*  delta 1: hog binds two locals; they are released when its
            activation frame closes, not leaked with it.            */
        "Test 3 - callee locals freed at scope close (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;
      $)

    blockEscape
      ($
        var a integer; b integer; r integer.
        a <- sys liveobjects;
        r <- ($ 40 + 2; $);
        0;
        b <- sys liveobjects;
        /*  delta 2: the capture integer plus r's 42 - the block's
            value escaped into a longer-lived slot and survives.    */
        "Test 4 - block result escapes into r (delta 2, r = 42): " print;
        (b - a) == 2 print;
        " " lprint;
        "  r = 42: " print;
        r == 42 print;
        " " lprint;
      $)

    nestedIntermediates
      ($
        var a integer; b integer; x integer.
        a <- sys liveobjects;
        x <- (1 + 2) * (3 + 4);
        0;
        b <- sys liveobjects;
        /*  delta 2: the sub-results 3 and 7 die with the statement;
            only x's 21 survives.                                   */
        "Test 5 - nested intermediates freed, x survives (delta 2, x = 21): " print;
        (b - a) == 2 print;
        " " lprint;
        "  x = 21: " print;
        x == 21 print;
        " " lprint;
      $)

    newLoop
      ($
        var a integer; b integer; k integer.
        k <- 0;
        a <- sys liveobjects;
        ($ k < 100; $) whileTrue:
          ($
            k <- k + 1;
            memtest new;
          $);
        0;
        b <- sys liveobjects;
        /*  delta 2: the capture integer plus k's final value - the
            100 created-and-discarded instances are all freed.      */
        "Test 6 - 100 discarded instances all freed (delta 2): " print;
        (b - a) == 2 print;
        " " lprint;
      $)

    storedInstance
      ($
        var a integer; b integer; keep object.
        a <- sys liveobjects;
        keep <- memtest new;
        0;
        b <- sys liveobjects;
        /*  delta 2: an instance stored into a variable is retained
            by its slot and survives the statement.                 */
        "Test 7 - stored instance survives (delta 2): " print;
        (b - a) == 2 print;
        " " lprint;
      $)

    resultEscape
      ($
        var a integer; b integer; r2 integer.
        a <- sys liveobjects;
        r2 <- (memtest new) makes42;
        0;
        b <- sys liveobjects;
        /*  delta 2: the returned value escapes into r2; the callee's
            frame and its receiver instance are still released.     */
        "Test 8 - method return escapes into r2 (delta 2, r2 = 42): " print;
        (b - a) == 2 print;
        " " lprint;
        "  r2 = 42: " print;
        r2 == 42 print;
        " " lprint;
      $)

    rebindReleases
      ($
        var a integer; b integer; t integer.
        a <- sys liveobjects;
        ($
          var t2 integer.
          t2 <- 7;
          t2 <- 8;
          t2 <- 9;
          0;
        $);
        t <- 1;
        t <- 2;
        0;
        b <- sys liveobjects;
        /*  delta 1: rebinding a variable releases its previous value
            (t2's 7 and 8 are gone; its 9 died with the block's
            frame; t holds only 2) - loops do not accumulate.       */
        "Test 9 - rebinding releases the old value (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;
        "  t = 2: " print;
        t == 2 print;
        " " lprint;
      $)

    hog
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

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        "=====================================" print;
        "DALE Memory Management Tests" lprint;
        "=====================================" lprint;
        (memtest new) loopResidue;
        (memtest new) discardResidue;
        (memtest new) scopeClose;
        (memtest new) blockEscape;
        (memtest new) nestedIntermediates;
        (memtest new) newLoop;
        (memtest new) storedInstance;
        (memtest new) resultEscape;
        (memtest new) rebindReleases;
        "All 9 memory tests completed" lprint;
      $)

endclass.

(Main new) run;
