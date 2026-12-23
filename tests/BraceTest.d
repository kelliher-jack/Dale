/* BraceTest.d - { } block delimiters aliasing ($ $) (manual 2.A.19)

   A block opens with ($ or { and closes with $) or }.  The two
   forms are token-level aliases: either closer ends a block begun
   with either opener, and the forms nest and mix freely.  The
   preprocessor blank-pads { and } exactly as it pads ( ) ; (dip1 in
   dale.c), so brace code may also be written tight: r<-{7;};

   The first statement below parses BEFORE any method exists - the
   include follows it.  That is the state that walked blockvar()
   with a NULL currentmsg and segfaulted the interpreter before
   2.A.19 (any top-level expression before the first method did).
   The top level parses and evaluates one statement at a time, so
   it also RUNS before basedefs.d has been parsed: the "primary
   message + not found" line it prints is expected, because + is
   not declared until the include below.

       cd code && ./dale ../tests/BraceTest.d
*/

40 + 2;

#include "basedefs.d"

class bracetest
  superclass: object

  instance methods:
   external

    simpleBlocks
      ($
        var r object.
        r <- { 40 + 2; };
        "Test 1 - brace block answers its last value (42): " print;
        (r == 42) print;
        " " lprint;
        r <- ($ 40 + 2; $);
        "Test 2 - dollar block form unchanged (42): " print;
        (r == 42) print;
        " " lprint;
        r<-{7;};
        "Test 3 - tight brace code after dip1 padding (7): " print;
        (r == 7) print;
        " " lprint;
        r <- { var t object. t <- 9; t; };
        "Test 4 - var declaration inside braces (9): " print;
        (r == 9) print;
        " " lprint;
      $)

    nestedBlocks
      {
        var r object; i object.
        r <- { 1; { 2; }; 3; };
        "Test 5 - nested braces, value is the last (3): " print;
        (r == 3) print;
        " " lprint;
        r <- { ($ 5; $); 6; };
        "Test 6 - dollar block nested inside braces (6): " print;
        (r == 6) print;
        " " lprint;
        r <- ($ { 7; }; 8; $);
        "Test 7 - braces nested inside dollar block (8): " print;
        (r == 8) print;
        " " lprint;
        r <- ($ 11; };
        "Test 8 - either closer ends either block (11): " print;
        (r == 11) print;
        " " lprint;
        i <- 0;
        { i < 3; } whileTrue: { i <- i + 1; };
        "Test 9 - whileTrue: with brace blocks (3): " print;
        (i == 3) print;
        " " lprint;
        i <- 0;
        ($ i < 2; $) whileTrue: ($ i <- i + 1; $);
        "Test 10 - whileTrue: dollar form unchanged (2): " print;
        (i == 2) print;
        " " lprint;
        r <- 0;
        (3 < 7) ifTrue: { r <- 5; };
        "Test 11 - ifTrue: with brace body (5): " print;
        (r == 5) print;
        " " lprint;
      }

    blockArguments
      ($
        var arr object.
        arr <- array new: 2;
        arr at: { 1; } put: 77;
        "Test 12 - brace block as at:put: argument (77): " print;
        ((arr at: 1) == 77) print;
        " " lprint;
        arr at:{0;}put: 9;
        "Test 13 - brace argument written tight (9): " print;
        ((arr at: 0) == 9) print;
        " " lprint;
      $)

    answerFortyTwo
      {
        42;
      }

    answerSeven
      ($
        7;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      {
        "=====================================" print;
        "DALE Brace Block Tests" lprint;
        "=====================================" lprint;
        (bracetest new) simpleBlocks;
        (bracetest new) nestedBlocks;
        (bracetest new) blockArguments;
        "Test 14 - method with a brace body answers 42: " print;
        ((bracetest new) answerFortyTwo) == 42 print;
        " " lprint;
        "Test 15 - method with a dollar body answers 7: " print;
        ((bracetest new) answerSeven) == 7 print;
        " " lprint;
        "All 15 brace tests completed" lprint;
      }

endclass.

(Main new) run;
