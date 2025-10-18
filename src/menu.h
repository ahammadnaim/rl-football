#pragma once
#include "raylib.h"
#include "LeagueManager.h"

class TeamSelectionMenu {
private:
    std::vector<Player*> availablePlayers;
    std::vector<Player*> selectedTeam1;
    std::vector<Player*> selectedTeam2;
    bool isTeam1Selection = true;
    int scrollOffset = 0;
    const int PLAYERS_PER_PAGE = 14;
    Rectangle listArea = {50, 100, 400, 500};
    Rectangle selectedArea = {500, 100, 400, 500};

public:
    bool teamselectiondone=false;
    TeamSelectionMenu(std::vector<Player> &players) {
        for (auto& p : players) {
            availablePlayers.push_back(&p);
        }
    }

    void DrawSelectionMenu() {

        // Draw title
        DrawText(isTeam1Selection ? "Select Team 1 Players" : "Select Team 2 Players", 
                50, 50, 20, BLACK);

        // Draw available players list
        DrawRectangleRec(listArea, LIGHTGRAY);
        int y = listArea.y + 10;
        for (int i = scrollOffset; 
             i < std::min((int)availablePlayers.size(), scrollOffset + PLAYERS_PER_PAGE); 
             i++) {
                Rectangle playerRect = {listArea.x + 5, y, listArea.width - 10, 30};
                bool isHovered = CheckCollisionPointRec(GetMousePosition(), playerRect);
                
                if (isHovered) {
                    DrawRectangleRec(playerRect, GRAY);
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        if (isTeam1Selection && selectedTeam1.size() < 11) {
                            selectedTeam1.push_back(availablePlayers[i]);
                            availablePlayers.erase(availablePlayers.begin() + i);
                        } else if (!isTeam1Selection && selectedTeam2.size() < 11) {
                            selectedTeam2.push_back(availablePlayers[i]);
                            availablePlayers.erase(availablePlayers.begin() + i);
                        }
                    }
                }

                DrawText(availablePlayers[i]->getName().c_str(), 
                        playerRect.x + 5, y + 5, 20, BLACK);
                y += 35;
            }
        

        // Handle scrolling
        float wheel = GetMouseWheelMove();
        if (wheel != 0) {
            scrollOffset -= wheel;
            scrollOffset = std::max(0, std::min(scrollOffset, 
                                  (int)availablePlayers.size() - PLAYERS_PER_PAGE));
        }

        // Draw selected players
        DrawRectangleRec(selectedArea, LIGHTGRAY);
        auto& currentTeam = isTeam1Selection ? selectedTeam1 : selectedTeam2;
        y = selectedArea.y + 10;
        for (size_t i = 0; i < currentTeam.size(); i++) {
            Rectangle playerRect = {selectedArea.x + 5, y, selectedArea.width - 10, 30};
            DrawRectangleRec(playerRect, WHITE);
            DrawText(currentTeam[i]->getName().c_str(), 
                    playerRect.x + 5, y + 5, 20, BLACK);
            y += 35;
        }

        // Draw progress
        DrawText(TextFormat("Selected: %d/11", (int)currentTeam.size()), 
                500, 50, 20, BLACK);

        // Draw controls
        if (currentTeam.size() == 11) {
            if (isTeam1Selection) {
                if (DrawButton({900, 600, 250, 40}, "Continue to Team 2")) {
                    isTeam1Selection = false;
                }
            } else {
                if(DrawButton({900, 600, 200, 40}, "Start Game"))
                {
                    teamselectiondone = true;
                }
            }
        }

    }


    bool DrawButton(Rectangle bounds, const char* text) {
        bool clicked = false;
        bool hover = CheckCollisionPointRec(GetMousePosition(), bounds);
        
        DrawRectangleRec(bounds, hover ? GRAY : DARKGRAY);
        DrawText(text, bounds.x + 10, bounds.y + 10, 20, WHITE);
        
        if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            clicked = true;
        }
        
        return clicked;
    }

    std::vector<Player*> GetTeam1Players() { return selectedTeam1; }
    std::vector<Player*> GetTeam2Players() { return selectedTeam2; }
};


class ClubSelectionMenu {
private:
    std::vector<Club*> availableClubs;
    Club* selectedClub1 = nullptr;
    Club* selectedClub2 = nullptr;
    bool isTeam1Selection = true;
    bool selectionDone = false;

    Rectangle listArea = {50, 100, 400, 500};
    Rectangle detailArea = {500, 100, 400, 500};

    bool DrawButton(Rectangle bounds, const char* text) {
        bool clicked = false;
        bool hover = CheckCollisionPointRec(GetMousePosition(), bounds);
        DrawRectangleRec(bounds, hover ? GRAY : DARKGRAY);
        DrawText(text, bounds.x + 10, bounds.y + 10, 20, WHITE);
        if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) clicked = true;
        return clicked;
    }

public:
    ClubSelectionMenu(std::vector<Club>& clubs) {
        for (auto &c : clubs) availableClubs.push_back(&c);
    }

    void DrawClubMenu() {
        // Title
        DrawText(isTeam1Selection ? "Select Club for Team 1" : "Select Club for Team 2",
                 50, 50, 20, BLACK);

        // Club list
        DrawRectangleRec(listArea, LIGHTGRAY);
        int y = listArea.y + 10;
        for (size_t i = 0; i < availableClubs.size(); ++i) {
            Rectangle itemRect = { listArea.x + 5, (float)y, listArea.width - 10, 30 };
            bool hovered = CheckCollisionPointRec(GetMousePosition(), itemRect);

            // Visualize selection: highlight if selected for either team
            if (availableClubs[i] == selectedClub1 || availableClubs[i] == selectedClub2) {
                DrawRectangleRec(itemRect, DARKGRAY);
            } else if (hovered) {
                DrawRectangleRec(itemRect, GRAY);
            } else {
                DrawRectangleRec(itemRect, WHITE);
            }

            // Click to select (prevent selecting same club for both teams)
            if (hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                if (isTeam1Selection) {
                    selectedClub1 = availableClubs[i];
                    // If team2 already had same club, clear team2
                    if (selectedClub2 == selectedClub1) selectedClub2 = nullptr;
                } else {
                    if (availableClubs[i] != selectedClub1) {
                        selectedClub2 = availableClubs[i];
                    }
                }
            }

            DrawText(availableClubs[i]->getName().c_str(), itemRect.x + 5, itemRect.y + 5, 20, BLACK);
            y += 35;
        }

        // Details / current selection area
        DrawRectangleRec(detailArea, LIGHTGRAY);
        DrawText("Current Selection:", detailArea.x + 10, detailArea.y + 10, 20, BLACK);
        DrawText(TextFormat("Team 1: %s", selectedClub1 ? selectedClub1->getName().c_str() : "None"),
                 detailArea.x + 10, detailArea.y + 40, 20, BLACK);
        DrawText(TextFormat("Team 2: %s", selectedClub2 ? selectedClub2->getName().c_str() : "None"),
                 detailArea.x + 10, detailArea.y + 70, 20, BLACK);

        // Controls
        if (isTeam1Selection) {
            // allow continue only if team1 selected
            if (selectedClub1 && DrawButton({900, 600, 250, 40}, "Continue to Team 2")) {
                isTeam1Selection = false;
            }
        } else {
            // allow start only if team2 selected and different from team1
            if (selectedClub2 && DrawButton({900, 600, 200, 40}, "Start Game")) {
                selectionDone = true;
            }
            // Allow going back to change team1
            if (DrawButton({900, 640, 200, 30}, "Back to Team 1")) {
                isTeam1Selection = true;
            }
        }
    }

    Club* GetTeam1Club() const { return selectedClub1; }
    Club* GetTeam2Club() const { return selectedClub2; }
    bool IsDone() const { return selectionDone; }
};
