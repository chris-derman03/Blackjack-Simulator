// TODO
//      - Implement betting, split/double-down/surrender
//      - Implement 3:2 Payout
//      - un-Hard code player policy setting

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>
#include "policy.h"

// Game settings
#define N_DECKS 6
#define N_PLAYERS 7
#define HIT_ON_SOFT_17 true
#define DEALER_LIMIT 17

#define N_RANKS 13
#define N_CARDS (52 * N_DECKS)
#define CUT_CARD (N_CARDS * 3 / 4)
#define BLACKJACK 21

typedef struct {
    int sum, aceCount, visible;
    Policy policy;
    bool naturalBlackJack;
    int wins, pushes;
} Player;

// Sequential walkthrough of shuffled shoe. Reshuffle earlier discarded portion if size exceeded
int drawCard(int *shoe, int *cardsDealt, int n, bool *reshuffle);

// Simulate n blackjack rounds
//    - Same shuffle accross rounds, reshuffle before next when CUT_CARD found
void simulateGames(int rounds, Player *players, Player *dealer);

// Given some rank integer (0-12), update player struct appropriately
void giveCardTo(Player *p, int rank);

// Blackjack score given hand
int handValueOf(Player *p);

// Fisher-Yates O(N) modified to shuffle the first n elements
void shuffle(int *shoe, int n);

// Is an ace is being used as an 11
bool isSoft(Player *p);

int main(void)
{
    srand((unsigned)time(NULL));

    // Players and dealer hand data
    Player players[N_PLAYERS] = {0};
    Player dealer = {0};

    // SET PLAYER STRATEGIES
    players[0].policy = players[1].policy = players[2].policy = players[5].policy = BOOK;
    players[3].policy = JOTARO_JOESTAR;
    players[4].policy = SHOHEI_OHTANI;
    players[6].policy = RANDOLPH;

    int N = 1000000;
    simulateGames(N, players, &dealer);

    // Formatted Output
    printf("\n%d Simulated BlackJack Rounds.\n\n", N);
    printf("%-10s %-20s %8s %8s %8s %24s\n",
       "Player", "Policy", "Win", "Push", "Loss", "95% CI (Win)");
    printf("-----------------------------------------------------------------------------------\n");
    for (int i = 0; i < N_PLAYERS; i++) {
        double pHat = (double)players[i].wins / N;
        double margin = 1.96 * sqrt(pHat * (1 - pHat) / N);

        printf("Player %-3d %-20s %7.2f%% %7.2f%% %7.2f%%   [%8.4f%%, %8.4f%%]\n",
            i + 1,
            POLICY_NAMES[players[i].policy],
            100.0 * pHat,
            100.0 * players[i].pushes / N,
            100.0 * (N - players[i].wins - players[i].pushes) / N,
            100.0 * (pHat - margin),
            100.0 * (pHat + margin));
    }

    return 0;
}

//----------------------------------------------------------------------------------------

void simulateGames(int rounds, Player *players, Player *dealer)
{
    int rank, cardsDealt = 0;
    bool reshuffle = false; // True = We had to reshuffle last-round cards mid-round

    // Bank of cards
    int shoe[N_CARDS];
    for (int i = 0; i < N_CARDS; i++)
        shoe[i] = i % N_RANKS;
    shuffle(shoe, N_CARDS);

    // Round loop
    for (int round = 0; round < rounds; round++) {

        // Reset player/dealer hands
        for (int i = 0; i < N_PLAYERS; i++)
            players[i].sum = players[i].aceCount = players[i].naturalBlackJack = 0;
        dealer->sum = dealer->aceCount = dealer->visible = 0;

        // Reshuffle if we hit the cut card last round
        if (cardsDealt >= CUT_CARD || reshuffle) {
            shuffle(shoe, N_CARDS);
            cardsDealt = 0;
            reshuffle = false;
        }

        int roundStart = cardsDealt;

        // Round 1 card distribution
        for (int i = 0; i < N_PLAYERS; i++) {
            rank = drawCard(shoe, &cardsDealt, roundStart, &reshuffle);
            giveCardTo(&players[i], rank);
        }
        rank = drawCard(shoe, &cardsDealt, roundStart, &reshuffle);
        giveCardTo(dealer, rank);
        dealer->visible = rank;

        // Round 2 card distribution
        for (int i = 0; i < N_PLAYERS; i++) {
            rank = drawCard(shoe, &cardsDealt, roundStart, &reshuffle);
            giveCardTo(&players[i], rank);
        }
        rank = drawCard(shoe, &cardsDealt, roundStart, &reshuffle);
        giveCardTo(dealer, rank); // Dealer's face-down card

        // Dealer Natural Blackjack
        if (handValueOf(dealer) == BLACKJACK) {
            for (int i = 0; i < N_PLAYERS; i++)
                if (handValueOf(&players[i]) == BLACKJACK)
                    players[i].pushes++;
            continue;
        }

        // Player Draws
        int numNaturalBlackjack = 0, numBust = 0;
        for (int i = 0; i < N_PLAYERS; i++) {
            // Natural blackjack
            if (handValueOf(&players[i]) == BLACKJACK) {
                players[i].naturalBlackJack = true;
                numNaturalBlackjack++;
                continue;
            }
            while (handValueOf(&players[i]) < BLACKJACK) {
                // Decision and action
                PlayerAction action = generateAction(dealer->visible, handValueOf(&players[i]), isSoft(&players[i]), players[i].policy);
                if (action == STAND)
                    break;
                else if (action == HIT) {
                    rank = drawCard(shoe, &cardsDealt, roundStart, &reshuffle);
                    giveCardTo(&players[i], rank);
                }

                // Bust
                if (handValueOf(&players[i]) > BLACKJACK) {
                    numBust++;
                    break;
                }
            }
        }

        // Skip dealer draw if everyone busts or has a natural blackjack
        if (numNaturalBlackjack + numBust == N_PLAYERS) {
            for (int i = 0; i < N_PLAYERS; i++)
                if (players[i].naturalBlackJack)
                    players[i].wins++;
            continue;
        }

        // Dealer Draw
        while (handValueOf(dealer) < BLACKJACK) {
            // < 17 or hit on soft 17
            if ((handValueOf(dealer) < DEALER_LIMIT) || (HIT_ON_SOFT_17 && isSoft(dealer) && handValueOf(dealer) == DEALER_LIMIT)) {
                rank = drawCard(shoe, &cardsDealt, roundStart, &reshuffle);
                giveCardTo(dealer, rank);
            }
            else break;
        }

        // Evaluation Stage
        int dealerValue = handValueOf(dealer);

        for (int i = 0; i < N_PLAYERS; i++) {
            int playerValue = handValueOf(&players[i]);

            // Player Bust
            if (playerValue > BLACKJACK) 
                continue;
            
            // Player Wins
            if (players[i].naturalBlackJack) {
                players[i].wins++; 
                // 3:2 Payout
            } else if (dealerValue > BLACKJACK || dealerValue < playerValue)
                players[i].wins++;

            // Push
            else if (dealerValue == playerValue)
                players[i].pushes++;
        }
    }
}

int drawCard(int *shoe, int *cardsDealt, int currRoundStart, bool *reshuffle)
{
    // The emergency reshuffle runs out of cards.
    if (*reshuffle && *cardsDealt >= currRoundStart) {
        fprintf(stderr, "Recycled cards exhausted. Round could not be completed.\n");
        exit(EXIT_FAILURE);
    }

    // We need to emergy reshuffle cards from previous rounds.
    if (*cardsDealt >= N_CARDS) {
        if (currRoundStart <= 0) {
            fprintf(stderr, "No discarded cards available for emergy reshuffle.\n");
            exit(EXIT_FAILURE);
        }

        shuffle(shoe, currRoundStart);
        *cardsDealt = 0;
        *reshuffle = true;
    }

    return shoe[(*cardsDealt)++];
}

void giveCardTo(Player *p, int rank)
{
    if (rank == 12)
        p->aceCount++;
    else
        p->sum += (rank + 2 > 10) ? 10 : (rank + 2);
}

int handValueOf(Player *p)
{
    int value = p->sum + p->aceCount;

    // There was an ace and room for it's value to be upgraded
    if (p->aceCount > 0 && value <= 11)
        value += 10;

    return value;
}

bool isSoft(Player *p)
{   return p->aceCount > 0 && (p->sum + p->aceCount <= 11);  }

void shuffle(int *shoe, int n)
{
    // Walk backwards
    for (int i = n - 1; i > 0; i--) {
        // Pick a random index in the remaning section to swap
        int j = rand() % (i + 1);

        int temp = shoe[i];
        shoe[i] = shoe[j];
        shoe[j] = temp;
    }
}