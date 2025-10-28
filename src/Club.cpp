#include "club.hpp"

Club::Club() {}
Club::Club(string cName) : name(cName) {}
string Club::getName() { return name; }
void Club::addPlayer(Player *player) { squad.push_back(player); }

// Modified updateClubStats to pass the *new* match count to player rating
void Club::updateClubStats(int scored, int conceded, int clubMatchesPlayed)
{
    // Note: clubMatchesPlayed is the *new* count (e.g., 1 for the first match)
    goalsFor += scored;
    goalsAgainst += conceded;
    goalDifference += scored - conceded;

    if (scored > conceded)
    {
        wins++;
        points += 3;
    }
    else if (scored == conceded)
    {
        draws++;
        points++;
    }
    else
    {
        losses++;
    }

    for (Player *p : squad)
    {
        double rating = randomRating(gen);
        p->updateRating(rating, clubMatchesPlayed); // Use the passed match count
    }
}
