/* InstanceDeathTest.d - instance death releases instance-variable
   slots (manual 2.A.3, Step 4)

   An instance's ivar slots own their values (assign and the ++/--
   write-back take a reference), so when the instance's last owner
   releases it, memrelease() walks the payload slots and releases
   each one - the same rule a dying array has carried since 2.A.18.
   These tests prove it with sys liveobjects (primitive 36) deltas,
   using MemoryTest's arithmetic: one capture pair per test, the
   before-capture's integer stays alive in the capture variable and
   appears in the after-capture (a constant +1), and everything the
   construct under test created is released by the after-capture
   unless the test says it survives.  Prints sit OUTSIDE every
   capture window (before the opening capture or after the closing
   one) so a window measures only its construct.

   holder is the two-ivar class from InstanceTest (tally _integer,
   bag _object).  Every value stored into a slot is a computed
   product (6 * 7 and the like), never a literal constant: literals
   are permanent parser objects that memrelease turns away, so only
   computed integers prove the slot's ownership actually frees
   something.

   Scope note (learned writing this suite, and the reason the death
   constructs live in CALLEE methods, not in nested blocks): a block
   is not a scope boundary for its locals.  A method's activation
   frame owns the local variables of every block in it, and is
   released only when the METHOD returns - so an instance held in a
   nested block's local outlives the block's closing delimiter.  The
   construct helpers below (loadAndDrop, doomedHelper, chainHelper)
   are callees: their frames close at their return, which is where
   the instance dies and the slot walk must fire.  Rebinding a
   variable (tests 2 and 5) releases at the rebind itself, wherever
   the variable lives.

       Test 1  callee death: instance + integer ivar + array ivar all released (delta 1)
       Test 2  rebinding an ivar releases the old value (delta 3, grab = 101)
       Test 3  one instance's death leaves another's ivars intact (delta 3, grab = 25)
       Test 4  ivar holding an instance: callee death releases the chain (delta 1)
       Test 5  two owners: the release fires once, at the last owner (delta 3, grab = 100)

       cd code && ./dale ../tests/InstanceDeathTest.d
*/

#include "basedefs.d"

class holder
  superclass: object
  instance variables:
    tally _integer; bag _object.

  instance methods:
   external

    setTally: $ aValue
      { tally <- aValue; }

    setBag: $ aValue
      { bag <- aValue; }

    grab
      { tally; }

    bagged
      { bag; }

endclass.

class deathcheck
  superclass: object

  instance methods:
   external

    /* construct helpers: each builds its instances in a LOCAL of its
       own frame, so they die when the helper returns */

    loadAndDrop
      {
        var c object.
        c <- holder new;
        c setTally: (6 * 7);
        c setBag: (array new: 3);
        0;
      }

    doomedHelper
      {
        var doomed object.
        doomed <- holder new;
        doomed setTally: (6 * 7);
        0;
      }

    chainHelper
      {
        var outer object.
        outer <- holder new;
        outer setBag: (holder new);
        (outer bagged) setTally: (6 * 7);
        0;
      }

    test1
      {
        var a integer; b integer.
        "Test 1 - callee death releases instance, integer ivar and array ivar (delta 1): " print;
        a <- sys liveobjects;
        (deathcheck new) loadAndDrop;
        0;
        b <- sys liveobjects;
        /*  delta 1: the capture integer only - the helper's frame
            close released its local (the instance), and the dying
            instance's walk released the 42 product in its tally slot
            and the array in its bag slot.                          */
        (b - a) == 1 print;
        " " lprint;
        0;
      }

    test2
      {
        var a integer; b integer; c object.
        "Test 2 - rebinding an ivar releases the old value (delta 3): " print;
        a <- sys liveobjects;
        c <- holder new;
        c setTally: (6 * 7);
        c setTally: (100 + 1);
        0;
        b <- sys liveobjects;
        /*  delta 3: capture + instance + the 101 now in the slot; the
            42 product was released when setTally: rebound the slot.  */
        (b - a) == 3 print;
        " " lprint;
        "  grab = 101: " print;
        (c grab) == 101 print;
        " " lprint;
        0;
      }

    test3
      {
        var a integer; b integer; keep object.
        "Test 3 - one instance's death leaves another's ivars intact (delta 3): " print;
        a <- sys liveobjects;
        (deathcheck new) doomedHelper;
        keep <- holder new;
        keep setTally: (5 * 5);
        0;
        b <- sys liveobjects;
        /*  delta 3: capture + the surviving instance + its 25; the
            doomed instance and its 42 died with the helper's frame,
            and releasing them touched nothing else.                 */
        (b - a) == 3 print;
        " " lprint;
        "  keep grab = 25: " print;
        (keep grab) == 25 print;
        " " lprint;
        0;
      }

    test4
      {
        var a integer; b integer.
        "Test 4 - ivar holding an instance: callee death releases the chain (delta 1): " print;
        a <- sys liveobjects;
        (deathcheck new) chainHelper;
        0;
        b <- sys liveobjects;
        /*  delta 1: the outer instance, the inner instance in its bag
            slot and the inner's 42 all released through the chain -
            the dying outer's walk released the inner, whose own walk
            released its tally.                                      */
        (b - a) == 1 print;
        " " lprint;
        0;
      }

    test5
      {
        var a integer; b integer; p object; q object.
        "Test 5 - two owners: release fires once, at the last owner (delta 3): " print;
        a <- sys liveobjects;
        p <- holder new;
        p setTally: (6 * 7);
        q <- p;
        p <- holder new;
        p setTally: (10 * 10);
        q <- p;
        0;
        b <- sys liveobjects;
        /*  delta 3: capture + the surviving instance + its 100.  The
            first instance had two owners (p and q); dropping p left
            it alive, and only the second rebind of q - its last owner
            - killed it and its 42 with it.                          */
        (b - a) == 3 print;
        " " lprint;
        "  q grab = 100: " print;
        (q grab) == 100 print;
        " " lprint;
        0;
      }

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      {
        "=====================================" print;
        "DALE Instance Death Tests" lprint;
        "=====================================" lprint;
        (deathcheck new) test1;
        (deathcheck new) test2;
        (deathcheck new) test3;
        (deathcheck new) test4;
        (deathcheck new) test5;
        "All 5 instance-death tests completed" lprint;
        (deathcheck new) loadAndDrop;
        0;
      }

endclass.

(Main new) run;
