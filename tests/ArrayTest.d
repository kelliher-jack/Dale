/* ArrayTest.d - arrays, byte buffers and sizeof (manual 2.A.18)

   Arrays are fixed-size arrays of object slots (array new: N, at:,
   at:put:, count); byte buffers are fixed-size raw byte arrays
   (bytes new: N, byteAt:, byteAt:put:, count).  sizeof answers the
   full allocation of any object in bytes.

   The memory tests pin exact live-count deltas with the same
   conventions as MemoryTest.d: a lone first capture pair counts +1
   for its own capture integer; paired captures in one method cancel
   it; the sentinel statement 0; before the after-capture removes the
   pending previous-statement value.

   The sizeof pins are for a 64-bit LP64 host, where the memory
   header is 40 bytes (references, permanent flag, allocation size,
   two registry links) and a pointer is 8 - the same convention the
   machineWidth section of fulltest.d uses.  On a 32-bit host the
   header and pointer are smaller and the numbers differ.

       cd code && ./dale ../tests/ArrayTest.d
*/

#include "basedefs.d"

class arraytest
  superclass: object

  instance methods:
   external

    createAndCount
      ($
        var arr object; buf object.
        arr <- array new: 3;
        "Test 1 - array new: 3 has count 3: " print;
        (arr count) == 3 print;
        " " lprint;
        buf <- bytes new: 8;
        "Test 2 - bytes new: 8 has count 8: " print;
        (buf count) == 8 print;
        " " lprint;
        "Test 3 - buffer starts zeroed: " print;
        (buf byteAt: 5) == 0 print;
        " " lprint;
      $)

    readWrite
      ($
        var arr object; buf object.
        arr <- array new: 3;
        arr at: 0 put: 42;
        arr at: 1 put: 7;
        arr at: 2 put: 99;
        "Test 4 - at:put: then at: (42): " print;
        (arr at: 0) == 42 print;
        " " lprint;
        "Test 5 - second slot (7): " print;
        (arr at: 1) == 7 print;
        " " lprint;
        "Test 6 - third slot (99): " print;
        (arr at: 2) == 99 print;
        " " lprint;
        arr at: 1 put: 100;
        "Test 7 - overwrite a slot (100): " print;
        (arr at: 1) == 100 print;
        " " lprint;
        buf <- bytes new: 4;
        buf byteAt: 0 put: 65;
        buf byteAt: 3 put: 255;
        "Test 8 - byteAt:put: then byteAt: (65): " print;
        (buf byteAt: 0) == 65 print;
        " " lprint;
        "Test 9 - last byte (255): " print;
        (buf byteAt: 3) == 255 print;
        " " lprint;
        buf byteAt: 1 put: 321;
        "Test 10 - byte write keeps the low 8 bits (321 -> 65): " print;
        (buf byteAt: 1) == 65 print;
        " " lprint;
      $)

    sizing
      ($
        var arr object; buf object; inst object; s object.
        arr <- array new: 5;
        buf <- bytes new: 10;
        inst <- arraytest new;
        s <- "hi";
        "Test 11 - sizeof a small integer (56): " print;
        (5 sizeof) == 56 print;
        " " lprint;
        "Test 12 - sizeof a boolean (56): " print;
        ((1 == 1) sizeof) == 56 print;
        " " lprint;
        "Test 13 - sizeof an instance with no ivars (48): " print;
        (inst sizeof) == 48 print;
        " " lprint;
        "Test 14 - sizeof an array of 5 (88): " print;
        (arr sizeof) == 88 print;
        " " lprint;
        "Test 15 - sizeof a buffer of 10 (58): " print;
        (buf sizeof) == 58 print;
        " " lprint;
        "Test 16 - sizeof a 2-character string (51): " print;
        (s sizeof) == 51 print;
        " " lprint;
        "Test 17 - address answers a nonzero payload address: " print;
        (arr address) > 0 print;
        " " lprint;
      $)

    livePins
      ($
        var a integer; b integer; arr object; buf object.

        /*  Test 18: an array of any size is ONE live object; its
            slots are not separate objects.  Lone first capture:
            delta = capture integer + the array.                  */
        a <- sys liveobjects;
        arr <- array new: 2;
        0;
        b <- sys liveobjects;
        "Test 18 - one array is ONE live object (delta 2): " print;
        (b - a) == 2 print;
        " " lprint;

        /*  Test 19: a byte buffer is ONE live object.  Paired
            captures, so the delta is the buffer alone.            */
        a <- sys liveobjects;
        buf <- bytes new: 100;
        0;
        b <- sys liveobjects;
        "Test 19 - one buffer is ONE live object (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;

        /*  Test 20: elements stored into slots are retained by the
            array and survive their statements.                    */
        a <- sys liveobjects;
        arr at: 0 put: (40 + 2);
        arr at: 1 put: (1 + 2);
        0;
        b <- sys liveobjects;
        "Test 20 - two stored elements retained (delta 2): " print;
        (b - a) == 2 print;
        " " lprint;

        /*  Test 21: overwriting a slot releases its old occupant -
            the 42 dies and the 10 is stored, a net change of zero.  */
        a <- sys liveobjects;
        arr at: 0 put: (5 + 5);
        0;
        b <- sys liveobjects;
        "Test 21 - overwrite releases the old occupant (delta 0): " print;
        (b - a) == 0 print;
        " " lprint;
      $)

    deathReleases
      ($
        var a integer; b integer; i integer; outer object.

        /*  Test 22: when the array's last owner lets go - here the
            arrayHog activation frame, closing as the call returns -
            the array and every element its slots own die together.  */
        a <- sys liveobjects;
        (arraytest new) arrayHog;
        0;
        b <- sys liveobjects;
        "Test 22 - dying array releases its elements (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;

        /*  Test 23: buffers created and discarded in a loop are all
            freed; the delta is the loop variable's final value.   */
        i <- 0;
        a <- sys liveobjects;
        ($ i < 50; $) whileTrue:
          ($
            i <- i + 1;
            bytes new: 16;
          $);
        0;
        b <- sys liveobjects;
        "Test 23 - 50 discarded buffers all freed (delta 1): " print;
        (b - a) == 1 print;
        " " lprint;

        /*  Test 24: arrays nest - a slot can hold another array.   */
        outer <- array new: 2;
        outer at: 0 put: (array new: 3);
        "Test 24 - nested arrays: inner count is 3: " print;
        ((outer at: 0) count) == 3 print;
        " " lprint;

        /*  Test 25: the cascade reaches through nesting - the outer
            array's death releases the inner array, whose death
            releases the 42.  Paired captures: nothing survives.    */
        a <- sys liveobjects;
        (arraytest new) nestedHog;
        0;
        b <- sys liveobjects;
        "Test 25 - nested array death cascades (delta 0): " print;
        (b - a) == 0 print;
        " " lprint;
      $)

    arrayHog
      ($
        var x object.
        x <- array new: 2;
        x at: 0 put: (40 + 2);
        x at: 1 put: (1 + 2);
        0;
      $)

    nestedHog
      ($
        var x object.
        x <- array new: 1;
        x at: 0 put: (array new: 1);
        (x at: 0) at: 0 put: (6 * 7);
        0;
      $)

endclass.

class Main
  superclass: object

  instance methods:
   external

    run
      ($
        "=====================================" print;
        "DALE Array / Bytes / sizeof Tests" lprint;
        "=====================================" lprint;
        (arraytest new) createAndCount;
        (arraytest new) readWrite;
        (arraytest new) sizing;
        (arraytest new) livePins;
        (arraytest new) deathReleases;
        "All 25 array tests completed" lprint;
      $)

endclass.

(Main new) run;
