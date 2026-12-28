/* InstanceTest.d - instance variables and self binding (manual 2.A.3)

   Written red-first before 2.A.3 landed (all twelve ivar tests
   failed against the pre-feature build); this is now the green
   regression suite for the feature.

   What 2.A.3 added: blockvar() binds self to the receiver (frame
   slot 0) and, behind the currentmsg/currentclass gates, scans the
   defining class's instance variable triples - a hit becomes an
   _instance node carrying the ivar's slot offset, which eval()
   resolves to a _address of the receiver's slot.  Read, <- and
   ++/-- all flow through the existing _address machinery; lookup
   order is locals, parameters, self, instance variables, globals;
   v0 is own-class only (no inherited ivars) and types are not
   enforced.

   Tests 11/12 pin the shadowing order (locals and parameters win
   over instance variables) and 13/14 pin that shadow writes leave
   the ivar untouched.  Test 11 also documents that a parameter is
   not an lval: `tally <- 99` inside withParam: is rejected with
   "illegal assignment must be a lval" - parameters are read-only,
   and the send's binding is what the trailing `tally;` reads.

   A Dale block holds at most 46 statements (sexpression() caps its
   statement list at 46, dale3.c) - which is why the tests live in
   four section methods instead of one run body.  Each section makes
   its own counter instance, so the sections are independent.

   The two DEMO statements after the count print diagnostics on
   purpose and are not counted: an unwritten instance variable reads
   as NULL ("expression evaluated to NULL" through the _address
   deref, like an unwritten array slot), and an instance variable
   referenced from a CLASS method is rejected ("the receiver is a
   class, not an instance").

       cd code && ./dale ../tests/InstanceTest.d
*/

#include "basedefs.d"

class counter
  superclass: object
  instance variables:
    tally _integer; bag _object.

  class methods:

    probeTally
      { tally; }

  instance methods:
   external

    set: $ aValue
      { tally <- aValue; }

    get
      { tally; }

    bagged
      { bag; }

    bump
      { tally ++; }

    growToFour
      { tally <- 0; ($ tally < 4; $) whileTrue: { tally ++; }; }

    setViaIf
      { (1 < 2) ifTrue: { tally <- 9; }; }

    stash
      { bag <- (array new: 2); bag at: 0 put: 7; }

    fetch
      { bag at: 0; }

    storeBoth: $ aValue
      { tally <- aValue; bag <- aValue; }

    yieldsSelf
      { self; }

    setViaSelf: $ aValue
      { self set: aValue; }

    withParam: $ tally
      { tally <- 99; tally; }

    withLocal
      { var tally object. tally <- 77; tally; }

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      {
        "=====================================" print;
        "DALE Instance Variable Tests" lprint;
        "=====================================" lprint;
        (Main new) runBasics;
        (Main new) runObjects;
        (Main new) runSelf;
        (Main new) runShadow;
        "All 14 instance tests completed" lprint;
      }

    runBasics
      {
        var c object; d object.
        c <- (counter new);
        c set: 42;
        "Test 1 - set: then get (42): " print;
        (c get == 42) print;
        " " lprint;
        d <- (counter new);
        d set: 8;
        c set: 5;
        "Test 2 - second instance independent (8): " print;
        (d get == 8) print;
        " " lprint;
        "Test 3 - first instance unaffected (5): " print;
        (c get == 5) print;
        " " lprint;
        c bump;
        "Test 4 - ++ writes back through the ivar (6): " print;
        (c get == 6) print;
        " " lprint;
        c growToFour;
        "Test 5 - ivar as loop condition and body (4): " print;
        (c get == 4) print;
        " " lprint;
        c setViaIf;
        "Test 6 - ivar inside ifTrue: body (9): " print;
        (c get == 9) print;
        " " lprint;
      }

    runObjects
      {
        var c object.
        c <- (counter new);
        c stash;
        "Test 7 - object-typed ivar holds an array (7): " print;
        (c fetch == 7) print;
        " " lprint;
        c storeBoth: 6;
        "Test 8 - integer and object ivars together (6, 6): " print;
        (c get == 6) print;
        (c bagged == 6) print;
        " " lprint;
      }

    runSelf
      {
        var c object.
        c <- (counter new);
        c set: 42;
        "Test 9 - self is the receiver (42): " print;
        ((c yieldsSelf) get == 42) print;
        " " lprint;
        c setViaSelf: 31;
        "Test 10 - self as message receiver (31): " print;
        (c get == 31) print;
        " " lprint;
      }

    runShadow
      {
        var c object.
        c <- (counter new);
        c set: 5;
        "Test 11 - parameter named like the ivar (99): " print;
        (c withParam: 99) == 99 print;
        " " lprint;
        "Test 12 - local named like the ivar (77): " print;
        (c withLocal) == 77 print;
        " " lprint;
        "Test 13 - parameter does not touch the ivar (5): " print;
        (c get == 5) print;
        " " lprint;
        "Test 14 - local does not touch the ivar (5): " print;
        (c get == 5) print;
        " " lprint;
      }

endclass.

(Main new) run;

/* DEMO - unwritten instance variable: reads as NULL.  Not counted. */
(counter new) get;

/* DEMO - instance variable from a class method: rejected.  Not
   counted (probeTally is a CLASS method - its receiver is the class
   counter, which has no instance slots). */
counter probeTally;
