#pragma once
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
using namespace std;

// assuming global vectors exist:
extern vector<Club> clubs;
extern vector<Player> players;
extern vector<League> leagues;

void SaveData(const string &filename)
{
    ofstream out(filename);
    if (!out.is_open())
    {
        cerr << "Error: Cannot open file for saving: " << filename << endl;
        return;
    }

    // --- Save Clubs ---
    out << "CLUBS " << clubs.size() << "\n";
    for (auto &c : clubs)
    {
        out << c.name << "|" << c.matchesPlayed << "|" << c.wins << "|" << c.draws << "|" << c.losses
            << "|" << c.goalsFor << "|" << c.goalsAgainst << "|" << c.goalDifference << "|" << c.points << "\n";
    }

    // --- Save Players ---
    out << "PLAYERS " << players.size() << "\n";
    for (auto &p : players)
    {
        int clubIndex = -1;
        if (p.club)
        {
            auto it = find_if(clubs.begin(), clubs.end(),
                              [&](const Club &c) { return &c == p.club; });
            if (it != clubs.end())
                clubIndex = distance(clubs.begin(), it);
        }

        out << p.name << "|" << (int)p.position << "|" << p.avgRating << "|" << clubIndex << "\n";
    }

    // --- Save Leagues ---
    out << "LEAGUES " << leagues.size() << "\n";
    for (auto &l : leagues)
    {
        out << l.name << "|" << l.clubs.size() << "|" << l.matches.size() << "|" << l.allPlayers.size() << "\n";

        // --- Clubs in this league (by index) ---
        for (auto *c : l.clubs)
        {
            int idx = -1;
            for (size_t i = 0; i < clubs.size(); ++i)
                if (&clubs[i] == c)
                {
                    idx = (int)i;
                    break;
                }
            out << idx << ",";
        }
        out << "\n";

        // --- Matches (by club index) ---
        for (auto *m : l.matches)
        {
            int i1 = -1, i2 = -1;
            for (size_t i = 0; i < clubs.size(); ++i)
            {
                if (&clubs[i] == m->club1)
                    i1 = (int)i;
                if (&clubs[i] == m->club2)
                    i2 = (int)i;
            }
            out << i1 << "|" << i2 << "|" << m->score1 << "|" << m->score2 << "\n";
        }

        // --- Players in this league (by index) ---
        for (auto *p : l.allPlayers)
        {
            int idx = -1;
            for (size_t i = 0; i < players.size(); ++i)
                if (&players[i] == p)
                {
                    idx = (int)i;
                    break;
                }
            out << idx << ",";
        }
        out << "\n";
    }

    out.close();
    cout << "✅ Data saved to " << filename << endl;
}

void LoadData(const string &filename)
{
    ifstream in(filename);
    if (!in.is_open())
    {
        cerr << "Error: Cannot open file for loading: " << filename << endl;
        return;
    }

    leagues.clear();
    clubs.clear();
    players.clear();

    string line, tag;
    int count;

    // --- Load Clubs ---
    in >> tag >> count;
    getline(in, line); // skip rest of line
    for (int i = 0; i < count; ++i)
    {
        getline(in, line);
        stringstream ss(line);
        Club c;
        getline(ss, c.name, '|');
        ss >> c.matchesPlayed; ss.ignore();
        ss >> c.wins; ss.ignore();
        ss >> c.draws; ss.ignore();
        ss >> c.losses; ss.ignore();
        ss >> c.goalsFor; ss.ignore();
        ss >> c.goalsAgainst; ss.ignore();
        ss >> c.goalDifference; ss.ignore();
        ss >> c.points;
        clubs.push_back(c);
    }

    // --- Load Players ---
    in >> tag >> count;
    getline(in, line);
    vector<int> playerClubIndex(count, -1);
    for (int i = 0; i < count; ++i)
    {
        getline(in, line);
        stringstream ss(line);
        Player p;
        int pos;
        getline(ss, p.name, '|');
        ss >> pos; ss.ignore();
        p.position = (Position)pos;
        ss >> p.avgRating; ss.ignore();
        ss >> playerClubIndex[i]; // stored club index
        players.push_back(p);
    }

    // Link players to clubs
    for (size_t i = 0; i < players.size(); ++i)
    {
        int idx = playerClubIndex[i];
        if (idx >= 0 && idx < (int)clubs.size())
        {
            players[i].club = &clubs[idx];
            clubs[idx].addPlayer(&players[i]);
        }
        else
            players[i].club = nullptr;
    }

    // --- Load Leagues ---
    in >> tag >> count;
    getline(in, line);
    for (int i = 0; i < count; ++i)
    {
        getline(in, line);
        stringstream ss(line);
        string leagueName;
        int clubCount, matchCount, playerCount;
        getline(ss, leagueName, '|');
        ss >> clubCount; ss.ignore();
        ss >> matchCount; ss.ignore();
        ss >> playerCount;

        League l(leagueName);

        // Clubs in league
        getline(in, line);
        stringstream sc(line);
        string clubIndexStr;
        while (getline(sc, clubIndexStr, ','))
        {
            if (clubIndexStr.empty())
                continue;
            int idx = stoi(clubIndexStr);
            if (idx >= 0 && idx < (int)clubs.size())
                l.addClub(&clubs[idx]);
        }

        // Matches
        for (int m = 0; m < matchCount; ++m)
        {
            getline(in, line);
            stringstream sm(line);
            int i1, i2, s1, s2;
            sm >> i1; sm.ignore();
            sm >> i2; sm.ignore();
            sm >> s1; sm.ignore();
            sm >> s2;
            if (i1 >= 0 && i1 < (int)clubs.size() && i2 >= 0 && i2 < (int)clubs.size())
            {
                Match *mch = new Match(&clubs[i1], &clubs[i2]);
                mch->updateScores(s1, s2);
                l.addMatch(mch);
            }
        }

        // Players in league
        getline(in, line);
        stringstream sp(line);
        string playerIndexStr;
        while (getline(sp, playerIndexStr, ','))
        {
            if (playerIndexStr.empty())
                continue;
            int idx = stoi(playerIndexStr);
            if (idx >= 0 && idx < (int)players.size())
                l.addPlayer(&players[idx]);
        }

        leagues.push_back(l);
    }

    in.close();
    cout << "✅ Data loaded from " << filename << endl;
}
