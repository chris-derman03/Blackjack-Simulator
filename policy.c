#include <stdlib.h>
#include "policy.h"

const char *POLICY_NAMES[] = {
    "BOOK",
    "SHOHEI_OHTANI",
    "JOTARO_JOESTAR",
    "RANDOLPH"
};

PlayerAction generateAction(int visibleRank, int handValue, bool isSoft, Policy policy)
{
    switch (policy) {
        case BOOK:
            if (isSoft) {
                if (handValue <= 17)
                    return HIT;
                if (handValue == 18 && visibleRank >= 7)
                   return HIT;
                return STAND;
            }
            else {
                if (handValue <= 11)
                    return HIT;
                if (handValue == 12 && (visibleRank <= 1 || visibleRank >= 5))
                    return HIT;
                if (handValue <= 16 && visibleRank >= 5)
                    return HIT;
                return STAND;
            }
        case SHOHEI_OHTANI:
            return HIT;
        case JOTARO_JOESTAR:
            return STAND;
        case RANDOLPH:
            return (rand() % 2 == 0) ? HIT : STAND;
        default:
            return STAND;
    }
}