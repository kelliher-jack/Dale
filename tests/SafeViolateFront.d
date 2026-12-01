/* SafeViolateFront.d - safe-mode violation: IN FRONT of the start
   (2.A.18)

   EXPECTED OUTCOME: the interpreter prints a safe-memory diagnostic
   naming the operation, the offending address and the nearest live
   object, then halts with exit status 1.  This file is not a suite -
   a halted file cannot continue, so the violation stands alone.

       cd code && ./dale ../tests/SafeViolateFront.d
       echo $?    # 1, with the diagnostic above
*/

#include "basedefs.d"

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        var buf object; a integer; b integer.
        sys memsafe: 1;
        buf <- bytes new: 8;
        a <- buf address;
        /*  the payload starts 48 bytes into the allocation (40-byte
            memory header + 8-byte class pointer on a 64-bit host),
            so payload-49 is one byte in front of the malloc block  */
        b <- a - 49;
        "about to poke one byte IN FRONT OF the buffer's allocation" lprint;
        sys poke: b byte: 65;
        "SHOULD NOT REACH HERE" lprint;
      $)

endclass.

(Main new) run;
