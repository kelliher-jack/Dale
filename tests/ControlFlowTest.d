/* ControlFlowTest.d - in-place ++/-- and control flow tests: ifTrue: ifFalse: whileTrue: whileFalse: */

class integer
  superclass: object
  instance variables:
    aNumber _integer.

  instance methods:
    external

    + $ anInteger
      primitive call 0

    - $ anInteger
      primitive call 1

    * $ anInteger
      primitive call 2

    / $ anInteger
      primitive call 3

    % $ anInteger
      primitive call 4

    == $ anInteger
      primitive call 5

    != $ anInteger
      primitive call 6

    < $ anInteger
      primitive call 7

    <= $ anInteger
      primitive call 8

    > $ anInteger
      primitive call 9

    >= $ anInteger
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

class boolean
  superclass: object
  instance variables:
    aBoolean _boolean.

  instance methods:
    external

    print
      primitive call 15

endclass.

class string
  superclass: object

  instance methods:
    external

    lprint
      primitive call 16

endclass.

class object

  class methods:
    new
      primitive call 20

  instance methods:
    external

    print
      primitive call 17

endclass.

class _block
  superclass: object
  instance methods:
endclass.

class _address
  instance methods:

    _asign $ aValue
      primitive call 18

endclass.

class sys
  superclass: object
  class methods:

    dump
      primitive call 19

  instance methods:
endclass.

class ControlFlowTest
  superclass: object

  instance methods:
   external

    testIncrement
      ($
        var i integer.
        i <- 5;
        i ++;
        "Test 1 - Increment in place (i <- 5; i ++ gives 6): " print;
        i lprint;
      $)

    testDecrement
      ($
        var i integer.
        i <- 10;
        i --;
        "Test 2 - Decrement in place (i <- 10; i -- gives 9): " print;
        i lprint;
      $)

    testIncrementChain
      ($
        var i integer.
        i <- 5;
        i ++;
        i ++;
        i --;
        "Test 3 - Chained ++ and -- (5 +1 +1 -1 gives 6): " print;
        i lprint;
      $)

    testIfTrueTrue
      ($
        "Test 4 - ifTrue: with true condition: " print;
        (5 < 10) ifTrue:
          ($
            "condition was true" lprint;
          $);
      $)

    testIfTrueFalse
      ($
        "Test 5 - ifTrue: with false condition: " print;
        (5 > 10) ifTrue:
          ($
            "ERROR - block should not run" lprint;
          $);
        "block skipped as expected" lprint;
      $)

    testIfFalseFalse
      ($
        "Test 6 - ifFalse: with false condition: " print;
        (5 > 10) ifFalse:
          ($
            "condition was false" lprint;
          $);
      $)

    testIfFalseTrue
      ($
        "Test 7 - ifFalse: with true condition: " print;
        (5 < 10) ifFalse:
          ($
            "ERROR - block should not run" lprint;
          $);
        "block skipped as expected" lprint;
      $)

    testWhileTrue
      ($
        var i integer; sum integer.
        i <- 1;
        sum <- 0;
        ($ i < 6; $) whileTrue:
          ($
            sum <- sum + i;
            i ++;
          $);
        "Test 8 - whileTrue: sum of 1..5 = " print;
        sum lprint;
      $)

    testWhileFalse
      ($
        var i integer.
        i <- 10;
        ($ i > 15; $) whileFalse:
          ($
            i ++;
          $);
        "Test 9 - whileFalse: i runs 10 up to 16 = " print;
        i lprint;
      $)

    testIfTrueVariable
      ($
        var flag boolean.
        flag <- (3 < 5);
        "Test 10 - ifTrue: on a boolean variable: " print;
        flag ifTrue:
          ($
            "flag was true" lprint;
          $);
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    runTests
      ($
        "=====================================" print;
        "DALE Control Flow Test Suite" lprint;
        "=====================================" lprint;

        (ControlFlowTest new) testIncrement;
        (ControlFlowTest new) testDecrement;
        (ControlFlowTest new) testIncrementChain;
        (ControlFlowTest new) testIfTrueTrue;
        (ControlFlowTest new) testIfTrueFalse;
        (ControlFlowTest new) testIfFalseFalse;
        (ControlFlowTest new) testIfFalseTrue;
        (ControlFlowTest new) testWhileTrue;
        (ControlFlowTest new) testWhileFalse;
        (ControlFlowTest new) testIfTrueVariable;

        "=====================================" print;
        "All control flow tests completed!" lprint;
        "=====================================" lprint;
      $)

endclass.

Main new runTests;
