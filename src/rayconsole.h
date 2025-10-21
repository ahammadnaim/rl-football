#pragma once
#include "raylib.h"
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>

// --- RayConsole Class Definition ---
// This class manages the state and drawing logic for the in-window console.

class RayConsole {
private:
    std::vector<std::string> history; // Stores all output lines
    std::string currentInput;         // Stores the text being typed
    int maxHistoryLines;              // Max lines to display
    int fontSize;
    Rectangle inputArea;
    Color historyColor = WHITE;
    Color inputColor = RAYWHITE;
    Color promptColor = GREEN;
    bool awaitingInput = false;       // Flag to pause application logic until input is submitted

public:
    RayConsole(int screenWidth, int screenHeight, int fSize)
        : fontSize(fSize) {
        // Calculate the maximum number of lines that fit in the history area
        int inputHeight = fontSize + 10;
        int historyHeight = screenHeight - inputHeight;
        maxHistoryLines = historyHeight / (fontSize + 5);

        // Define the screen area for input (at the bottom)
        inputArea = { 0, (float)(screenHeight - inputHeight), (float)screenWidth, (float)inputHeight };
        
        // Initial welcome message
        RayCout("Raylib Console Emulator Initialized. Type 'help' for commands.");
    }

    // --- Core Methods for I/O Mimicry ---

    // Mimics std::cout << "message"
    void RayCout(const std::string& message) {
        // Simple word wrap for long messages (for demonstration)
        std::string line;
        std::stringstream ss(message);
        std::string word;
        
        float currentWidth = 0.0f;
        float maxLineWidth = GetScreenWidth() * 0.95f; // Available width for text

        // Clear history if it gets too long
        if (history.size() > (size_t)maxHistoryLines * 2) {
             history.erase(history.begin(), history.begin() + history.size() - maxHistoryLines);
        }

        while (ss >> word) {
            std::string tempLine = line + (line.empty() ? "" : " ") + word;
            float lineWidth = MeasureText(tempLine.c_str(), fontSize);

            if (lineWidth > maxLineWidth && !line.empty()) {
                history.push_back(line);
                line = word;
            } else {
                line = tempLine;
            }
        }
        if (!line.empty()) {
            history.push_back(line);
        }
    }

    // Toggles the state to start collecting user input
    void SetAwaitingInput(bool state) {
        awaitingInput = state;
    }

    bool IsAwaitingInput() const {
        return awaitingInput;
    }

    // Returns the submitted input and clears the buffer
    std::string GetInput() {
        std::string result = currentInput;
        currentInput.clear();
        awaitingInput = false;
        return result;
    }

    // --- Input Handling ---

    void HandleKeyboardInput() {
        if (!awaitingInput) return;

        // 1. Handle character input (typing)
        int key = GetCharPressed();
        while (key > 0) {
            // Check if more characters have been pressed on the same frame
            if ((key >= 32) && (key <= 125) && (currentInput.length() < 256)) {
                currentInput += (char)key;
            }
            key = GetCharPressed();
        }

        // 2. Handle backspace (deletion)
        if (IsKeyPressed(KEY_BACKSPACE)) {
            if (!currentInput.empty()) {
                currentInput.pop_back();
            }
        }

        // 3. Handle Enter (submission)
        if (IsKeyPressed(KEY_ENTER)) {
            if (!currentInput.empty()) {
                // Log the submitted command to history
                RayCout("> " + currentInput);
                // The input is now ready to be retrieved by the main loop
                awaitingInput = false; 
            } else {
                // Allow empty input to be submitted
                awaitingInput = false; 
            }
        }
    }

    // --- Drawing ---

    void Draw() {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), BLACK);

        // 1. Draw History
        int startLine = std::max(0, (int)history.size() - maxHistoryLines);
        for (int i = 0; i < maxHistoryLines; ++i) {
            int historyIndex = startLine + i;
            if (historyIndex < history.size()) {
                DrawText(history[historyIndex].c_str(), 5, 5 + i * (fontSize + 5), fontSize, historyColor);
            }
        }

        // 2. Draw Input Area (Prompt + Text)
        DrawRectangleRec(inputArea, DARKGRAY);

        // Draw Prompt
        DrawText(">", 5, inputArea.y + 5, fontSize, promptColor);

        // Draw Current Input Text
        float promptWidth = MeasureText(">", fontSize);
        DrawText(currentInput.c_str(), 5 + promptWidth + 5, inputArea.y + 5, fontSize, inputColor);

        // Draw Blinking Cursor (if awaiting input)
        if (awaitingInput && ((GetTime() - (int)GetTime()) < 0.5f)) {
            float textWidth = MeasureText(currentInput.c_str(), fontSize);
            DrawText("|", 5 + promptWidth + 5 + textWidth, inputArea.y + 5, fontSize, inputColor);
        }
    }
};

// Global console instance (mimics global cin/cout access)
RayConsole* console = nullptr; 
bool isInputReady = false; // Flag for main logic flow

// --- GLOBAL HELPER FUNCTIONS ---

// Simplified global cout function
void RayCout(const std::string& message) {
    if (console) {
        console->RayCout(message);
    }
}

// Simplified global cin function (non-blocking)
void RayCin() {
    if (console) {
        console->SetAwaitingInput(true);
        isInputReady = false;
    }
}
