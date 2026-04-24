#pragma once
#include "Uthil.h" 
#include <SFML/Graphics.hpp>
#include <fstream>
#include <cmath>
#include <string>
#include <iostream>

using namespace sf;

// CHANGED: Default type is now char (1 byte) instead of int (4 bytes)
template <typename T = char>
class Grid
{
private:
    int m_width;
    int m_height;
    float m_cellSize;
    Vector2f m_origin;
    T* m_gridArray; // This will now be an array of chars

    int m_selectedType;
    bool m_isGuiOpen;
    float m_animState;

    RectangleShape m_guiPanel;
    RectangleShape m_toggleButton;
    RectangleShape m_colorButtons[4];
    RectangleShape m_saveButton;

    // --- Slider Variables ---
    RectangleShape m_sliderBar;
    RectangleShape m_sliderHandle;
    bool m_isDraggingSlider;
    int m_brushSize;
    Text m_brushText;

    // --- Port Input Variables ---
    bool m_isInputActive;
    std::string m_inputString;
    Vector2i m_pendingPortCell;
    RectangleShape m_inputBox;
    Text m_inputText;
    Text m_promptText;

    // GUI Text
    Font m_font;
    Text m_saveText;
    Text m_headerText;
    Text m_typeLabels[4];
    bool m_hasFont;

    bool m_wasMousePressed;

public:
    Grid(int width, int height, float cellSize = 10.0f, Vector2f origin = Vector2f(0, 0))
        : m_width(width), m_height(height), m_cellSize(cellSize), m_origin(origin),
        m_selectedType(1), m_isGuiOpen(true), m_animState(1.0f), m_wasMousePressed(false), m_hasFont(false),
        m_isDraggingSlider(false), m_brushSize(1),
        m_isInputActive(false)
    {
        m_gridArray = new T[m_width * m_height];

        // 1. Initialize to 0 (Water)
        for (int i = 0; i < m_width * m_height; ++i)
            m_gridArray[i] = 0;

        // 2. Try Load Font
        const char* fontPaths[] = {
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/System/Library/Fonts/Helvetica.ttc" };

        for (const char* path : fontPaths)
        {
            if (m_font.loadFromFile(path))
            {
                m_hasFont = true;
                break;
            }
        }

        SetupGUI();

        // 3. Auto-Load Grid if file exists
        LoadGridFromFile("grid_data.txt");
    }

    ~Grid()
    {
        delete[] m_gridArray;
    }

    // --- Core Grid Logic ---

    Vector2i WorldToCell(Vector2f worldPosition) const
    {
        float x = (worldPosition.x - m_origin.x) / m_cellSize;
        float y = (worldPosition.y - m_origin.y) / m_cellSize;
        return Vector2i(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)));
    }

    Vector2f CellToWorld(Vector2i cellPosition) const
    {
        return Vector2f((cellPosition.x * m_cellSize) + m_origin.x,
            (cellPosition.y * m_cellSize) + m_origin.y);
    }

    Vector2f CellToCenter(Vector2i cell) const
    {
        float worldX = m_origin.x + cell.x * m_cellSize;
        float worldY = m_origin.y + cell.y * m_cellSize;

        worldX += m_cellSize * 0.5f;
        worldY += m_cellSize * 0.5f;

        return Vector2f(worldX, worldY);
    }

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }

    bool IsValid(int x, int y) const
    {
        return (x >= 0 && x < m_width && y >= 0 && y < m_height);
    }

    void SetValue(int x, int y, int value) // Keep input as int for ease
    {
        if (IsValid(x, y))
            m_gridArray[y * m_width + x] = static_cast<T>(value);
    }

    int GetValue(int x, int y) const // Return int for ease
    {
        if (IsValid(x, y))
            return static_cast<int>(m_gridArray[y * m_width + x]);
        return 0;
    }

    // --- File IO ---

    void SaveGridToFile(const std::string& filename)
    {
        std::ofstream outFile(filename);
        if (outFile.is_open())
        {
            std::cout << "Saving Map..." << std::endl;
            for (int y = 0; y < m_height; ++y)
            {
                for (int x = 0; x < m_width; ++x)
                {
                    // CHANGED: Cast to int so it writes "0" "1" etc.
                    // If we don't cast, it tries to write ASCII char 0 (NULL) which is invisible.
                    outFile << static_cast<int>(m_gridArray[y * m_width + x]) << " ";
                }
                outFile << "\n";
            }
            outFile.close();
            std::cout << "Saved to " << filename << std::endl;
        }
    }

    void LoadGridFromFile(const std::string& filename)
    {
        std::ifstream inFile(filename);
        if (inFile.is_open())
        {
            std::cout << "Loading grid from " << filename << "..." << std::endl;

            // CHANGED: We use a temporary integer to read from file.
            // This ensures "0", "1", "2" are read as numbers, not characters.
            int tempVal = 0;

            for (int y = 0; y < m_height; ++y)
            {
                for (int x = 0; x < m_width; ++x)
                {
                    if (inFile.eof()) break;

                    inFile >> tempVal;
                    // Safely store the int value into our char array
                    m_gridArray[y * m_width + x] = static_cast<T>(tempVal);
                }
            }
            inFile.close();
            std::cout << "Load Complete!" << std::endl;
        }
    }

    // --- Save Port Data ---
    void AppendPortToFile(const std::string& portName, int x, int y)
    {
        std::ofstream outFile("PortCords.txt", std::ios::app);
        if (outFile.is_open())
        {
            outFile << portName << " " << x << " " << y << "\n";
            outFile.close();
            std::cout << "Port Saved: " << portName << " at " << x << "," << y << std::endl;
        }
    }

    // --- Visuals ---

    Color GetColorForType(int type)
    {
        switch (type)
        {
        case 0: return Color(0, 100, 255, 150);   // Water
        case 1: return Color(34, 139, 34, 150);   // Land
        case 2: return Color(255, 140, 0, 150);   // Port (Orange)
        case 3: return Color(80, 80, 90, 150);    // Storm
        default: return Color(255, 255, 255, 50);
        }
    }

    std::string GetNameForType(int type)
    {
        switch (type)
        {
        case 0: return "Water";
        case 1: return "Land";
        case 2: return "Port";
        case 3: return "Storm";
        default: return "Unknown";
        }
    }

    // --- GUI Setup ---

    void SetupGUI()
    {
        m_guiPanel.setSize(Vector2f(140, 280));
        m_guiPanel.setFillColor(Color(40, 44, 52, 240));
        m_guiPanel.setOutlineThickness(2);
        m_guiPanel.setOutlineColor(Color(100, 100, 100));

        m_toggleButton.setSize(Vector2f(25, 40));
        m_toggleButton.setFillColor(Color(200, 50, 50));
        m_toggleButton.setOutlineThickness(1);
        m_toggleButton.setOutlineColor(Color::Black);

        if (!m_hasFont) {
            std::cout << "WARNING: No font found (Arial, Segoe UI, etc). Text will NOT show." << std::endl;
        }

        if (m_hasFont)
        {
            m_headerText.setFont(m_font);
            m_headerText.setString("MAP EDITOR");
            m_headerText.setCharacterSize(14);
            m_headerText.setFillColor(Color(200, 200, 200));
            m_headerText.setStyle(Text::Bold);
        }

        for (int i = 0; i < 4; i++)
        {
            m_colorButtons[i].setSize(Vector2f(25, 25));
            m_colorButtons[i].setOutlineThickness(1);
            m_colorButtons[i].setOutlineColor(Color::Black);
            Color c = GetColorForType(i);
            c.a = 255;
            m_colorButtons[i].setFillColor(c);

            if (m_hasFont)
            {
                m_typeLabels[i].setFont(m_font);
                m_typeLabels[i].setString(GetNameForType(i));
                m_typeLabels[i].setCharacterSize(12);
                m_typeLabels[i].setFillColor(Color::White);
            }
        }

        m_sliderBar.setSize(Vector2f(100, 4));
        m_sliderBar.setFillColor(Color(150, 150, 150));
        m_sliderHandle.setSize(Vector2f(10, 15));
        m_sliderHandle.setFillColor(Color::White);
        m_sliderHandle.setOutlineColor(Color::Black);
        m_sliderHandle.setOutlineThickness(1);

        if (m_hasFont)
        {
            m_brushText.setFont(m_font);
            m_brushText.setString("Brush: 1");
            m_brushText.setCharacterSize(12);
            m_brushText.setFillColor(Color::White);
        }

        m_saveButton.setSize(Vector2f(120, 30));
        m_saveButton.setFillColor(Color(70, 130, 180));
        m_saveButton.setOutlineColor(Color::White);
        m_saveButton.setOutlineThickness(1);

        if (m_hasFont)
        {
            m_saveText.setFont(m_font);
            m_saveText.setString("SAVE MAP");
            m_saveText.setCharacterSize(13);
            m_saveText.setFillColor(Color::White);
            m_saveText.setStyle(Text::Bold);
        }

        // --- Input Popup Setup ---
        m_inputBox.setSize(Vector2f(300, 120));
        m_inputBox.setFillColor(Color(50, 50, 50, 250));
        m_inputBox.setOutlineColor(Color::White);
        m_inputBox.setOutlineThickness(2);

        if (m_hasFont)
        {
            m_promptText.setFont(m_font);
            m_promptText.setString("Enter Port Name:");
            m_promptText.setCharacterSize(18);
            m_promptText.setFillColor(Color::Yellow);

            m_inputText.setFont(m_font);
            m_inputText.setString("");
            m_inputText.setCharacterSize(20);
            m_inputText.setFillColor(Color::White);
        }
    }

    // --- HANDLE EVENT ---
    void HandleInput(Event& event)
    {
        if (!m_isInputActive) return;

        if (event.type == Event::TextEntered)
        {
            if (event.text.unicode < 128)
            {
                if (event.text.unicode == 8) // Backspace
                {
                    if (!m_inputString.empty())
                        m_inputString.pop_back();
                }
                else if (event.text.unicode == 13 || event.text.unicode == 10) // Enter
                {
                    if (!m_inputString.empty()) {
                        AppendPortToFile(m_inputString, m_pendingPortCell.x, m_pendingPortCell.y);
                        SetValue(m_pendingPortCell.x, m_pendingPortCell.y, 2);
                    }
                    else {
                        std::cout << "Cancelled (Empty Name)" << std::endl;
                    }
                    m_isInputActive = false;
                }
                else
                {
                    m_inputString += static_cast<char>(event.text.unicode);
                }
            }
        }
    }

    // --- Update Logic ---

    void Update(RenderWindow& window, float dt = 0.016f)
    {
        if (m_isInputActive)
        {
            View currentView = window.getDefaultView();
            Vector2f center = currentView.getCenter();
            m_inputBox.setOrigin(m_inputBox.getSize() / 2.0f);
            m_inputBox.setPosition(center);

            if (m_hasFont) {
                m_promptText.setPosition(center.x - 130, center.y - 40);
                m_inputText.setString(m_inputString + "_");
                m_inputText.setPosition(center.x - 130, center.y);
            }
            return;
        }

        // 1. Coordinates
        View gameView = window.getView();
        Vector2f mouseWorld = window.mapPixelToCoords(Mouse::getPosition(window), gameView);
        View guiView = window.getDefaultView();
        Vector2f mouseGui = window.mapPixelToCoords(Mouse::getPosition(window), guiView);

        // 2. Animation
        float targetState = m_isGuiOpen ? 1.0f : 0.0f;
        m_animState += (targetState - m_animState) * 8.0f * dt;

        // 3. GUI Positioning
        Vector2f viewSize = guiView.getSize();
        float panelW = m_guiPanel.getSize().x;
        float startX = viewSize.x;
        float endX = viewSize.x - panelW - 10;
        float currentX = startX + (endX - startX) * m_animState;
        float currentY = 10;

        m_guiPanel.setPosition(currentX, currentY);
        m_toggleButton.setPosition(currentX - 25, currentY + 10);
        float contentX = currentX + 10;
        float contentY = currentY + 10;

        if (m_hasFont) m_headerText.setPosition(contentX + 15, contentY);

        float buttonY = contentY + 30;
        for (int i = 0; i < 4; i++) {
            m_colorButtons[i].setPosition(contentX, buttonY);
            if (m_hasFont) m_typeLabels[i].setPosition(contentX + 35, buttonY + 4);

            if (i == m_selectedType) {
                m_colorButtons[i].setOutlineColor(Color::White);
                m_colorButtons[i].setOutlineThickness(2);
            }
            else {
                m_colorButtons[i].setOutlineColor(Color::Black);
                m_colorButtons[i].setOutlineThickness(1);
            }
            buttonY += 35;
        }

        float sliderY = buttonY + 15;
        m_sliderBar.setPosition(contentX + 10, sliderY + 10);
        float percentage = (m_brushSize - 1) / 4.0f;
        float barWidth = m_sliderBar.getSize().x;
        m_sliderHandle.setPosition((contentX + 10) + (percentage * barWidth) - 5, sliderY + 5);
        if (m_hasFont) {
            m_brushText.setPosition(contentX + 10, sliderY - 10);
            m_brushText.setString("Brush: " + std::to_string(m_brushSize));
        }

        float saveY = sliderY + 40;
        m_saveButton.setPosition(contentX, saveY);
        FloatRect textRect = m_saveText.getLocalBounds();
        m_saveText.setOrigin(textRect.left + textRect.width / 2.0f, textRect.top + textRect.height / 2.0f);
        m_saveText.setPosition(contentX + 60, saveY + 15);

        // 4. Input Logic
        bool leftDown = Mouse::isButtonPressed(Mouse::Right);
        bool mouseOverGUI = m_isGuiOpen && m_guiPanel.getGlobalBounds().contains(mouseGui);
        bool mouseOverToggle = m_toggleButton.getGlobalBounds().contains(mouseGui);

        // Slider Dragging
        if (leftDown && mouseOverGUI) {
            FloatRect sliderHitbox = m_sliderBar.getGlobalBounds();
            sliderHitbox.height += 20; sliderHitbox.top -= 10;
            if (sliderHitbox.contains(mouseGui) || m_isDraggingSlider) {
                m_isDraggingSlider = true;
                float relX = mouseGui.x - m_sliderBar.getPosition().x;
                float pct = relX / m_sliderBar.getSize().x;
                if (pct < 0) pct = 0; if (pct > 1) pct = 1;
                m_brushSize = 1 + static_cast<int>(pct * 4.99f);
            }
        }
        else {
            m_isDraggingSlider = false;
        }

        // GUI Clicks
        if (leftDown && !m_wasMousePressed && !m_isDraggingSlider) {
            if (mouseOverToggle) m_isGuiOpen = !m_isGuiOpen;
            else if (mouseOverGUI) {
                for (int i = 0; i < 4; i++) {
                    if (m_colorButtons[i].getGlobalBounds().contains(mouseGui))
                        m_selectedType = i;
                }
                if (m_saveButton.getGlobalBounds().contains(mouseGui)) {
                    SaveGridToFile("grid_data.txt");
                    m_saveButton.setFillColor(Color::White); // Blink effect
                }
            }
        }
        else if (!leftDown) {
            m_saveButton.setFillColor(Color(70, 130, 180));
        }

        // --- PAINTING LOGIC ---
        bool canPaint = leftDown && !mouseOverGUI && !mouseOverToggle && !m_isDraggingSlider;

        if (canPaint)
        {
            Vector2i cell = WorldToCell(mouseWorld);

            // ** CASE 1: PORT TOOL (Type 2) - Single Click Only **
            if (m_selectedType == 2)
            {
                if (!m_wasMousePressed)
                {
                    if (IsValid(cell.x, cell.y))
                    {
                        std::cout << "INPUT MODE ACTIVATED. Please type name and press Enter." << std::endl;
                        m_isInputActive = true;
                        m_pendingPortCell = cell;
                        m_inputString = "";
                    }
                }
            }
            // ** CASE 2: NORMAL TOOLS - Continuous Paint **
            else
            {
                int offset = m_brushSize - 1;
                for (int bx = cell.x - offset; bx <= cell.x + offset; bx++) {
                    for (int by = cell.y - offset; by <= cell.y + offset; by++) {
                        SetValue(bx, by, m_selectedType);
                    }
                }
            }
        }

        m_wasMousePressed = leftDown;
    }

    void Draw(RenderWindow& window, const View& gameView)
    {
        window.setView(gameView);
        RectangleShape cellShape(Vector2f(m_cellSize, m_cellSize));
        Vector2f center = gameView.getCenter();
        Vector2f size = gameView.getSize();

        int startX = static_cast<int>((center.x - size.x / 2 - m_origin.x) / m_cellSize) - 1;
        int endX = static_cast<int>((center.x + size.x / 2 - m_origin.x) / m_cellSize) + 2;
        int startY = static_cast<int>((center.y - size.y / 2 - m_origin.y) / m_cellSize) - 1;
        int endY = static_cast<int>((center.y + size.y / 2 - m_origin.y) / m_cellSize) + 2;

        if (startX < 0) startX = 0; if (startY < 0) startY = 0;
        if (endX > m_width) endX = m_width; if (endY > m_height) endY = m_height;

        for (int x = startX; x < endX; x++) {
            for (int y = startY; y < endY; y++) {
                int val = GetValue(x, y);
                if (val == 0) continue;
                cellShape.setPosition(CellToWorld(Vector2i(x, y)));
                cellShape.setFillColor(GetColorForType(val));
                window.draw(cellShape);
            }
        }

        window.setView(window.getDefaultView());
        window.draw(m_toggleButton);

        if (m_animState > 0.01f) {
            window.draw(m_guiPanel);
            if (m_hasFont) window.draw(m_headerText);
            for (int i = 0; i < 4; i++) {
                window.draw(m_colorButtons[i]);
                if (m_hasFont) window.draw(m_typeLabels[i]);
            }
            window.draw(m_sliderBar);
            window.draw(m_sliderHandle);
            if (m_hasFont) window.draw(m_brushText);
            window.draw(m_saveButton);
            if (m_hasFont) window.draw(m_saveText);
        }

        if (m_isInputActive)
        {
            window.draw(m_inputBox);
            if (m_hasFont) {
                window.draw(m_promptText);
                window.draw(m_inputText);
            }
        }

        window.setView(gameView);
    }
};