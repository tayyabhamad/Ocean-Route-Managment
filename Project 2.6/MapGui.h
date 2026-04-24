#pragma once
#include <SFML/Graphics.hpp>
#include "GUI.h"
#include "linklist.h"
#include "Functions.h"
#include <memory>
#include <iostream>
#include <algorithm>
#include <set>
#include <iomanip>
#include <sstream>
#include <deque>

using namespace std;

// --- NEW: Struct for Queue Visualization Items ---
// This holds the data for a single row in the visualizer
struct QueueVisualItem {
    string text;      // e.g., "Karachi -> Dubai | Dep: 12:00"
    sf::Color color;  // The company color (passed from Main logic)
};

class GameUI
{
private:
    sf::Font font;
    Vector<shared_ptr<sf::Drawable>> decorations;
    Vector<sf::Text> labels;

    // --- DATA & LISTS ---
    Vector<string> allPorts;
    Vector<string> selectedAvoidPorts;
    Vector<string> allCompanies;
    Vector<string> selectedCompanies;

    // --- LEFT PANEL WIDGETS ---
    shared_ptr<InputBox> inputOrigin, inputDest, inputDate, inputPorts, inputCompanies;
    DropdownList dropOrigin, dropDest, dropAvoid, dropCompanies;
    shared_ptr<InputBox> inputMaxCost, inputMinCost, inputMaxTime, inputMinTime;
    shared_ptr<ToggleSwitch> weatherToggle;
    shared_ptr<RoundedRectangleShape> btnConfirm, btnShowRoute, btnOpt1, btnOpt2;
    sf::Text txtOpt1, txtOpt2, txtConfirm, txtShowRoute;
    int selectedOption = 1;

    // --- BOTTOM PANEL WIDGETS ---
    shared_ptr<CutRectangleShape> bottomBar, statsBar;
    shared_ptr<RoundedRectangleShape> btnSpeedUp, btnSpeedDown;
    sf::Text lblDate, lblSpeed, lblFPS;
    sf::Text txtPlus, txtMinus;
    sf::Text lblActiveShips, lblOceanCov, lblNetStatus, lblTotalCost;

    // --- RIGHT PANEL WIDGETS ---
    Vector<shared_ptr<RoundedRectangleShape>> rightPanels;
    sf::Text txtSeqBody, txtCostBody, txtCompanyBody, txtWeatherBody, txtLogBody;

    // --- QUEUE VISUALIZER WIDGETS ---
    shared_ptr<RoundedRectangleShape> queuePanelBg; // Pointer for scroll detection
    Vector<QueueVisualItem> queueItems;             // The list of ships to show
    int queueScrollIndex = 0;
    int maxVisibleQueueItems = 7;                   // Calculated based on height
    sf::Text txtQueueStats;                         // The header line (e.g. "Total: 5")
    sf::Text lblHoverDetail;                        // [NEW] Details shown on hover
    sf::RectangleShape hoverBg;                     // Background box for hover detail

    // --- TERMINAL ANIMATION VARS ---
    std::deque<string> messageQueue;
    std::deque<string> logBuffer;
    string targetLogText = "";
    string currentLogText = "";
    float textTimer = 0.0f;

    // Speed Logic
    int speedIndex = 1;
    const float speedValues[7] = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f,16.0f,32.0f };

    // FPS Logic
    sf::Clock fpsClock;
    float fpsTimer = 0.0f;
    int frameCount = 0;

    // --- HELPER FUNCTIONS ---
    void addLabel(string str, float x, float y, int size = 11, sf::Color color = sf::Color(0, 200, 255))
    {
        sf::Text t;
        t.setFont(font);
        t.setString(str);
        t.setCharacterSize(size);
        t.setPosition(x, y);
        t.setFillColor(color);
        labels.push_back(t);
    }

    void addGlassPanel(float x, float y, float w, float h)
    {
        auto q = make_shared<RoundedRectangleShape>(sf::Vector2f(w + 10, h + 10), 15.0f);
        q->setPosition(x - 5, y - 5);
        q->setFillColor(sf::Color::Transparent);
        q->setOutlineThickness(1);
        q->setOutlineColor(GuiTheme::BorderBlue);
        q->setOutlineTransparency(0.5f);
        decorations.push_back(q);
        auto p = make_shared<RoundedRectangleShape>(sf::Vector2f(w, h), 15.0f);
        p->setPosition(x, y);
        p->setFillColor(GuiTheme::PanelBg);
        p->setFillTranspiracy(230);
        p->setOutlineThickness(1.5f);
        p->setOutlineColor(GuiTheme::BorderBlue);
        decorations.push_back(p);
    }

    // --- SEARCH & FILTER LOGIC (Standard) ---
    Vector<string> getFilteredList(string typed, string exclude) {
        Vector<string> result;
        string typedLow = typed;
        transform(typedLow.begin(), typedLow.end(), typedLow.begin(), ::tolower);
        for (const auto& port : allPorts) {
            if (port == exclude) continue;
            bool alreadySelected = false;
            for (const auto& s : selectedAvoidPorts) { if (s == port) alreadySelected = true; }
            if (alreadySelected) continue;
            string portLow = port;
            transform(portLow.begin(), portLow.end(), portLow.begin(), ::tolower);
            if (typed.empty() || portLow.find(typedLow) != string::npos) result.push_back(port);
        }
        sort(result.begin(), result.end());
        return result;
    }

    bool isValidPort(string name) { return find(allPorts.begin(), allPorts.end(), name) != allPorts.end(); }

    void refreshAvoidInputString() {
        string display = "";
        for (const auto& p : selectedAvoidPorts) display += p + ", ";
        if (display.length() > 38) display = "..." + display.substr(display.length() - 35);
        inputPorts->setString(display);
    }

    void refreshCompanyInputString() {
        if (selectedCompanies.empty()) { inputCompanies->setString("All"); return; }
        string display = "";
        for (const auto& c : selectedCompanies) display += c + ", ";
        if (display.length() > 38) display = "..." + display.substr(display.length() - 35);
        inputCompanies->setString(display);
    }

    void updateSpeedLabel()
    {
        string s = "SPEED: ";
        if (speedValues[speedIndex] == 0.5f) s += "1/2X";
        else s += to_string((int)speedValues[speedIndex]) + "X";
        lblSpeed.setString(s);
        sf::FloatRect bounds = lblSpeed.getLocalBounds();
        lblSpeed.setOrigin(bounds.width / 2.f, 0);
    }

    // =========================================================
    //              LEFT PANEL FUNCTIONS (Standard)
    // =========================================================
    void initLeftPanel(float startX, float startY)
    {
        float innerX = startX + 15;
        float curY = startY + 20;

        addGlassPanel(startX, startY, 300, 720);

        addLabel("ORIGIN:", innerX, curY); curY += 15;
        inputOrigin = make_shared<InputBox>(270, 35, font, "[Origin]"); inputOrigin->setPosition(innerX, curY);
        dropOrigin.setup(innerX, curY + 35, 270); curY += 50;

        addLabel("DESTINATION:", innerX, curY); curY += 15;
        inputDest = make_shared<InputBox>(270, 35, font, "[Destination]"); inputDest->setPosition(innerX, curY);
        dropDest.setup(innerX, curY + 35, 270); curY += 50;

        addLabel("DATE:", innerX, curY); curY += 15;
        inputDate = make_shared<InputBox>(270, 35, font, "[2025-12-10]"); inputDate->setPosition(innerX, curY); curY += 50;

        addLabel("AVOID BAD WEATHER:", innerX, curY + 6);
        addLabel("ON", innerX + 160, curY + 6, 10, sf::Color::Green);
        addLabel("OFF", innerX + 235, curY + 6, 10, sf::Color::Red);
        weatherToggle = make_shared<ToggleSwitch>(innerX + 180, curY); curY += 45;

        addLabel("SHIPPING COMPANY:", innerX, curY); curY += 15;
        inputCompanies = make_shared<InputBox>(270, 35, font, "All"); inputCompanies->setPosition(innerX, curY);
        dropCompanies.setup(innerX, curY + 35, 270); curY += 50;

        addLabel("AVOID PORTS:", innerX, curY); curY += 15;
        inputPorts = make_shared<InputBox>(270, 35, font, ""); inputPorts->setPosition(innerX, curY);
        dropAvoid.setup(innerX, curY + 35, 270); curY += 60;

        float col2 = innerX + 140;
        addLabel("MAX COST:", innerX, curY, 10); addLabel("MIN COST:", col2, curY, 10); curY += 15;
        inputMaxCost = make_shared<InputBox>(120, 30, font, "INT", InputType::Integer); inputMaxCost->setPosition(innerX, curY);
        inputMinCost = make_shared<InputBox>(120, 30, font, "INT", InputType::Integer); inputMinCost->setPosition(col2, curY); curY += 45;
        addLabel("MAX TIME:", innerX, curY, 10); addLabel("MIN TIME:", col2, curY, 10); curY += 15;
        inputMaxTime = make_shared<InputBox>(120, 30, font, "INT", InputType::Integer); inputMaxTime->setPosition(innerX, curY);
        inputMinTime = make_shared<InputBox>(120, 30, font, "INT", InputType::Integer); inputMinTime->setPosition(col2, curY); curY += 50;

        btnOpt1 = make_shared<RoundedRectangleShape>(sf::Vector2f(120, 35), 8.0f); btnOpt1->setPosition(innerX, curY);
        btnOpt1->setOutlineColor(GuiTheme::BorderBlue); btnOpt1->setOutlineThickness(1);
        txtOpt1.setFont(font); txtOpt1.setString("MIN TIME"); txtOpt1.setCharacterSize(11); txtOpt1.setPosition(innerX + 30, curY + 10);
        btnOpt2 = make_shared<RoundedRectangleShape>(sf::Vector2f(120, 35), 8.0f); btnOpt2->setPosition(col2, curY);
        btnOpt2->setOutlineColor(GuiTheme::BorderBlue); btnOpt2->setOutlineThickness(1);
        txtOpt2.setFont(font); txtOpt2.setString("MIN COST"); txtOpt2.setCharacterSize(11); txtOpt2.setPosition(col2 + 30, curY + 10); curY += 60;

        btnShowRoute = make_shared<RoundedRectangleShape>(sf::Vector2f(270, 45), 10.0f); btnShowRoute->setPosition(innerX, curY);
        btnShowRoute->setFillColor(sf::Color(0, 255, 255, 60)); btnShowRoute->setOutlineColor(sf::Color::Cyan); btnShowRoute->setOutlineThickness(2);
        txtShowRoute.setFont(font); txtShowRoute.setString("SHOW ROUTE"); txtShowRoute.setPosition(innerX + 80, curY + 12);
        txtShowRoute.setCharacterSize(16); txtShowRoute.setStyle(sf::Text::Bold); curY += 55;

        btnConfirm = make_shared<RoundedRectangleShape>(sf::Vector2f(270, 45), 10.0f); btnConfirm->setPosition(innerX, curY);
        btnConfirm->setFillColor(sf::Color(0, 255, 255, 20)); btnConfirm->setOutlineColor(sf::Color::Cyan); btnConfirm->setOutlineThickness(2);
        txtConfirm.setFont(font); txtConfirm.setString("CONFIRM"); txtConfirm.setPosition(innerX + 95, curY + 12);
        txtConfirm.setCharacterSize(16); txtConfirm.setStyle(sf::Text::Bold);
    }

    void handleEventLeftPanel(sf::Event& event, const sf::RenderWindow& window)
    {
        if (inputOrigin) inputOrigin->handleEvent(event);
        if (inputDest) inputDest->handleEvent(event);
        if (inputDate) inputDate->handleEvent(event);
        if (inputPorts) inputPorts->handleEvent(event);
        if (inputCompanies) inputCompanies->handleEvent(event);
        if (inputMaxCost) inputMaxCost->handleEvent(event);
        if (inputMinCost) inputMinCost->handleEvent(event);
        if (inputMaxTime) inputMaxTime->handleEvent(event);
        if (inputMinTime) inputMinTime->handleEvent(event);

        if (dropOrigin.isVisible) { string sel = dropOrigin.handleKeyEvent(event); if (!sel.empty()) inputOrigin->setString(sel); }
        else if (dropDest.isVisible) { string sel = dropDest.handleKeyEvent(event); if (!sel.empty()) inputDest->setString(sel); }
        else if (dropAvoid.isVisible) { string sel = dropAvoid.handleKeyEvent(event); if (!sel.empty()) { if (find(selectedAvoidPorts.begin(), selectedAvoidPorts.end(), sel) == selectedAvoidPorts.end()) { selectedAvoidPorts.push_back(sel); refreshAvoidInputString(); } dropAvoid.isVisible = false; } }
        else if (dropCompanies.isVisible) { string sel = dropCompanies.handleKeyEvent(event); if (!sel.empty()) { if (sel == "All") selectedCompanies.clear(); else if (find(selectedCompanies.begin(), selectedCompanies.end(), sel) == selectedCompanies.end()) selectedCompanies.push_back(sel); refreshCompanyInputString(); dropCompanies.isVisible = false; } }

        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::BackSpace) {
            if (inputPorts->isFocused && !selectedAvoidPorts.empty()) { selectedAvoidPorts.pop_back(); refreshAvoidInputString(); }
            if (inputCompanies->isFocused && !selectedCompanies.empty()) { selectedCompanies.pop_back(); refreshCompanyInputString(); }
        }
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            if (btnOpt1 && btnOpt1->getGlobalBounds().contains(mousePos)) selectedOption = 1;
            else if (btnOpt2 && btnOpt2->getGlobalBounds().contains(mousePos)) selectedOption = 2;
            if (inputOrigin->getGlobalBounds().contains(mousePos)) dropOrigin.isVisible = true; else if (!dropOrigin.bg.getGlobalBounds().contains(mousePos)) dropOrigin.isVisible = false;
            if (inputDest->getGlobalBounds().contains(mousePos)) dropDest.isVisible = true; else if (!dropDest.bg.getGlobalBounds().contains(mousePos)) dropDest.isVisible = false;
            if (inputPorts->getGlobalBounds().contains(mousePos)) dropAvoid.isVisible = true; else if (!dropAvoid.bg.getGlobalBounds().contains(mousePos)) dropAvoid.isVisible = false;
            if (inputCompanies->getGlobalBounds().contains(mousePos)) dropCompanies.isVisible = true; else if (!dropCompanies.bg.getGlobalBounds().contains(mousePos)) dropCompanies.isVisible = false;
        }
    }

    void updateLeftPanel(const sf::RenderWindow& window)
    {
        if (inputOrigin) inputOrigin->update(window);
        if (inputDest) inputDest->update(window);
        if (inputDate) inputDate->update(window);
        if (inputPorts) inputPorts->update(window);
        if (inputCompanies) inputCompanies->update(window);
        if (inputMaxCost) inputMaxCost->update(window);
        if (inputMinCost) inputMinCost->update(window);
        if (inputMaxTime) inputMaxTime->update(window);
        if (inputMinTime) inputMinTime->update(window);
        if (weatherToggle) weatherToggle->update(window);

        string originTxt = inputOrigin->getString();
        if (dropOrigin.isVisible) { dropOrigin.updateList(getFilteredList(originTxt, inputDest->getString()), font); string selection = dropOrigin.handleInput(window); if (!selection.empty()) { inputOrigin->setString(selection); dropOrigin.isVisible = false; } }
        if (!originTxt.empty() && !isValidPort(originTxt)) inputOrigin->setTextColor(GuiTheme::WarningRed); else inputOrigin->setTextColor(GuiTheme::TextWhite);

        string destTxt = inputDest->getString();
        if (dropDest.isVisible) { dropDest.updateList(getFilteredList(destTxt, inputOrigin->getString()), font); string selection = dropDest.handleInput(window); if (!selection.empty()) { inputDest->setString(selection); dropDest.isVisible = false; } }
        if (!destTxt.empty() && !isValidPort(destTxt)) inputDest->setTextColor(GuiTheme::WarningRed); else inputDest->setTextColor(GuiTheme::TextWhite);

        string avoidRaw = inputPorts->getString(); string currentSearch = avoidRaw; size_t lastComma = avoidRaw.find_last_of(','); if (lastComma != string::npos) { currentSearch = avoidRaw.substr(lastComma + 1); currentSearch.erase(0, currentSearch.find_first_not_of(' ')); }
        if (dropAvoid.isVisible) { dropAvoid.updateList(getFilteredList(currentSearch, ""), font); string selection = dropAvoid.handleInput(window); if (!selection.empty()) { if (find(selectedAvoidPorts.begin(), selectedAvoidPorts.end(), selection) == selectedAvoidPorts.end()) { selectedAvoidPorts.push_back(selection); refreshAvoidInputString(); } dropAvoid.isVisible = false; } }

        if (dropCompanies.isVisible) { Vector<string> available; available.push_back("All"); for (const auto& c : allCompanies) { bool alreadyPicked = false; for (const auto& s : selectedCompanies) { if (s == c) alreadyPicked = true; } if (!alreadyPicked) available.push_back(c); } dropCompanies.updateList(available, font); string selection = dropCompanies.handleInput(window); if (!selection.empty()) { if (selection == "All") selectedCompanies.clear(); else if (find(selectedCompanies.begin(), selectedCompanies.end(), selection) == selectedCompanies.end()) selectedCompanies.push_back(selection); refreshCompanyInputString(); dropCompanies.isVisible = false; } }

        if (selectedOption == 1) { btnOpt1->setFillColor(GuiTheme::ActiveCyan); txtOpt1.setFillColor(sf::Color::Black); btnOpt2->setFillColor(GuiTheme::ButtonFill); txtOpt2.setFillColor(sf::Color::White); }
        else { btnOpt1->setFillColor(GuiTheme::ButtonFill); txtOpt1.setFillColor(sf::Color::White); btnOpt2->setFillColor(GuiTheme::ActiveCyan); txtOpt2.setFillColor(sf::Color::Black); }
        if (btnShowRoute->checkHover(*btnShowRoute, window)) btnShowRoute->setFillColor(sf::Color(0, 255, 255, 100)); else btnShowRoute->setFillColor(sf::Color(0, 255, 255, 60));
        if (btnConfirm->checkHover(*btnConfirm, window)) btnConfirm->setFillColor(sf::Color(0, 255, 255, 60)); else btnConfirm->setFillColor(sf::Color(0, 255, 255, 20));
    }

    void drawLeftPanel(sf::RenderWindow& window)
    {
        if (btnOpt1) window.draw(*btnOpt1); if (btnOpt2) window.draw(*btnOpt2); window.draw(txtOpt1); window.draw(txtOpt2);
        if (inputOrigin) window.draw(*inputOrigin); if (inputDest) window.draw(*inputDest); if (inputDate) window.draw(*inputDate);
        if (inputPorts) window.draw(*inputPorts); if (inputCompanies) window.draw(*inputCompanies);
        if (inputMaxCost) window.draw(*inputMaxCost); if (inputMinCost) window.draw(*inputMinCost);
        if (inputMaxTime) window.draw(*inputMaxTime); if (inputMinTime) window.draw(*inputMinTime);
        if (weatherToggle) window.draw(*weatherToggle);
        if (btnShowRoute) window.draw(*btnShowRoute); window.draw(txtShowRoute);
        if (btnConfirm) window.draw(*btnConfirm); window.draw(txtConfirm);
        dropOrigin.draw(window, font); dropDest.draw(window, font); dropAvoid.draw(window, font); dropCompanies.draw(window, font);
    }

    // ==========================================
    //              RIGHT PANEL FUNCTIONS
    // ==========================================
    void initRightPanel(float screenW, float startY)
    {
        float rightX = screenW - 330;
        float innerX = rightX + 15;
        float curY = startY + 20;

        addGlassPanel(rightX, startY, 300, 720);

        auto createSubPanel = [&](float h, string title)
            {
                auto p = make_shared<RoundedRectangleShape>(sf::Vector2f(270, h), 10.0f);
                p->setPosition(innerX, curY);
                p->setFillColor(sf::Color(0, 255, 255, 15));
                p->setOutlineThickness(1);
                p->setOutlineColor(GuiTheme::BorderBlue);
                rightPanels.push_back(p);
                sf::Text t;
                t.setFont(font); t.setString(title); t.setCharacterSize(11);
                t.setPosition(innerX + 10, curY + 5); t.setFillColor(GuiTheme::ActiveCyan);
                labels.push_back(t);
                return p;
            };

        // 1. Port Sequence
        createSubPanel(140, "PORT SEQUENCE");

        txtSeqBody.setFont(font); txtSeqBody.setCharacterSize(12);
        txtSeqBody.setFillColor(sf::Color::White); txtSeqBody.setPosition(innerX + 10, curY + 25);
        txtSeqBody.setString("Waiting for route...");
        curY += 155;

        // 2. Cost
        createSubPanel(50, "ESTIMATED COST");
        txtCostBody.setFont(font); txtCostBody.setCharacterSize(16);
        txtCostBody.setFillColor(sf::Color::White); txtCostBody.setPosition(innerX + 10, curY + 25);
        txtCostBody.setString("$ 0");
        curY += 65;

        // 3. Company
        createSubPanel(50, "SHIPPING COMPANY");
        txtCompanyBody.setFont(font); txtCompanyBody.setCharacterSize(12);
        txtCompanyBody.setFillColor(sf::Color::White); txtCompanyBody.setPosition(innerX + 10, curY + 20);
        txtCompanyBody.setString("-");
        curY += 65;

        // 4. Weather (MOVED UP)
        createSubPanel(60, "WEATHER ALERTS");
        txtWeatherBody.setFont(font); txtWeatherBody.setCharacterSize(12);
        txtWeatherBody.setFillColor(sf::Color::White); txtWeatherBody.setPosition(innerX + 10, curY + 25);
        txtWeatherBody.setString("No active alerts.");
        curY += 75;

        // --- NEW CALCULATIONS ---
        // Terminal sits at bottom. We need to fill space between Weather and Terminal.
        float termHeight = 150;
        float termY = startY + 720 - termHeight - 15;

        // Current Y is where Weather ended (~480). 
        // Available Height = TerminalY - CurrentY - 10 (Padding)
        float availableHeight = termY - curY - 10;

        // 5. Docking Queue Visualizer (MOVED DOWN & EXPANDED)
        queuePanelBg = createSubPanel(availableHeight, "DOCKING QUEUE VISUALIZER");

        // Stats Row (Header)
        txtQueueStats.setFont(font); txtQueueStats.setCharacterSize(11);
        txtQueueStats.setFillColor(sf::Color::Yellow);
        txtQueueStats.setPosition(innerX + 10, curY + 25);
        txtQueueStats.setString("Queue: Idle | Waiting: 0");

        // Calculate visualizer capacity (Line height approx 22px)
        // Available space inside = Height - Header(25)
        maxVisibleQueueItems = (int)((availableHeight - 30) / 22);

        // 6. System Diagnostics (Terminal)
        auto pLog = make_shared<RoundedRectangleShape>(sf::Vector2f(270, termHeight), 5.0f);
        pLog->setPosition(innerX, termY);
        pLog->setFillColor(sf::Color(0, 10, 20, 200));
        pLog->setOutlineThickness(1); pLog->setOutlineColor(GuiTheme::BorderBlue);
        rightPanels.push_back(pLog);

        sf::Text tLogHeader; tLogHeader.setFont(font); tLogHeader.setString("SYSTEM DIAGNOSTICS [TERMINAL]");
        tLogHeader.setCharacterSize(10); tLogHeader.setPosition(innerX + 5, termY + 5);
        tLogHeader.setFillColor(sf::Color(0, 255, 0));
        labels.push_back(tLogHeader);

        txtLogBody.setFont(font); txtLogBody.setCharacterSize(10);
        txtLogBody.setFillColor(sf::Color(0, 200, 0));
        txtLogBody.setPosition(innerX + 5, termY + 25);

        updateLog("Initializing System...");
        updateLog("Connection to Global Maritime Network Stable.");
    }

    // --- SCROLL LOGIC ---
    void handleEventRightPanel(sf::Event& event, const sf::RenderWindow& window) {
        if (event.type == sf::Event::MouseWheelScrolled && queuePanelBg) {
            sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            if (queuePanelBg->getGlobalBounds().contains(m)) {
                if (event.mouseWheelScroll.delta > 0) { // Scroll Up
                    if (queueScrollIndex > 0) queueScrollIndex--;
                }
                else if (event.mouseWheelScroll.delta < 0) { // Scroll Down
                    if (queueScrollIndex < (int)queueItems.size() - maxVisibleQueueItems)
                        queueScrollIndex++;
                }
            }
        }
    }

    void updateRightPanel(const sf::RenderWindow& window, float deltaTime)
    {
        textTimer += deltaTime;
        if (currentLogText.length() >= targetLogText.length() && !messageQueue.empty()) {
            string nextMsg = messageQueue.front(); messageQueue.pop_front();
            logBuffer.push_back("> " + nextMsg);
            if (logBuffer.size() > 8) { logBuffer.pop_front(); size_t firstNewLine = currentLogText.find('\n'); if (firstNewLine != string::npos) currentLogText = currentLogText.substr(firstNewLine + 1); }
            targetLogText = ""; for (const auto& s : logBuffer) targetLogText += s + "\n";
        }
        
        float typingDelay = 0.005f / getCurrentSpeed();
        if (typingDelay < 0.001f) typingDelay = 0.001f;

        if (textTimer >= typingDelay) { 
            textTimer = 0.0f; 
            if (currentLogText.length() < targetLogText.length()) { 
                currentLogText += targetLogText[currentLogText.length()]; 
                txtLogBody.setString(currentLogText); 
            } 
        }
    }

    void drawRightPanel(sf::RenderWindow& window)
    {
        for (const auto& p : rightPanels) window.draw(*p);
        window.draw(txtSeqBody); window.draw(txtCostBody); window.draw(txtCompanyBody);
        window.draw(txtWeatherBody); window.draw(txtLogBody);

        // --- DRAW QUEUE VISUALIZER ---
        if (queuePanelBg) {
            // 1. Draw Stats Header
            window.draw(txtQueueStats);

            // 2. Draw Items
            float startY = queuePanelBg->getPosition().y + 45; // Below Header
            float startX = queuePanelBg->getPosition().x + 10;

            int count = 0;
            for (int i = queueScrollIndex; i < queueItems.size(); i++) {
                if (count >= maxVisibleQueueItems) break;

                // A. Colored Company Line (Vertical)
                sf::RectangleShape line(sf::Vector2f(3.0f, 16.0f));
                line.setPosition(startX, startY + 2);
                line.setFillColor(queueItems[i].color);
                window.draw(line);

                // B. Voyage Info Text
                sf::Text itemText;
                itemText.setFont(font);
                itemText.setCharacterSize(11);
                itemText.setFillColor(sf::Color::White);
                itemText.setPosition(startX + 10, startY);
                itemText.setString(queueItems[i].text);
                window.draw(itemText);

                startY += 22; // Row Height
                count++;
            }
        }
    }

    // ==========================================
    //              BOTTOM PANEL FUNCTIONS (Standard)
    // ==========================================
    void initBottomPanel(float screenW, float screenH)
    {
        float bH = 50;
        float yPos = screenH - bH - 10;
        statsBar = make_shared<CutRectangleShape>(sf::Vector2f(800, 35), 15.0f); statsBar->setPosition((screenW / 2) - 400, yPos - 25);
        statsBar->setFillColor(sf::Color(0, 20, 30, 200)); statsBar->setOutlineThickness(1); statsBar->setOutlineColor(GuiTheme::BorderBlue);
        bottomBar = make_shared<CutRectangleShape>(sf::Vector2f(screenW - 60, bH), 20.0f); bottomBar->setPosition(30, yPos);
        bottomBar->setFillColor(sf::Color(0, 10, 20, 230)); bottomBar->setOutlineThickness(2); bottomBar->setOutlineColor(GuiTheme::ActiveCyan);

        auto setupText = [&](sf::Text& t, string s, float x, float y, int size) { t.setFont(font); t.setString(s); t.setPosition(x, y); t.setCharacterSize(size); t.setFillColor(GuiTheme::TextWhite); };
        float midX = screenW / 2; float statY = yPos - 20;
        setupText(lblActiveShips, "SHIPS: 0", midX - 300, statY, 14); setupText(lblOceanCov, "COVERAGE: 0%", midX - 100, statY, 14);
        setupText(lblNetStatus, "STATUS: OPTIMAL", midX + 100, statY, 14); setupText(lblTotalCost, "COST: $0", midX + 300, statY, 14);
        setupText(lblDate, "Loading Date...", 60, yPos + 15, 16); lblDate.setFillColor(GuiTheme::ActiveCyan); setupText(lblFPS, "FPS: 60", screenW - 120, yPos + 15, 14);

        btnSpeedDown = make_shared<RoundedRectangleShape>(sf::Vector2f(30, 30), 5); btnSpeedDown->setPosition(midX - 80, yPos + 10);
        btnSpeedDown->setFillColor(sf::Color(0, 50, 80)); btnSpeedDown->setOutlineColor(GuiTheme::ActiveCyan); btnSpeedDown->setOutlineThickness(1);
        txtMinus.setFont(font); txtMinus.setString("-"); txtMinus.setCharacterSize(24); txtMinus.setFillColor(sf::Color::White);
        sf::FloatRect minusBounds = txtMinus.getLocalBounds(); txtMinus.setOrigin(minusBounds.left + minusBounds.width / 2.0f, minusBounds.top + minusBounds.height / 2.0f); txtMinus.setPosition(midX - 65, yPos + 25);

        btnSpeedUp = make_shared<RoundedRectangleShape>(sf::Vector2f(30, 30), 5); btnSpeedUp->setPosition(midX + 50, yPos + 10);
        btnSpeedUp->setFillColor(sf::Color(0, 50, 80)); btnSpeedUp->setOutlineColor(GuiTheme::ActiveCyan); btnSpeedUp->setOutlineThickness(1);
        txtPlus.setFont(font); txtPlus.setString("+"); txtPlus.setCharacterSize(22); txtPlus.setFillColor(sf::Color::White);
        sf::FloatRect plusBounds = txtPlus.getLocalBounds(); txtPlus.setOrigin(plusBounds.left + plusBounds.width / 2.0f, plusBounds.top + plusBounds.height / 2.0f); txtPlus.setPosition(midX + 65, yPos + 25);

        setupText(lblSpeed, "SPEED: 1X", midX, yPos + 15, 16); lblSpeed.setStyle(sf::Text::Bold); updateSpeedLabel();

        lblHoverDetail.setFont(font);
        lblHoverDetail.setCharacterSize(14);
        lblHoverDetail.setFillColor(sf::Color::Cyan);
        lblHoverDetail.setOutlineColor(sf::Color::Black);
        lblHoverDetail.setOutlineThickness(1);

        hoverBg.setFillColor(sf::Color(10, 10, 15, 230)); // Dark semi-transparent
        hoverBg.setOutlineThickness(1);
        hoverBg.setOutlineColor(sf::Color::Cyan);
    }

    void handleEventBottomPanel(sf::Event& event, const sf::RenderWindow& window)
    {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            if (btnSpeedDown && btnSpeedDown->checkHover(*btnSpeedDown, window)) { if (speedIndex > 0) speedIndex--; updateSpeedLabel(); }
            if (btnSpeedUp && btnSpeedUp->checkHover(*btnSpeedUp, window)) { if (speedIndex < 6) speedIndex++; updateSpeedLabel(); }
        }
    }

    void updateBottomPanel(const sf::RenderWindow& window, string currentDate)
    {
        if (btnSpeedDown) { if (btnSpeedDown->checkHover(*btnSpeedDown, window)) btnSpeedDown->setOutlineColor(sf::Color::White); else btnSpeedDown->setOutlineColor(GuiTheme::ActiveCyan); }
        if (btnSpeedUp) { if (btnSpeedUp->checkHover(*btnSpeedUp, window)) btnSpeedUp->setOutlineColor(sf::Color::White); else btnSpeedUp->setOutlineColor(GuiTheme::ActiveCyan); }
        lblDate.setString(currentDate);
        float dt = fpsClock.restart().asSeconds(); fpsTimer += dt; frameCount++; if (fpsTimer >= 1.0f) { lblFPS.setString("FPS: " + to_string(frameCount)); frameCount = 0; fpsTimer = 0; }
        
        // [NEW] Hover Detail alignment
        if (!lblHoverDetail.getString().isEmpty()) {
            lblHoverDetail.setFillColor(sf::Color(0, 255, 255, 255)); // Solid Cyan
            sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            
            sf::FloatRect textBounds = lblHoverDetail.getLocalBounds();
            lblHoverDetail.setOrigin(0, 0); // Reset origin
            
            float boxW = textBounds.width + 20;
            float boxH = textBounds.height + 15;
            hoverBg.setSize(sf::Vector2f(boxW, boxH));
            hoverBg.setOrigin(0, 0);
            
            // Position near mouse, offset slightly to bottom-right
            float xPos = m.x + 15;
            float yPos = m.y + 15;
            
            hoverBg.setPosition(xPos, yPos);
            lblHoverDetail.setPosition(xPos + 10, yPos + 5);
        }
    }

    void drawBottomPanel(sf::RenderWindow& window)
    {
        if (statsBar) window.draw(*statsBar); if (bottomBar) window.draw(*bottomBar);
        window.draw(lblActiveShips); window.draw(lblOceanCov); window.draw(lblNetStatus); window.draw(lblTotalCost);
        window.draw(lblDate); window.draw(lblFPS); window.draw(lblSpeed);
        if (btnSpeedDown) window.draw(*btnSpeedDown); if (btnSpeedUp) window.draw(*btnSpeedUp);
        window.draw(txtMinus); window.draw(txtPlus);
        if (!lblHoverDetail.getString().isEmpty()) {
            window.draw(hoverBg);
            window.draw(lblHoverDetail);
        }
    }

public:
    void setInputDestination(string name) { if (inputDest) inputDest->setString(name); }

    void initialize(float screenW, float screenH, Vector<string> portList, Vector<string> companyList)
    {
        if (!font.loadFromFile("Font/arial.ttf")) cout << "Error loading font" << endl;
        allPorts = portList; allCompanies = companyList;
        decorations.clear(); labels.clear();
        initLeftPanel(30, 100);
        initRightPanel(screenW, 100);
        initBottomPanel(screenW, screenH);
    }

    void handleEvent(sf::Event& event, const sf::RenderWindow& window)
    {
        handleEventLeftPanel(event, window);
        handleEventRightPanel(event, window);
        handleEventBottomPanel(event, window);
    }

    void update(const sf::RenderWindow& window, string currentDate, float deltaTime)
    {
        updateLeftPanel(window);
        updateRightPanel(window, deltaTime);
        updateBottomPanel(window, currentDate);
    }

    void draw(sf::RenderWindow& window)
    {
        for (const auto& d : decorations) window.draw(*d);
        for (const auto& t : labels) window.draw(t);
        drawLeftPanel(window);
        drawRightPanel(window);
        drawBottomPanel(window);
    }

    float getCurrentSpeed() { return speedValues[speedIndex]; }

    // --- NEW: SETTER FOR TOTAL REVENUE ---
    void setTotalRevenue(long long revenue) {
        string sCost = to_string(revenue);
        int n = sCost.length() - 3;
        while (n > 0) {
            sCost.insert(n, ",");
            n -= 3;
        }
        lblTotalCost.setString("REVENUE: $" + sCost);
    }

    // --- NEW: SETTER FOR OCEAN COVERAGE ---
    void setOceanCoverage(float percentage) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(1) << percentage;
        lblOceanCov.setString("COVERAGE: " + ss.str() + "%");
    }
    void setTotalShips(int ships) {
        lblActiveShips.setString("Total Ships: " + to_string(ships));
    }

    void setHoverDetail(string msg) {
        lblHoverDetail.setString(msg);
        // Position logic moved to updateBottomPanel to track mouse dynamically!
    }

    void setStats(int ships, int coverage, string status, long cost)
    {
        string sShips = to_string(ships);
        lblActiveShips.setString("SHIPS: " + sShips);
        // Ensure consistency if someone uses the old function
        setOceanCoverage((float)coverage);
        lblNetStatus.setString("STATUS: " + status);
        // Note: 'cost' here is usually for trip cost, not revenue. 
        // Use setTotalRevenue for the main revenue display.
    }

    // --- FIX: Reset Panel now clears Queue ---
    void resetRightPanel() {
        txtSeqBody.setString("Waiting for route...");
        txtCostBody.setString("$ 0");
        txtCompanyBody.setString("-");
        txtWeatherBody.setString("No active alerts.");
        txtSeqBody.setFillColor(sf::Color(150, 150, 150));

        queueItems.clear();
        queueScrollIndex = 0;
        txtQueueStats.setString("Queue: Idle | Waiting: 0");
        txtQueueStats.setFillColor(sf::Color::Yellow);
    }

    void setTripInfo(string company, float totalCost, long long totalMinutes)
    {
        txtCompanyBody.setString(company);
        std::stringstream ss; ss << std::fixed << std::setprecision(0) << totalCost;
        string sCost = ss.str(); int n = sCost.length() - 3; while (n > 0) { sCost.insert(n, ","); n -= 3; }
        txtCostBody.setString("$ " + sCost);
        int days = totalMinutes / (24 * 60); int hours = (totalMinutes % (24 * 60)) / 60;
        string duration = to_string(days) + " Days, " + to_string(hours) + " Hours";
        txtCompanyBody.setString(company + "\nEst. Time: " + duration);
    }

    void setRouteDetails(Vector<string> steps)
    {
        string output = "";
        for (size_t i = 0; i < steps.size() && i < 7; i++) {
            if (i == 0) output += "[START] " + steps[i] + "\n";
            else if (i == steps.size() - 1) output += "[END] " + steps[i] + "\n";
            else output += "  |  " + steps[i] + "\n";
        }
        if (steps.size() > 7) output += "... (" + to_string(steps.size() - 7) + " more)";
        txtSeqBody.setString(output); txtSeqBody.setFillColor(sf::Color::White);
    }

    // --- NEW: QUEUE VISUALIZER SETTER ---
    void updateQueueVisuals(Vector<QueueVisualItem> items, string originName) {
        queueItems = items;
        queueScrollIndex = 0; // Reset scroll on new data

        if (originName.empty()) {
            txtQueueStats.setString("Select Origin Port.");
            txtQueueStats.setFillColor(sf::Color(150, 150, 150));
            return;
        }

        string stats = "Port: " + originName + " | Total: " + to_string(items.size());
        txtQueueStats.setString(stats);

        if (items.size() < 3) txtQueueStats.setFillColor(sf::Color::Green);
        else if (items.size() < 6) txtQueueStats.setFillColor(sf::Color::Yellow);
        else txtQueueStats.setFillColor(sf::Color::Red);
    }

    void updateLog(string msg) { messageQueue.push_back(msg); }

    RouteData getFormData()
    {
        RouteData data;
        data.clicked = true;
        data.origin = inputOrigin->getString();
        data.destination = inputDest->getString();
        data.date = inputDate->getString();
        data.avoidPorts = selectedAvoidPorts;
        data.selectedCompanies = selectedCompanies;
        data.avoidWeather = weatherToggle->isOn;
        data.maxCost = inputMaxCost->getString();
        data.minCost = inputMinCost->getString();
        data.maxTime = inputMaxTime->getString();
        data.minTime = inputMinTime->getString();
        data.selectedSortOption = selectedOption;
        return data;
    }

    RouteData isConfirmTrigger(sf::Event& event, const sf::RenderWindow& window)
    {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            if (btnConfirm && btnConfirm->getGlobalBounds().contains(m)) return getFormData();
        }
        return RouteData();
    }

    RouteData isShowTrigger(sf::Event& event, const sf::RenderWindow& window)
    {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            if (btnShowRoute && btnShowRoute->getGlobalBounds().contains(m)) return getFormData();
        }
        return RouteData();
    }
};
