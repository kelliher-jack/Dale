/* SafeModeTest.d - the safe/dangerous memory mode (manual 2.A.18)

   Dangerous is the default: raw peek:/poke: and the array/byte
   indices run unchecked, exactly like C.  sys memsafe: flips the
   mode at run time; sys memsafe queries it.  Every access in this
   file is LEGAL, so the file passes normally in either mode.  The
   violation cases are the SafeViolate*.d files - a halted file
   cannot continue, so they stand alone and EXPECT the diagnostic
   plus a nonzero exit.

       cd code && ./dale ../tests/SafeModeTest.d
*/

#include "basedefs.d"

class safetest
  superclass: object

  instance methods:
   external

    modeQuery
      ($
        "Test 1 - dangerous is the default (0): " print;
        (sys memsafe) == 0 print;
        " " lprint;
        sys memsafe: 1;
        "Test 2 - flipped to safe (1): " print;
        (sys memsafe) == 1 print;
        " " lprint;
      $)

    legalSafe
      ($
        var buf object; a integer; b integer.
        sys memsafe: 1;
        buf <- bytes new: 8;
        buf byteAt: 0 put: 65;
        buf byteAt: 1 put: 66;
        "Test 3 - safe index read passes: " print;
        (buf byteAt: 0) == 65 print;
        " " lprint;
        a <- buf address;
        "Test 4 - safe peek at the payload start passes: " print;
        (sys peek: a) == 65 print;
        " " lprint;
        b <- a + 1;
        "Test 5 - safe peek one byte in passes: " print;
        (sys peek: b) == 66 print;
        " " lprint;
        sys poke: b byte: 99;
        "Test 6 - safe poke writes through: " print;
        (buf byteAt: 1) == 99 print;
        " " lprint;
        b <- a + 7;
        sys poke: b byte: 55;
        "Test 7 - last payload byte writable: " print;
        (buf byteAt: 7) == 55 print;
        " " lprint;
        "Test 8 - poke answers the byte written: " print;
        (sys poke: b byte: 55) == 55 print;
        " " lprint;
      $)

    crossObject
      ($
        var i integer; ai integer; x integer.
        sys memsafe: 1;
        i <- 200;
        ai <- i address;
        x <- sys peek: ai;
        /*  containment, not intent: the address belongs to a live
            integer, not a buffer, and safe mode lets it through -
            it proves the target is inside SOME live Dale object,
            never which object was meant.  The value read is the low
            byte of 200 on this little-endian host.               */
        "Test 9 - cross-object read passes (low byte of 200): " print;
        x == 200 print;
        " " lprint;
      $)

    dangerousUnchecked
      ($
        var buf object; a integer; b integer; y integer.
        sys memsafe: 0;
        buf <- bytes new: 8;
        buf byteAt: 0 put: 77;
        a <- buf address;
        b <- a + 8;
        /*  one byte past the end: unchecked in dangerous mode, and
            the read lands in the same heap chunk, so it does not
            fault - the value is garbage and is discarded.          */
        y <- sys peek: b;
        /*  index 12 is four past the end: unchecked too.           */
        y <- buf byteAt: 12;
        "Test 10 - dangerous mode skips checks (still running): " print;
        (buf byteAt: 0) == 77 print;
        " " lprint;
        sys memsafe: 1;
        "Test 11 - flipped back to safe (1): " print;
        (sys memsafe) == 1 print;
        " " lprint;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        "=====================================" print;
        "DALE Safe/Dangerous Memory Mode Tests" lprint;
        "=====================================" lprint;
        (safetest new) modeQuery;
        (safetest new) legalSafe;
        (safetest new) crossObject;
        (safetest new) dangerousUnchecked;
        "All 11 safe-mode tests completed" lprint;
      $)

endclass.

(Main new) run;
