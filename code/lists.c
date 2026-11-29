/*
 * lists.c — implementation of the doubly-linked list functions
 *           for the Dale interpreter.
 *
 * Function bodies moved here from lists.h so that each function
 * is defined exactly once across the compilation unit.
 */

#include "lists.h"

/* place(item, node) — store 'item' in 'node' */
OBJPTR place(item, node)
    OBJPTR item;
    LIST   node;
{
    if (node) node->item = item;
    return item;
}

/* ninsert(node, hear) — append 'node' after 'hear' in the list */
LIST ninsert(node, hear)
    LIST node;
    LIST hear;
{
    if (!node) return NULL;

    node->next = NULL;
    node->prev = hear;

    if (hear) {
        hear->next = node;
    }

    return node;
}

/* ExprToList(expr) — convert a NULL-terminated OBJPTR array into a LIST.
   The dummy head node is only the anchor while the list is built: the
   evaluator walks from the first element and never reads PREV, so the
   head is freed here instead of leaked.  (Found by the 2.A.17 object
   counter: one head per evaluation, one more per nested expression,
   was every statement's fixed leak since 1984.) */
LIST ExprToList(expr)
    OBJPTR *expr;
{
    int i;
    LIST list, lastnode, node, first;

    NewExprList(list);
    lastnode = list;

    for (i = 0; expr[i] != NULL; i++) {
        NewExprList(node);
        place(expr[i], node);
        ninsert(node, lastnode);
        lastnode = node;

        if (ClassSymbol(expr[i]) == dEXPR) {
            place(ExprToList(expr[i]), node);
        }
    }

    first = NEXT(list);
    FreeInstance(list);
    return(first);
}

/* GetValPtr(node) — extract the OBJPTR stored in a LIST node */
OBJPTR GetValPtr(node)
    LIST   node;
{
    return node ? node->item : NULL;
}
