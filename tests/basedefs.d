/* basedefs.d - the base classes of the Dale system, for #include into test programs */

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

    & $ anInteger
      primitive call 22

    | $ anInteger
      primitive call 23

    ^ $ anInteger
      primitive call 24

    << $ anInteger
      primitive call 25

    >> $ anInteger
      primitive call 26

    bitnot
      primitive call 27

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

    == $ aBoolean
      primitive call 5

    != $ aBoolean
      primitive call 6

endclass.

class string
  superclass: object

  instance methods:
    external

    lprint
      primitive call 16

endclass.

/* array - a fixed-size array of object slots, created at run time
   (manual 2.A.18).  One live object no matter how many slots; every
   slot starts nil; a slot owns its element. */
class array
  superclass: object

  class methods:

    new: $ anInteger
      primitive call 37

  instance methods:
    external

    at: $ anInteger
      primitive call 38

    at: $ anInteger put: $ aValue
      primitive call 39

    count
      primitive call 43

endclass.

/* bytes - a fixed-size buffer of raw bytes, created at run time
   (manual 2.A.18).  One live object, zeroed at birth. */
class bytes
  superclass: object

  class methods:

    new: $ anInteger
      primitive call 40

  instance methods:
    external

    byteAt: $ anInteger
      primitive call 41

    byteAt: $ anInteger put: $ aByte
      primitive call 42

    count
      primitive call 43

endclass.

class object

  class methods:
    new
      primitive call 20

  instance methods:
    external

    print
      primitive call 17

    /* full allocation size in bytes, header and payload (2.A.18) */
    sizeof
      primitive call 44

    /* machine address of the payload, as an integer (2.A.18) */
    address
      primitive call 45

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

    dumpend
      primitive call 21

    charbits
      primitive call 28

    shortbits
      primitive call 29

    intbits
      primitive call 30

    longbits
      primitive call 31

    longestbits
      primitive call 32

    addrbits
      primitive call 33

    floatbits
      primitive call 34

    doublebits
      primitive call 35

    /* number of Dale objects alive right now, including the
       integer this message returns (manual 2.A.17) */
    liveobjects
      primitive call 36

    /* the raw byte at a machine address (2.A.18) */
    peek: $ anAddress
      primitive call 46

    /* write aByte's low 8 bits at a machine address (2.A.18) */
    poke: $ anAddress byte: $ aByte
      primitive call 47

    /* current memory mode: 1 safe, 0 dangerous (2.A.18) */
    memsafe
      primitive call 48

    /* flip the memory mode: nonzero safe, zero dangerous (2.A.18) */
    memsafe: $ anInteger
      primitive call 49

  instance methods:
endclass.
