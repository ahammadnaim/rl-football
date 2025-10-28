#pragma once
#include "util.hpp"
#include "League.hpp"
#include "Game.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

bool _isingame = false;
Game game;


enum AppState
{
    MAIN_MENU,
    NEW_LEAGUE_SETUP,
    NEW_LEAGUE_REGISTER,
    LOAD_LEAGUE_SELECT,
    LEAGUE_MENU,
    SHOW_STANDINGS,
    SHOW_HISTORY,
    SHOW_TOP_PLAYERS
};
AppState currentState = MAIN_MENU;

int activeLeagueIndex = -1;
char leagueNameBuffer[68] = "";
int clubCountSpinner = 2;
string tempLeagueName = "";
int tempClubCount = 0;

bool manualRegisterMode = false;
int currentClubRegisterIndex = 0;
char clubNameBuffer[19] = "";
bool clubNameEditMode = false;

// For league list
int loadLeagueScrollIndex = 0;
int loadLeagueActiveIndex = -1;
string leagueListString = ""; // Cache for GuiListView

// For tables
Vector2 standingsScroll = {0, 0};
Vector2 historyScroll = {0, 0};

// For modals
bool showInfoModal = false;
string infoModalTitle = "";
string infoModalMessage = "";

bool showMatchResultModal = false;
Match *lastMatchForModal = nullptr;

void LoadData(const string &filename = "data/Leagues");
void DrawMainMenu();
void DrawNewLeagueSetup();
void DrawNewLeagueRegister();
void DrawLoadLeague();
void DrawLeagueMenu();
void DrawStandings();
void DrawMatchHistory();
void DrawTopPlayers();
void DrawModals();
void SaveData(const string &filename = "data/Leagues");

int countNames(ifstream &pcFile)
{
    int totalNames = 0;
    string temp;
    pcFile.clear(); // Clear any error flags
    pcFile.seekg(0, ios::beg);
    while (getline(pcFile, temp))
    {
        totalNames++;
    }
    pcFile.clear();
    pcFile.seekg(0, ios::beg);
    return totalNames;
}

// --- Fixture/Sorting Logic (Unchanged) ---
void generateFixture(League &league)
{
    for (int j = 0; j < league.clubs.size(); j++)
    {
        for (int k = 0; k < league.clubs.size(); k++)
        {
            if (j != k)
            {
                Match *m = new Match(league.clubs[j], league.clubs[k]);
                league.addMatch(m);
            }
        }
    }
}

bool compareClubs(Club *a, Club *b)
{
    if (a->points != b->points)
        return a->points > b->points;
    if (a->goalDifference != b->goalDifference)
        return a->goalDifference > b->goalDifference;
    if (a->goalsFor != b->goalsFor)
        return a->goalsFor > b->goalsFor;
    return a->name < b->name;
}

// --- Registration Logic (Refactored) ---
// This function adds ONE club during manual registration
string registerManualClub(League &league, string cName, ifstream &pFile)
{
    vector<Position> formation = {GK, DEF, DEF, DEF, DEF, MID, MID, MID, FW, FW, FW};

    if (cName.empty() || cName.size() > 18)
    {
        return "Invalid club name!";
    }

    // Add club
    clubs.emplace_back(cName);
    league.addClub(&clubs.back());

    // Add 11 players from the file
    for (int j = 0; j < 11; j++)
    {
        string pName;
        if (!getline(pFile, pName) || pName.empty())
        {
            // This is a problem, but we'll let it slide for now
            // In a real app, we'd roll back the club creation
            pName = "Player " + to_string(j + 1);
        }
        players.emplace_back(pName, formation[j], &clubs.back());
        league.addPlayer(&players.back());
    }
    return ""; // Success
}

// This function auto-registers all clubs
string registerAutoClubs(League &league, int cNum)
{
    vector<Position> formation = {GK, DEF, DEF, DEF, DEF, MID, MID, MID, FW, FW, FW};

    ifstream cFile("data/Clubs.txt");
    ifstream pFile("data/Players.txt");

    int cNames = countNames(cFile);
    int pNames = countNames(pFile);

    if (!cFile || cNames < cNum)
    {
        cFile.close();
        pFile.close();
        return "Clubs.txt missing or not enough names.";
    }
    if (!pFile || pNames < cNum * 11)
    {
        cFile.close();
        pFile.close();
        return "Players.txt missing or not enough players.";
    }

    for (int i = 0; i < cNum; i++)
    {
        string cName;
        getline(cFile, cName);
        if (cName.empty() || cName.size() > 18)
            cName = "Club " + to_string(i + 1); // Fallback

        clubs.emplace_back(cName);
        league.addClub(&clubs.back());

        for (int j = 0; j < 11; j++)
        {
            string pName;
            getline(pFile, pName);
            if (pName.empty())
                pName = "Player " + to_string(j + 1); // Fallback

            players.emplace_back(pName, formation[j], &clubs.back());
            league.addPlayer(&players.back());
        }
    }

    cFile.close();
    pFile.close();
    return ""; // Success
}

// --- Match Simulation Logic (Refactored) ---
void enterMatchGUI(League &league)
{
    if (league.nextMatchIndex >= league.matches.size())
    {
        infoModalTitle = "Season";
        infoModalMessage = "Season completed. No more matches.";
        showInfoModal = true;
        return;
    }

    game.ResetMatch();
    _isingame = true;
}

void MatchFinish(League &league)
{
    Match *match = league.matches[league.nextMatchIndex];
    league.nextMatchIndex++;
    int s1 = game.scorePlayer;
    int s2 = game.scoreEnemy;

    match->updateScores(s1, s2);

    // Increment matches played *before* updating stats
    // so player rating logic gets the correct count
    match->getClub1()->matchesPlayed++;
    match->getClub2()->matchesPlayed++;

    match->getClub1()->updateClubStats(s1, s2, match->getClub1()->matchesPlayed);
    match->getClub2()->updateClubStats(s2, s1, match->getClub2()->matchesPlayed);

    lastMatchForModal = match;
    showMatchResultModal = true;
}

void completeSeasonGUI(League &league)
{
    if (league.nextMatchIndex >= league.matches.size())
    {
        infoModalTitle = "Season";
        infoModalMessage = "Season already completed.";
        showInfoModal = true;
        return;
    }

    while (league.nextMatchIndex < league.matches.size())
    {
        Match *match = league.matches[league.nextMatchIndex];
        league.nextMatchIndex++;

        int s1 = randomScore(gen);
        int s2 = randomScore(gen);

        match->updateScores(s1, s2);

        match->getClub1()->matchesPlayed++;
        match->getClub2()->matchesPlayed++;

        match->getClub1()->updateClubStats(s1, s2, match->getClub1()->matchesPlayed);
        match->getClub2()->updateClubStats(s2, s1, match->getClub2()->matchesPlayed);
    }

    infoModalTitle = "Season";
    infoModalMessage = "Season completed.";
    showInfoModal = true;
}

// --- Data Retrieval Logic (for GUI) ---
struct TopPlayersData
{
    Player *bestPlayer = nullptr, *bestGK = nullptr, *bestDEF = nullptr, *bestMID = nullptr, *bestFW = nullptr;
};

TopPlayersData getTopPlayers(League &league)
{
    if (league.allPlayers.empty())
        return {};

    TopPlayersData data;
    data.bestPlayer = league.allPlayers[0];
    if (!league.gks.empty())
        data.bestGK = league.gks[0];
    if (!league.defs.empty())
        data.bestDEF = league.defs[0];
    if (!league.mids.empty())
        data.bestMID = league.mids[0];
    if (!league.fws.empty())
        data.bestFW = league.fws[0];

    double maxPlayer = 0.0, maxGK = 0.0, maxDEF = 0.0, maxMID = 0.0, maxFW = 0.0;

    if (data.bestPlayer)
        maxPlayer = data.bestPlayer->getRating();
    if (data.bestGK)
        maxGK = data.bestGK->getRating();
    if (data.bestDEF)
        maxDEF = data.bestDEF->getRating();
    if (data.bestMID)
        maxMID = data.bestMID->getRating();
    if (data.bestFW)
        maxFW = data.bestFW->getRating();

    for (Player *p : league.allPlayers)
    {
        if (p->getRating() > maxPlayer)
        {
            maxPlayer = p->getRating();
            data.bestPlayer = p;
        }

        if (p->getPosition() == GK && p->getRating() > maxGK)
        {
            maxGK = p->getRating();
            data.bestGK = p;
        }
        else if (p->getPosition() == DEF && p->getRating() > maxDEF)
        {
            maxDEF = p->getRating();
            data.bestDEF = p;
        }
        else if (p->getPosition() == MID && p->getRating() > maxMID)
        {
            maxMID = p->getRating();
            data.bestMID = p;
        }
        else if (p->getPosition() == FW && p->getRating() > maxFW)
        {
            maxFW = p->getRating();
            data.bestFW = p;
        }
    }
    return data;
}

// Helper to update the string for GuiListView
void updateLeagueListString()
{
    leagueListString = "";
    if (leagues.empty())
        return;
    for (const auto &l : leagues)
    {
        leagueListString += l.getName() + ";";
    }
    leagueListString.pop_back(); // Remove trailing ';'
}

// ==============================================================================
//
// SECTION 4: GUI DRAWING FUNCTIONS
//
// ==============================================================================

void DrawMainMenu()
{
    float centerX = GetScreenWidth() / 2.0f;
    float startY = GetScreenHeight() / 2.0f - 100;
    float buttonWidth = 200;
    float buttonHeight = 40;
    float spacing = 10;

    DrawText("League Manager", centerX - MeasureText("League Manager", 40) / 2, startY - 60, 40, DARKGRAY);

    if (GuiButton({centerX - buttonWidth / 2, startY, buttonWidth, buttonHeight}, "New League"))
    {
        if (leagues.size() >= 10)
        {
            infoModalTitle = "Error";
            infoModalMessage = "Maximum league limit (10) reached.";
            showInfoModal = true;
        }
        else
        {
            // Reset buffers for new league
            strncpy(leagueNameBuffer, "", 68);
            clubCountSpinner = 2;
            currentState = NEW_LEAGUE_SETUP;
        }
    }

    if (GuiButton({centerX - buttonWidth / 2, startY + (buttonHeight + spacing), buttonWidth, buttonHeight}, "Load League"))
    {
        if (leagues.empty())
        {
            infoModalTitle = "Error";
            infoModalMessage = "No leagues found. Please create one.";
            showInfoModal = true;
        }
        else
        {
            updateLeagueListString(); // Refresh list
            loadLeagueActiveIndex = -1;
            loadLeagueScrollIndex = 0;
            currentState = LOAD_LEAGUE_SELECT;
        }
    }

    // Exit button is handled by WindowShouldClose()
}

void DrawNewLeagueSetup()
{
    float centerX = GetScreenWidth() / 2.0f;
    float startY = GetScreenHeight() / 2.0f - 100;
    float itemWidth = 300;
    float itemHeight = 30;

    DrawText("New League Setup", centerX - MeasureText("New League Setup", 30) / 2, startY - 60, 30, DARKGRAY);

    GuiLabel({centerX - itemWidth / 2, startY, itemWidth, itemHeight}, "League Name (Max 67 chars):");
    if (GuiTextBox({centerX - itemWidth / 2, startY + itemHeight, itemWidth, itemHeight}, leagueNameBuffer, 68, clubNameEditMode))
    {
        clubNameEditMode = !clubNameEditMode;
    }

    GuiLabel({centerX - itemWidth / 2, startY + itemHeight * 2 + 10, itemWidth, itemHeight}, "Number of Clubs (2-20):");
    if (GuiSpinner({centerX - itemWidth / 2, startY + itemHeight * 3 + 10, 120, itemHeight}, "", &clubCountSpinner, 2, 20, false))
    {
        // Value changed
    }

    if (GuiButton({centerX - 105, startY + itemHeight * 4 + 20, 100, 30}, "Next"))
    {
        if (strlen(leagueNameBuffer) == 0 || strlen(leagueNameBuffer) > 67)
        {
            infoModalTitle = "Error";
            infoModalMessage = "Invalid league name.";
            showInfoModal = true;
        }
        else
        {
            tempLeagueName = leagueNameBuffer;
            tempClubCount = clubCountSpinner;

            // Provisionally add the league
            leagues.emplace_back(tempLeagueName);

            // Reset manual registration state
            manualRegisterMode = false;
            currentClubRegisterIndex = 0;
            strncpy(clubNameBuffer, "", 19);
            clubNameEditMode = false;

            currentState = NEW_LEAGUE_REGISTER;
        }
    }
    if (GuiButton({centerX + 5, startY + itemHeight * 4 + 20, 100, 30}, "Back"))
    {
        currentState = MAIN_MENU;
    }
}

void DrawNewLeagueRegister()
{
    float centerX = GetScreenWidth() / 2.0f;
    float startY = GetScreenHeight() / 2.0f - 150;

    // Get the league we just added
    League &newLeague = leagues.back();

    DrawText(TextFormat("Register Clubs for %s", newLeague.getName().c_str()),
             centerX - MeasureText(TextFormat("Register Clubs for %s", newLeague.getName().c_str()), 20) / 2, startY, 20, DARKGRAY);

    if (!manualRegisterMode)
    {
        // Show Auto/Manual choice
        if (GuiButton({centerX - 100, startY + 50, 200, 40}, "Register Manually"))
        {
            // Check player file
            ifstream pFile("data/Players.txt");
            int pNames = countNames(pFile);
            if (!pFile || pNames < tempClubCount * 11)
            {
                infoModalTitle = "Error";
                infoModalMessage = "Players.txt missing or not enough players.";
                showInfoModal = true;
                pFile.close();
            }
            else
            {
                manualRegisterMode = true;
                currentClubRegisterIndex = 0;
                strncpy(clubNameBuffer, "", 19);
                clubNameEditMode = true; // Start editing first club name

                // Keep file open globally
                globalPlayerFile.open("data/Players.txt");
            }
        }
        if (GuiButton({centerX - 100, startY + 100, 200, 40}, "Auto Register"))
        {
            string error = registerAutoClubs(newLeague, tempClubCount);
            if (error.empty())
            {
                generateFixture(newLeague);
                infoModalTitle = "Success";
                infoModalMessage = "League created and auto-registered!";
                showInfoModal = true;
                currentState = MAIN_MENU; // Go to main menu on success
            }
            else
            {
                infoModalTitle = "Error";
                infoModalMessage = error;
                showInfoModal = true;
                // Don't change state, let user try again or go back
            }
        }
        if (GuiButton({centerX - 100, startY + 170, 200, 40}, "Back"))
        {
            leagues.pop_back(); // Remove the provisionally added league
            currentState = NEW_LEAGUE_SETUP;
        }
    }
    else
    {
        // Show manual registration UI
        DrawText(TextFormat("Registering Club %d of %d", currentClubRegisterIndex + 1, tempClubCount),
                 centerX - 150, startY + 60, 20, LIGHTGRAY);

        GuiLabel({centerX - 150, startY + 90, 100, 30}, "Club Name:");
        if (GuiTextBox({centerX - 40, startY + 90, 190, 30}, clubNameBuffer, 19, clubNameEditMode))
        {
            clubNameEditMode = !clubNameEditMode;
        }

        if (GuiButton({centerX - 150, startY + 130, 140, 30}, "Add Club"))
        {
            string error = registerManualClub(newLeague, clubNameBuffer, globalPlayerFile);
            if (!error.empty())
            {
                infoModalTitle = "Error";
                infoModalMessage = error;
                showInfoModal = true;
            }
            else
            {
                currentClubRegisterIndex++;
                strncpy(clubNameBuffer, "", 19); // Clear for next
                clubNameEditMode = true;         // Keep edit mode on

                if (currentClubRegisterIndex == tempClubCount)
                {
                    // We are done!
                    globalPlayerFile.close();
                    generateFixture(newLeague);
                    manualRegisterMode = false;
                    infoModalTitle = "Success";
                    infoModalMessage = "League created and registered!";
                    showInfoModal = true;
                    currentState = MAIN_MENU;
                }
            }
        }
        if (GuiButton({centerX + 10, startY + 130, 140, 30}, "Cancel Registration"))
        {
            globalPlayerFile.close();
            leagues.pop_back(); // Remove the partially-created league
            manualRegisterMode = false;
            currentState = NEW_LEAGUE_SETUP;
        }
    }
}

void DrawLoadLeague()
{
    float centerX = GetScreenWidth() / 2.0f;
    float startY = 100;

    DrawText("Load League", centerX - MeasureText("Load League", 30) / 2, startY - 50, 30, DARKGRAY);

    Rectangle listBounds = {centerX - 200, startY, 400, 300};
    GuiListView(listBounds, leagueListString.c_str(), &loadLeagueScrollIndex, &loadLeagueActiveIndex);

    if (GuiButton({centerX - 105, startY + 310, 100, 30}, "Load"))
    {
        if (loadLeagueActiveIndex != -1)
        {
            activeLeagueIndex = loadLeagueActiveIndex;
            currentState = LEAGUE_MENU;
        }
        else
        {
            infoModalTitle = "Error";
            infoModalMessage = "Please select a league to load.";
            showInfoModal = true;
        }
    }
    if (GuiButton({centerX + 5, startY + 310, 100, 30}, "Back"))
    {
        currentState = MAIN_MENU;
    }
}

void DrawLeagueMenu()
{
    if (activeLeagueIndex < 0 || activeLeagueIndex >= leagues.size())
    {
        currentState = MAIN_MENU; // Safety check
        return;
    }
    League &l = leagues[activeLeagueIndex];

    float centerX = GetScreenWidth() / 2.0f;
    float startY = GetScreenHeight() / 2.0f - 140;
    float buttonWidth = 220;
    float buttonHeight = 40;
    float spacing = 10;

    DrawText(l.getName().c_str(), centerX - MeasureText(l.getName().c_str(), 40) / 2, startY - 70, 40, DARKGRAY);

    if (GuiButton({centerX - buttonWidth / 2, startY, buttonWidth, buttonHeight}, "Enter Next Match"))
    {
        enterMatchGUI(l);
    }
    if (GuiButton({centerX - buttonWidth / 2, startY + (buttonHeight + spacing), buttonWidth, buttonHeight}, "Complete Season"))
    {
        completeSeasonGUI(l);
    }
    if (GuiButton({centerX - buttonWidth / 2, startY + 2 * (buttonHeight + spacing), buttonWidth, buttonHeight}, "Match History"))
    {
        historyScroll = {0, 0}; // Reset scroll
        currentState = SHOW_HISTORY;
    }
    if (GuiButton({centerX - buttonWidth / 2, startY + 3 * (buttonHeight + spacing), buttonWidth, buttonHeight}, "Standings"))
    {
        standingsScroll = {0, 0}; // Reset scroll
        currentState = SHOW_STANDINGS;
    }
    if (GuiButton({centerX - buttonWidth / 2, startY + 4 * (buttonHeight + spacing), buttonWidth, buttonHeight}, "Top Players"))
    {
        currentState = SHOW_TOP_PLAYERS;
    }
    if (GuiButton({centerX - buttonWidth / 2, startY + 5 * (buttonHeight + spacing) + 10, buttonWidth, buttonHeight}, "Back to League List"))
    {
        activeLeagueIndex = -1;
        currentState = LOAD_LEAGUE_SELECT;
    }
}

void DrawStandings()
{
    if (activeLeagueIndex < 0 || activeLeagueIndex >= leagues.size())
    {
        currentState = MAIN_MENU;
        return;
    }
    League &l = leagues[activeLeagueIndex];

    vector<Club *> clubsRanked = l.clubs;
    sort(clubsRanked.begin(), clubsRanked.end(), compareClubs);

    float centerX = GetScreenWidth() / 2.0f;
    float startY = 100;
    DrawText("Standings", centerX - MeasureText("Standings", 30) / 2, startY - 60, 30, DARKGRAY);

    Rectangle panelRec = {50, startY, (float)GetScreenWidth() - 100, (float)GetScreenHeight() - 200};
    // Header
    const char *header = "Pos  Club                MP   W    D    L    GF   GA   GD   Pts";
    GuiLabel({panelRec.x + 10, panelRec.y + 10, panelRec.width - 20, 20}, header);
    GuiLine({panelRec.x + 10, panelRec.y + 30, panelRec.width - 20, 1}, NULL);

    // Content
    Rectangle view;
    GuiScrollPanel(panelRec, NULL, {panelRec.x, panelRec.y, panelRec.width - 20, (float)clubsRanked.size() * 20 + 40}, &standingsScroll, &view);
    BeginScissorMode(view.x, view.y, view.width, view.height);
    {
        int posY = 0;
        for (int i = 0; i < clubsRanked.size(); i++)
        {
            Club *c = clubsRanked[i];
            const char *line = TextFormat("%-4d %-19s %-4d %-4d %-4d %-4d %-4d %-4d %-4d %-4d",
                                          i + 1, c->name.c_str(), c->matchesPlayed, c->wins, c->draws, c->losses,
                                          c->goalsFor, c->goalsAgainst, c->goalDifference, c->points);

            DrawText(line, panelRec.x + 10 + (int)standingsScroll.x, panelRec.y + 40 + posY + (int)standingsScroll.y, 10, DARKGRAY);
            posY += 20;
        }
    }
    EndScissorMode();

    if (GuiButton({centerX - 50, (float)GetScreenHeight() - 80, 100, 30}, "Back"))
    {
        currentState = LEAGUE_MENU;
    }
}

void DrawMatchHistory()
{
    if (activeLeagueIndex < 0 || activeLeagueIndex >= leagues.size())
    {
        currentState = MAIN_MENU;
        return;
    }
    League &l = leagues[activeLeagueIndex];
    int matchCount = l.nextMatchIndex;

    float centerX = GetScreenWidth() / 2.0f;
    float startY = 100;
    DrawText("Match History", centerX - MeasureText("Match History", 30) / 2, startY - 60, 30, DARKGRAY);

    Rectangle panelRec = {50, startY, (float)GetScreenWidth() - 100, (float)GetScreenHeight() - 200};

    if (matchCount == 0)
    {
        GuiLabel({panelRec.x + 10, panelRec.y + 10, panelRec.width - 20, 20}, "No matches played yet.");
    }
    else
    {
        Rectangle view;
        GuiScrollPanel(panelRec, NULL, {panelRec.x, panelRec.y, panelRec.width - 20, (float)matchCount * 20 + 20}, &historyScroll, &view);
        BeginScissorMode(view.x, view.y, view.width, view.height);
        {
            int posY = 0;
            for (int i = 0; i < matchCount; i++)
            {
                Match *m = l.matches[i];
                const char *line = TextFormat("Match %-7d %20s %5d - %-5d %-20s",
                                              i + 1, m->getClub1()->getName().c_str(), m->score1, m->score2, m->getClub2()->getName().c_str());

                DrawText(line, panelRec.x + 20 + (int)historyScroll.x, panelRec.y + 10 + posY + (int)historyScroll.y, 10, DARKGRAY);
                posY += 20;
            }
        }
        EndScissorMode();
    }

    if (GuiButton({centerX - 50, (float)GetScreenHeight() - 80, 100, 30}, "Back"))
    {
        currentState = LEAGUE_MENU;
    }
}

void DrawTopPlayers()
{
    if (activeLeagueIndex < 0 || activeLeagueIndex >= leagues.size())
    {
        currentState = MAIN_MENU;
        return;
    }
    League &l = leagues[activeLeagueIndex];

    float centerX = GetScreenWidth() / 2.0f;
    float startX = 60;
    float startY = 100;
    DrawText("Top Players", centerX - MeasureText("Top Players", 30) / 2, startY - 60, 30, DARKGRAY);

    if (l.allPlayers.empty())
    {
        DrawText("No players found.", startX, startY + 50, 20, LIGHTGRAY);
    }
    else
    {
        TopPlayersData top = getTopPlayers(l);
        int lineY = startY;
        const char *header = "Category                 Pos  Name                     Avg    Club";
        DrawText(header, startX, lineY, 10, DARKGRAY);
        DrawLine(startX, lineY + 15, GetScreenWidth() - startX, lineY + 15, LIGHTGRAY);
        lineY += 25;

        const char *line1 = (top.bestPlayer) ? TextFormat("%-24s %-4s %-24s %-5.1f %-20s", "Player of the Season",
                                                          top.bestPlayer->getPositionString().c_str(), top.bestPlayer->getName().c_str(), top.bestPlayer->getRating(), top.bestPlayer->getClub()->getName().c_str())
                                             : "Player of the Season: N/A";
        DrawText(line1, startX, lineY, 10, BLACK);
        lineY += 20;

        const char *line2 = (top.bestGK) ? TextFormat("%-24s %-4s %-24s %-5.1f %-20s", "Best Goalkeeper",
                                                      top.bestGK->getPositionString().c_str(), top.bestGK->getName().c_str(), top.bestGK->getRating(), top.bestGK->getClub()->getName().c_str())
                                         : "Best Goalkeeper: N/A";
        DrawText(line2, startX, lineY, 10, BLACK);
        lineY += 20;

        const char *line3 = (top.bestDEF) ? TextFormat("%-24s %-4s %-24s %-5.1f %-20s", "Best Defender",
                                                       top.bestDEF->getPositionString().c_str(), top.bestDEF->getName().c_str(), top.bestDEF->getRating(), top.bestDEF->getClub()->getName().c_str())
                                          : "Best Defender: N/A";
        DrawText(line3, startX, lineY, 10, BLACK);
        lineY += 20;

        const char *line4 = (top.bestMID) ? TextFormat("%-24s %-4s %-24s %-5.1f %-20s", "Best Midfielder",
                                                       top.bestMID->getPositionString().c_str(), top.bestMID->getName().c_str(), top.bestMID->getRating(), top.bestMID->getClub()->getName().c_str())
                                          : "Best Midfielder: N/A";
        DrawText(line4, startX, lineY, 10, BLACK);
        lineY += 20;

        const char *line5 = (top.bestFW) ? TextFormat("%-24s %-4s %-24s %-5.1f %-20s", "Best Forward",
                                                      top.bestFW->getPositionString().c_str(), top.bestFW->getName().c_str(), top.bestFW->getRating(), top.bestFW->getClub()->getName().c_str())
                                         : "Best Forward: N/A";
        DrawText(line5, startX, lineY, 10, BLACK);
    }

    if (GuiButton({centerX - 50, (float)GetScreenHeight() - 80, 100, 30}, "Back"))
    {
        currentState = LEAGUE_MENU;
    }
}

// --- Modal Drawing Functions ---
void DrawModals()
{
    float screenWidth = GetScreenWidth();
    float screenHeight = GetScreenHeight();

    if (showInfoModal || showMatchResultModal)
    {
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(RAYWHITE, 0.8f));

        if (showInfoModal)
        {
            Rectangle modalRec = {screenWidth / 2 - 150, screenHeight / 2 - 75, 300, 150};
            GuiWindowBox(modalRec, infoModalTitle.c_str());
            GuiLabel({modalRec.x + 10, modalRec.y + 40, modalRec.width - 20, 60}, infoModalMessage.c_str());
            if (GuiButton({modalRec.x + modalRec.width / 2 - 40, modalRec.y + modalRec.height - 40, 80, 30}, "OK"))
            {
                showInfoModal = false;
            }
        }
        else if (showMatchResultModal && lastMatchForModal)
        {
            Rectangle modalRec = {screenWidth / 2 - 200, screenHeight / 2 - 100, 400, 200};
            GuiWindowBox(modalRec, "Full Time");

            string resultLine = TextFormat("%20s %5d - %-5d %-20s",
                                           lastMatchForModal->getClub1()->getName().c_str(),
                                           lastMatchForModal->score1,
                                           lastMatchForModal->score2,
                                           lastMatchForModal->getClub2()->getName().c_str());

            DrawText(resultLine.c_str(), modalRec.x + modalRec.width / 2 - MeasureText(resultLine.c_str(), 10) / 2, modalRec.y + 80, 10, DARKGRAY);

            if (GuiButton({modalRec.x + modalRec.width / 2 - 40, modalRec.y + modalRec.height - 40, 80, 30}, "OK"))
            {
                showMatchResultModal = false;
                lastMatchForModal = nullptr;
            }
        }
    }
    else
    {
        GuiUnlock();
    }
}
void DrawGame()
{
    if (_isingame && !game.matchended)
    {
        float dt = GetFrameTime();
        game.Update(dt);
        game.Draw();
    }
    else if (_isingame && game.matchended)
    {
        GuiUnlock();
        MatchFinish(leagues[activeLeagueIndex]);
        _isingame = false;
    }
}