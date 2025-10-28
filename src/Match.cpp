#include "Match.hpp"

Match::Match() {}
Match::Match(Club *c1, Club *c2) : club1(c1), club2(c2) {}
Club *Match::getClub1() { return club1; }
Club *Match::getClub2() { return club2; }
void Match::updateScores(int s1, int s2)
{
    score1 = s1;
    score2 = s2;
}
