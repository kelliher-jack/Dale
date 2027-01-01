/* CStyleTest.d - C-style control-flow surface syntax (manual 2.A.21).
 *
 * Every computational C-style form is paired in the same method with
 * its literal base-Dale expansion and the two results compared - the
 * parity gate: the desugarer must produce exactly what the base form
 * produces, or the test prints MISMATCH.
 *
 * Also covered: the statement-position-only trigger (identifiers and
 * selectors named if/if: are untouched), string and comment
 * protection, compound operators (== != <= >=) never mistaken for
 * assignment, both body forms ({} and ($ $)), missing-semicolon
 * statement boundaries, multi-line headers (impossible for the
 * line-at-a-time preprocessor), and the empty for-condition with a
 * return-based exit.
 */

#include "basedefs.d"

class CStyleTest
  superclass: object

  instance methods:
   external

    /* prints once per evaluation: test 8 counts the lines */
    note
      ($ "cond evaluated" lprint; 2; $)


    testIfTrue
      ($
        "Test 1 - if true runs body: " print;
        if (1 < 2) { "ran" lprint; };
      $)

    testIfFalse
      ($
        "Test 2 - if false skips body: " print;
        if (2 < 1) { "ERROR - ran" lprint; };
        "skipped" lprint;
      $)

    testIfElseTrue
      ($
        "Test 3 - if-else, true takes then: " print;
        if (1 < 2) { "then" lprint; } else { "ERROR - else" lprint; };
      $)

    testIfElseFalse
      ($
        "Test 4 - if-else, false takes else: " print;
        if (2 < 1) { "ERROR - then" lprint; } else { "else" lprint; };
      $)

    testElseIfFirst
      ($
        "Test 5 - else-if chain, first branch: " print;
        if (1 < 2) { "first" lprint; }
        else if (2 < 3) { "ERROR - second" lprint; }
        else { "ERROR - final" lprint; };
      $)

    testElseIfMiddle
      ($
        "Test 6 - else-if chain, middle branch: " print;
        if (5 < 4) { "ERROR - first" lprint; }
        else if (4 < 5) { "middle" lprint; }
        else { "ERROR - final" lprint; };
      $)

    testElseIfFinal
      ($
        "Test 7 - else-if chain, final else: " print;
        if (5 < 4) { "ERROR - first" lprint; }
        else if (4 < 3) { "ERROR - second" lprint; }
        else { "final" lprint; };
      $)

    testCondEvaluatedOnce
      ($
        "Test 8 - if-else condition evaluated once (one line above): " print;
        if ((self note) < 3) { "then" lprint; } else { "else" lprint; };
      $)

    testIfParenBody
      ($
        "Test 9 - ($ $) body form: " print;
        if (1 < 2) ($ "dollars body" lprint; $);
      $)

    testIfLastStatement
      ($
        "Test 10 - construct as last statement, no trailing ;: " print;
        if (1 < 2) { "terminated by desugarer" lprint; }
      $)

    testStmtAfterIf
      ($
        "Test 11 - statement directly after construct: " print;
        if (1 < 2) { "a" print; } "b" lprint;
      $)

endclass.

class CStyleTest2
  superclass: object

  instance methods:
   external


    /* a keyword selector named if: - must be untouched by the
       desugarer (if: is a message, not a statement) */
    if: $ aBlock
      ($ "if: selector reached" lprint; $)
    testWhileSum
      ($
        var i integer; csum integer; bsum integer.
        "Test 12 - while sum 1..5 (C-style vs base): " print;
        i <- 1; csum <- 0;
        while (i < 6) { csum <- csum + i; i ++; };
        i <- 1; bsum <- 0;
        ($ i < 6; $) whileTrue: { bsum <- bsum + i; i ++; };
        csum lprint;
        "        base form: " print; bsum lprint;
        "        parity: " print;
        (csum == bsum) ifTrue: { "MATCH" lprint; };
        (csum == bsum) ifFalse: { "MISMATCH" lprint; };
      $)

    testWhileZero
      ($
        var i integer; n integer.
        "Test 13 - while with false condition (zero passes): " print;
        i <- 0; n <- 0;
        while (i > 5) { n <- n + 1; };
        n lprint;
      $)

    testWhileEqCond
      ($
        var i integer.
        "Test 14 - while (i == 3) exits at i=4 (== untouched): " print;
        i <- 3;
        while (i == 3) { i ++; };
        i lprint;
      $)

    testIfInsideWhile
      ($
        var i integer; evens integer.
        "Test 15 - if inside while body, even count 1..6 = " print;
        i <- 1; evens <- 0;
        while (i <= 6) {
          if (i % 2 == 0) { evens <- evens + 1; };
          i ++;
        };
        evens lprint;
      $)

    testForSum
      ($
        var i integer; csum integer; bsum integer; j integer.
        "Test 16 - for sum 1..5 (C-style vs base): " print;
        csum <- 0;
        for (i = 1; i <= 5; i = i + 1) { csum <- csum + i; };
        bsum <- 0; j <- 1;
        ($ j <= 5; $) whileTrue: { bsum <- bsum + j; j ++; };
        csum lprint;
        "        base form: " print; bsum lprint;
        "        parity: " print;
        (csum == bsum) ifTrue: { "MATCH" lprint; };
        (csum == bsum) ifFalse: { "MISMATCH" lprint; };
      $)

    testForDaleHeader
      ($
        var i integer; n integer.
        "Test 17 - for with Dale <- in header, sum 2..4 = " print;
        n <- 0;
        for (i <- 2; i < 5; i <- i + 1) { n <- n + i; };
        n lprint;
      $)

    testForEmptyInit
      ($
        var i integer; n integer.
        "Test 18 - for with empty init, count to 3 = " print;
        i <- 0; n <- 0;
        for (; i < 3; i ++) { n <- n + 1; };
        n lprint;
      $)

    testForMultiline
      ($
        var i integer; sum integer.
        "Test 19 - for header across lines, sum 1..4 = " print;
        sum <- 0;
        for (i = 1;
             i <= 4;
             i = i + 1) {
          sum <- sum + i;
        };
        sum lprint;
      $)

    testNestedFor
      ($
        var i integer; j integer; count integer; bcount integer; k integer; m integer.
        "Test 20 - nested for 3x4 (C-style vs base): " print;
        count <- 0;
        for (i = 0; i < 3; i = i + 1) {
          for (j = 0; j < 4; j = j + 1) {
            count <- count + 1;
          };
        };
        bcount <- 0; k <- 0;
        ($ k < 3; $) whileTrue: {
          m <- 0;
          ($ m < 4; $) whileTrue: { bcount <- bcount + 1; m ++; };
          k ++;
        };
        count lprint;
        "        base form: " print; bcount lprint;
        "        parity: " print;
        (count == bcount) ifTrue: { "MATCH" lprint; };
        (count == bcount) ifFalse: { "MISMATCH" lprint; };
      $)

    testIfInsideFor
      ($
        var i integer; out string.
        "Test 21 - if inside for body, FizzBuzz-ish 1..6: " print;
        for (i = 1; i <= 6; i = i + 1) {
          if (i % 3 == 0) { "fizz" lprint; } else { i lprint; };
        };
      $)

    testProtectedText
      ($
        "Test 22 - strings and comments are verbatim:" lprint;
        "if (x) {y} while (z) for (w) = in a string" lprint;
        /* if (a) {b} else {c} while (d) for (e; e; e) {f} - a comment */
        if /* mid-construct comment */ (1 < 2) { "comment-transparent" lprint; };
      $)

    testBoundaryNames
      ($
        var if integer; whilex integer; forbid integer.
        "Test 23 - if/whilex/forbid as identifiers: " print;
        if <- 3;
        whilex <- 4;
        forbid <- 5;
        "if=" print; if print; " whilex=" print; whilex print;
        " forbid=" print; forbid lprint;
        if (whilex < forbid) { "words are not reserved" lprint; };
        self if: { "if: block argument ran" lprint; };
      $)

    testInfiniteForExit
      ($
        var i integer.
        "Test 24 - for with empty condition, return exit at i=3: " print;
        i <- 0;
        for (i = 0; ; i = i + 1) {
          if (i == 3) { "exited" lprint; return 0; };
        };
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    runTests
      ($
        "=====================================" print;
        "DALE C-Style Control Flow Test Suite" lprint;
        "=====================================" lprint;

        (CStyleTest new) testIfTrue;
        (CStyleTest new) testIfFalse;
        (CStyleTest new) testIfElseTrue;
        (CStyleTest new) testIfElseFalse;
        (CStyleTest new) testElseIfFirst;
        (CStyleTest new) testElseIfMiddle;
        (CStyleTest new) testElseIfFinal;
        (CStyleTest new) testCondEvaluatedOnce;
        (CStyleTest new) testIfParenBody;
        (CStyleTest new) testIfLastStatement;
        (CStyleTest new) testStmtAfterIf;
        (CStyleTest2 new) testWhileSum;
        (CStyleTest2 new) testWhileZero;
        (CStyleTest2 new) testWhileEqCond;
        (CStyleTest2 new) testIfInsideWhile;
        (CStyleTest2 new) testForSum;
        (CStyleTest2 new) testForDaleHeader;
        (CStyleTest2 new) testForEmptyInit;
        (CStyleTest2 new) testForMultiline;
        (CStyleTest2 new) testNestedFor;
        (CStyleTest2 new) testIfInsideFor;
        (CStyleTest2 new) testProtectedText;
        (CStyleTest2 new) testBoundaryNames;
        (CStyleTest2 new) testInfiniteForExit;

        "=====================================" print;
        "All C-style control flow tests completed!" lprint;
        "=====================================" lprint;
      $)

endclass.

Main new runTests;
