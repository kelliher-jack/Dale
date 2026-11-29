/* CommentTest.d - regression test for multi-line comments (manual 2.A.10).
   This header comment deliberately spans several lines, and the closing
   marker sits alone at the start of the final line below - the exact
   case that used to swallow the rest of the file, because the closing
   marker arrived via a mid-comment line refill.
*/
#include "basedefs.d"

class CommentTest
  superclass: object

  instance methods:
   external

    run
      ($
        var i integer.
        "Test 1 - leading multi-line comment survived parse: " print;
        "yes" lprint;
        /* This comment sits between statements and spans two lines,
           with the closing marker mid-line after some text. */
        "Test 2 - comment between statements: " print;
        "ok" lprint;
        /* An include directive inside a comment is comment text:
        #include "no_such_file.d"
        and must never be opened as a file. */
        "Test 3 - include directive inside comment ignored: " print;
        "ok" lprint;
        /* single-line comment still works */
        "Test 4 - single-line comment: " print;
        "ok" lprint;
        i <- 2;
        /* comment inside a block, spanning lines,
           with real code on both sides of it */
        i <- i * 3;
        "Test 5 - code after in-block comment (2 * 3) = " print;
        i lprint;
        "All comment tests completed" lprint;
      $)

endclass.

(CommentTest new) run;

/* trailing multi-line comment after the last statement,
   spanning lines, harmlessly consumed at end of file
*/
