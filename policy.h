#ifndef POLICY_H
#define POLICY_H

    #include <stdbool.h>

    typedef enum {
        HIT, STAND
    } PlayerAction;

    typedef enum {
        BOOK, SHOHEI_OHTANI, JOTARO_JOESTAR, RANDOLPH
    } Policy;

    extern const char *POLICY_NAMES[];

    PlayerAction generateAction(int visibleRank, int handValue, bool isSoft, Policy policy);

#endif