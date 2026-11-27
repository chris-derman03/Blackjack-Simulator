### Considerations:
 - Negligible modulo bias due to the basic RNG used in this C implementation.
 - Metric is "winrate." This has nothing to do with betting strategies, different payouts, or actual Expected Return. Nonetheless, it is still useful metric despite being more basic.
 - An attempt was made to not cut corners in simulating the true action of the game in a real casino.
    -  Early exits, specific sequences of events, etc. that otherwise would be bloat code. (i.e., all players bust or get natural blackjack, or some total player combination of both should skip dealer turn)
    -  Using one "shoe" of decks instead of just random independent generation from a deck for each round. (This shoe persists over many rounds)
    -  Tuning parameters such as penetration rate (cut card location), number of decks, "house rules for dealer play," etc.
    -  Simulating said "Cut Card" that indicates the need for a reshuffle on the next round.
    -  What happens when the cut card discovery round runs out of cards? Beyond negligible chance of this happening given the initial conditions used in the program, but Casinos will have a reshuffle protocol that should be replicated.
 - Major game mechanics (Split / Double-Down / Surrender) are not yet implemented. TODO

### Simulation:

![Simulation Results](<Hit-Stand Policies 1 MegaTrials.png>)

#### Policies
- **The Book:** https://www.blackjackapprenticeship.com/wp-content/uploads/2024/09/H17-Basic-Strategy.pdf
- **Jotaro:** Stand users attract other Stand users.
- **Shohei Ohtani:** A pretty good hitter I would say.
- **Randolph**
