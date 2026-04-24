#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <algorithm>
#include <array>
#include "linklist.h"
#include "Functions.h"
#include <numeric>

using namespace sf;
using namespace std;
enum class InputType
{
    Text,    // Letters, numbers, symbols
    Integer, // 0-9 only
    Decimal  // 0-9 and one dot (.)
};
class Widget
{
public:
    bool isVisible = true;
    bool isEnabled = true;

    template <typename T>
    bool checkHover(const T &s, const RenderWindow &w)
    {
        return s.getGlobalBounds().contains(w.mapPixelToCoords(Mouse::getPosition(w), w.getDefaultView()));
    }
    bool checkClick() { return Mouse::isButtonPressed(Mouse::Left); }

    template <typename T>
    void centerOrigin(T &object)
    {
        FloatRect bounds = object.getLocalBounds();
        object.setOrigin(bounds.width / 2.f, bounds.height / 2.f);
    }
};

class RoundedRectangleShape : public Shape, public Widget
{
public:
    RoundedRectangleShape(const Vector2f &size = Vector2f(0, 0), float radius = 0, unsigned int cornerPointCount = 90)
        : m_size(size), m_cornerPointCount(cornerPointCount)
    {
        m_radii.fill(radius);
        refreshLayout();
        update();
        originalColor = Color::White;
    }

    void setSize(const Vector2f &size)
    {
        m_size = size;
        update();
    }

    void setCornersRadius(float radius)
    {
        m_radii.fill(radius);
        refreshLayout();
        update();
    }

    void setCornersRadius(float topLeft, float topRight, float bottomRight, float bottomLeft)
    {
        m_radii[3] = topLeft;
        m_radii[0] = topRight;
        m_radii[1] = bottomRight;
        m_radii[2] = bottomLeft;
        refreshLayout();
        update();
    }

    void setTopLeftRadius(float r)
    {
        m_radii[3] = r;
        refreshLayout();
        update();
    }
    void setTopRightRadius(float r)
    {
        m_radii[0] = r;
        refreshLayout();
        update();
    }
    void setBottomRightRadius(float r)
    {
        m_radii[1] = r;
        refreshLayout();
        update();
    }
    void setBottomLeftRadius(float r)
    {
        m_radii[2] = r;
        refreshLayout();
        update();
    }

    void setFillColor(const Color &color)
    {
        Shape::setFillColor(color);
        originalColor = color;
    }

    void setFillTranspiracy(const int alpha)
    {
        Color c = originalColor;
        c.a = alpha;
        setFillColor(c);
    }
    void setFillTranspiracy(const float alpha)
    {
        setFillTranspiracy(static_cast<int>(alpha * 255));
    }

    void setTransparency(int fillAlpha, int outlineAlpha)
    {
        Color c = originalColor;
        c.a = static_cast<Uint8>(std::clamp(fillAlpha, 0, 255));
        Shape::setFillColor(c);
        Color o = getOutlineColor();
        o.a = static_cast<Uint8>(std::clamp(outlineAlpha, 0, 255));
        setOutlineColor(o);
    }

    void setOutlineTransparency(float alpha)
    {
        Color c = getOutlineColor();
        c.a = alpha * 255;
        setOutlineColor(c);
    }

    void setTransparency(float fillAlpha, float outlineAlpha)
    {
        setTransparency(static_cast<int>(fillAlpha * 255.f), static_cast<int>(outlineAlpha * 255.f));
    }

    void enableFakeAA()
    {
        setOutlineThickness(1.5f);
        Color c = getFillColor();
        c.a = 150;
        setOutlineColor(c);
    }

    const Vector2f &getSize() const { return m_size; }

    void logicUpdate(const RenderWindow &window)
    {
        if (!isEnabled)
            return;
        if (checkHover(*this, window))
        {
            Color hoverColor = originalColor;
            hoverColor.r = std::max(0, originalColor.r - 40);
            hoverColor.g = std::max(0, originalColor.g - 40);
            hoverColor.b = std::max(0, originalColor.b - 40);
            Shape::setFillColor(hoverColor);

            if (checkClick())
            {
                Color clickColor = Color::Green;
                clickColor.a = originalColor.a;
                Shape::setFillColor(clickColor);
            }
        }
        else
        {
            Shape::setFillColor(originalColor);
        }
    }

    virtual std::size_t getPointCount() const { return m_totalPoints; }

    virtual Vector2f getPoint(std::size_t index) const
    {
        unsigned int centerIndex = 0;
        unsigned int localIndex = index;

        if (index < m_pointsPerCorner[0])
        {
            centerIndex = 0;
            localIndex = index;
        }
        else if (index < m_pointsPerCorner[0] + m_pointsPerCorner[1])
        {
            centerIndex = 1;
            localIndex = index - m_pointsPerCorner[0];
        }
        else if (index < m_pointsPerCorner[0] + m_pointsPerCorner[1] + m_pointsPerCorner[2])
        {
            centerIndex = 2;
            localIndex = index - (m_pointsPerCorner[0] + m_pointsPerCorner[1]);
        }
        else
        {
            centerIndex = 3;
            localIndex = index - (m_pointsPerCorner[0] + m_pointsPerCorner[1] + m_pointsPerCorner[2]);
        }

        float r = m_radii[centerIndex];

        if (r > m_size.x / 2.f)
            r = m_size.x / 2.f;
        if (r > m_size.y / 2.f)
            r = m_size.y / 2.f;

        if (r <= 0.1f)
        {
            switch (centerIndex)
            {
            case 0:
                return Vector2f(m_size.x, 0);
            case 1:
                return Vector2f(m_size.x, m_size.y);
            case 2:
                return Vector2f(0, m_size.y);
            case 3:
                return Vector2f(0, 0);
            }
        }

        float deltaAngle = 90.0f / (m_pointsPerCorner[centerIndex] - 1);
        Vector2f center;
        float angle = 0;

        switch (centerIndex)
        {
        case 0:
            center.x = m_size.x - r;
            center.y = r;
            angle = deltaAngle * localIndex + 270;
            break;
        case 1:
            center.x = m_size.x - r;
            center.y = m_size.y - r;
            angle = deltaAngle * localIndex;
            break;
        case 2:
            center.x = r;
            center.y = m_size.y - r;
            angle = deltaAngle * localIndex + 90;
            break;
        case 3:
            center.x = r;
            center.y = r;
            angle = deltaAngle * localIndex + 180;
            break;
        }

        float pi = 3.141592654f;
        return Vector2f(r * cos(angle * pi / 180) + center.x, r * sin(angle * pi / 180) + center.y);
    }

private:
    void refreshLayout()
    {
        m_totalPoints = 0;
        for (int i = 0; i < 4; ++i)
        {
            if (m_radii[i] <= 0.1f)
                m_pointsPerCorner[i] = 1;
            else
                m_pointsPerCorner[i] = m_cornerPointCount;
            m_totalPoints += m_pointsPerCorner[i];
        }
    }

    Vector2f m_size;
    std::array<float, 4> m_radii;
    unsigned int m_cornerPointCount;
    std::array<unsigned int, 4> m_pointsPerCorner;
    unsigned int m_totalPoints;
    Color originalColor;
};

class CutRectangleShape : public Shape, public Widget
{
public:
    CutRectangleShape(const Vector2f &size = Vector2f(0, 0), float cutSize = 0)
        : m_size(size)
    {
        m_cuts.fill(cutSize);
        refreshLayout();
        update();
        originalColor = Color::White;
    }

    void setSize(const Vector2f &size)
    {
        m_size = size;
        update();
    }

    Vector2f getSize() const { return m_size; }

    void setCornersCut(float cutSize)
    {
        m_cuts.fill(cutSize);
        refreshLayout();
        update();
    }

    void setCornersCut(float topLeft, float topRight, float bottomRight, float bottomLeft)
    {
        m_cuts[3] = topLeft;
        m_cuts[0] = topRight;
        m_cuts[1] = bottomRight;
        m_cuts[2] = bottomLeft;
        refreshLayout();
        update();
    }

    void setFillColor(const Color &color)
    {
        Shape::setFillColor(color);
        originalColor = color;
    }

    void setTransparency(int fillAlpha, int outlineAlpha)
    {
        Color c = originalColor;
        c.a = static_cast<Uint8>(std::clamp(fillAlpha, 0, 255));
        Shape::setFillColor(c);
        Color o = getOutlineColor();
        o.a = static_cast<Uint8>(std::clamp(outlineAlpha, 0, 255));
        setOutlineColor(o);
    }

    void setTransparency(float fillAlpha, float outlineAlpha)
    {
        setTransparency(static_cast<int>(fillAlpha * 255.f), static_cast<int>(outlineAlpha * 255.f));
    }

    void enableFakeAA()
    {
        setOutlineThickness(1.5f);
        Color c = getFillColor();
        c.a = 150;
        setOutlineColor(c);
    }

    void logicUpdate(const RenderWindow &window)
    {
        if (!isEnabled)
            return;
        if (checkHover(*this, window))
        {
            Color hoverColor = originalColor;
            hoverColor.r = std::max(0, originalColor.r - 40);
            hoverColor.g = std::max(0, originalColor.g - 40);
            hoverColor.b = std::max(0, originalColor.b - 40);
            Shape::setFillColor(hoverColor);
            if (checkClick())
            {
                Color clickColor = Color::Green;
                clickColor.a = originalColor.a;
                Shape::setFillColor(clickColor);
            }
        }
        else
        {
            Shape::setFillColor(originalColor);
        }
    }

    virtual std::size_t getPointCount() const { return m_totalPoints; }

    virtual Vector2f getPoint(std::size_t index) const
    {
        unsigned int centerIndex = 0;
        unsigned int localIndex = index;

        if (index < m_pointsPerCorner[0])
        {
            centerIndex = 0;
            localIndex = index;
        }
        else if (index < m_pointsPerCorner[0] + m_pointsPerCorner[1])
        {
            centerIndex = 1;
            localIndex = index - m_pointsPerCorner[0];
        }
        else if (index < m_pointsPerCorner[0] + m_pointsPerCorner[1] + m_pointsPerCorner[2])
        {
            centerIndex = 2;
            localIndex = index - (m_pointsPerCorner[0] + m_pointsPerCorner[1]);
        }
        else
        {
            centerIndex = 3;
            localIndex = index - (m_pointsPerCorner[0] + m_pointsPerCorner[1] + m_pointsPerCorner[2]);
        }

        float cut = m_cuts[centerIndex];
        if (cut <= 0.1f)
        {
            switch (centerIndex)
            {
            case 0:
                return Vector2f(m_size.x, 0);
            case 1:
                return Vector2f(m_size.x, m_size.y);
            case 2:
                return Vector2f(0, m_size.y);
            case 3:
                return Vector2f(0, 0);
            }
        }

        switch (centerIndex)
        {
        case 0:
            return (localIndex == 0) ? Vector2f(m_size.x - cut, 0) : Vector2f(m_size.x, cut);
        case 1:
            return (localIndex == 0) ? Vector2f(m_size.x, m_size.y - cut) : Vector2f(m_size.x - cut, m_size.y);
        case 2:
            return (localIndex == 0) ? Vector2f(cut, m_size.y) : Vector2f(0, m_size.y - cut);
        case 3:
            return (localIndex == 0) ? Vector2f(0, cut) : Vector2f(cut, 0);
        }
        return Vector2f(0, 0);
    }

private:
    void refreshLayout()
    {
        m_totalPoints = 0;
        for (int i = 0; i < 4; ++i)
        {
            if (m_cuts[i] <= 0.1f)
                m_pointsPerCorner[i] = 1;
            else
                m_pointsPerCorner[i] = 2;
            m_totalPoints += m_pointsPerCorner[i];
        }
    }
    Vector2f m_size;
    std::array<float, 4> m_cuts;
    std::array<unsigned int, 4> m_pointsPerCorner;
    unsigned int m_totalPoints;
    Color originalColor;
};

class CircleWidget : public CircleShape, public Widget
{
public:
    CircleWidget(float radius = 0, std::size_t pointCount = 30)
        : CircleShape(radius, pointCount)
    {
        originalColor = Color::White;
    }

    void setFillColor(const Color &color)
    {
        CircleShape::setFillColor(color);
        originalColor = color;
    }

    void setTransparency(int fillAlpha, int outlineAlpha)
    {
        Color c = originalColor;
        c.a = static_cast<Uint8>(std::clamp(fillAlpha, 0, 255));
        CircleShape::setFillColor(c);
        Color o = getOutlineColor();
        o.a = static_cast<Uint8>(std::clamp(outlineAlpha, 0, 255));
        setOutlineColor(o);
    }

    void setTransparency(float fillAlpha, float outlineAlpha)
    {
        setTransparency(static_cast<int>(fillAlpha * 255.f), static_cast<int>(outlineAlpha * 255.f));
    }

    void enableFakeAA()
    {
        setOutlineThickness(1.5f);
        Color c = getFillColor();
        c.a = 150;
        setOutlineColor(c);
    }

    void logicUpdate(const RenderWindow &window)
    {
        if (!isEnabled)
            return;
        if (checkHover(*this, window))
        {
            Color hoverColor = originalColor;
            hoverColor.r = std::max(0, originalColor.r - 40);
            hoverColor.g = std::max(0, originalColor.g - 40);
            hoverColor.b = std::max(0, originalColor.b - 40);
            CircleShape::setFillColor(hoverColor);
            if (checkClick())
            {
                Color clickColor = Color::Green;
                clickColor.a = originalColor.a;
                CircleShape::setFillColor(clickColor);
            }
        }
        else
        {
            CircleShape::setFillColor(originalColor);
        }
    }

private:
    Color originalColor;
};

class TriangleShape : public Shape, public Widget
{
public:
    TriangleShape(const Vector2f &size = Vector2f(0, 0)) : m_size(size)
    {
        update();
        originalColor = Color::White;
    }

    void setSize(const Vector2f &size)
    {
        m_size = size;
        update();
    }
    const Vector2f &getSize() const { return m_size; }

    void setFillColor(const Color &color)
    {
        Shape::setFillColor(color);
        originalColor = color;
    }

    void setTransparency(int fillAlpha, int outlineAlpha)
    {
        Color c = originalColor;
        c.a = static_cast<Uint8>(std::clamp(fillAlpha, 0, 255));
        Shape::setFillColor(c);
        Color o = getOutlineColor();
        o.a = static_cast<Uint8>(std::clamp(outlineAlpha, 0, 255));
        setOutlineColor(o);
    }

    void setTransparency(float fillAlpha, float outlineAlpha)
    {
        setTransparency(static_cast<int>(fillAlpha * 255.f), static_cast<int>(outlineAlpha * 255.f));
    }

    void enableFakeAA()
    {
        setOutlineThickness(1.5f);
        Color c = getFillColor();
        c.a = 150;
        setOutlineColor(c);
    }

    void logicUpdate(const RenderWindow &window)
    {
        if (!isEnabled)
            return;
        if (checkHover(*this, window))
        {
            Color hoverColor = originalColor;
            hoverColor.r = std::max(0, originalColor.r - 40);
            hoverColor.g = std::max(0, originalColor.g - 40);
            hoverColor.b = std::max(0, originalColor.b - 40);
            Shape::setFillColor(hoverColor);
            if (checkClick())
            {
                Color clickColor = Color::Green;
                clickColor.a = originalColor.a;
                Shape::setFillColor(clickColor);
            }
        }
        else
        {
            Shape::setFillColor(originalColor);
        }
    }

    virtual std::size_t getPointCount() const { return 3; }

    virtual Vector2f getPoint(std::size_t index) const
    {
        switch (index)
        {
        case 0:
            return Vector2f(m_size.x / 2.f, 0);
        case 1:
            return Vector2f(m_size.x, m_size.y);
        case 2:
            return Vector2f(0, m_size.y);
        default:
            return Vector2f(0, 0);
        }
    }

private:
    Vector2f m_size;
    Color originalColor;
};

class CapsuleShape : public Shape, public Widget
{
public:
    CapsuleShape(const Vector2f &size = Vector2f(0, 0), unsigned int cornerPointCount = 30)
        : m_size(size), m_cornerPointCount(cornerPointCount)
    {
        update();
        originalColor = Color::White;
    }

    void setSize(const Vector2f &size)
    {
        m_size = size;
        update();
    }

    void setFillColor(const Color &color)
    {
        Shape::setFillColor(color);
        originalColor = color;
    }

    void setTransparency(int fillAlpha, int outlineAlpha)
    {
        Color c = originalColor;
        c.a = static_cast<Uint8>(std::clamp(fillAlpha, 0, 255));
        Shape::setFillColor(c);
        Color o = getOutlineColor();
        o.a = static_cast<Uint8>(std::clamp(outlineAlpha, 0, 255));
        setOutlineColor(o);
    }

    void setTransparency(float fillAlpha, float outlineAlpha)
    {
        setTransparency(static_cast<int>(fillAlpha * 255.f), static_cast<int>(outlineAlpha * 255.f));
    }

    void enableFakeAA()
    {
        setOutlineThickness(1.5f);
        Color c = getFillColor();
        c.a = 150;
        setOutlineColor(c);
    }

    void logicUpdate(const RenderWindow &window)
    {
        if (!isEnabled)
            return;
        if (checkHover(*this, window))
        {
            Color hoverColor = originalColor;
            hoverColor.r = std::max(0, originalColor.r - 40);
            hoverColor.g = std::max(0, originalColor.g - 40);
            hoverColor.b = std::max(0, originalColor.b - 40);
            Shape::setFillColor(hoverColor);
            if (checkClick())
            {
                Color clickColor = Color::Green;
                clickColor.a = originalColor.a;
                Shape::setFillColor(clickColor);
            }
        }
        else
        {
            Shape::setFillColor(originalColor);
        }
    }

    virtual std::size_t getPointCount() const { return m_cornerPointCount * 4; }

    virtual Vector2f getPoint(std::size_t index) const
    {

        float r = std::min(m_size.x, m_size.y) / 2.f;

        unsigned int pointsPerCorner = m_cornerPointCount;
        unsigned int centerIndex = index / pointsPerCorner;
        unsigned int localIndex = index % pointsPerCorner;

        float deltaAngle = 90.0f / (pointsPerCorner - 1);
        Vector2f center;
        float angle = 0;

        if (centerIndex > 3)
            centerIndex = 3;

        switch (centerIndex)
        {
        case 0:
            center.x = m_size.x - r;
            center.y = r;
            angle = deltaAngle * localIndex + 270;
            break;
        case 1:
            center.x = m_size.x - r;
            center.y = m_size.y - r;
            angle = deltaAngle * localIndex;
            break;
        case 2:
            center.x = r;
            center.y = m_size.y - r;
            angle = deltaAngle * localIndex + 90;
            break;
        case 3:
            center.x = r;
            center.y = r;
            angle = deltaAngle * localIndex + 180;
            break;
        }

        float pi = 3.141592654f;
        return Vector2f(r * cos(angle * pi / 180) + center.x, r * sin(angle * pi / 180) + center.y);
    }

private:
    Vector2f m_size;
    unsigned int m_cornerPointCount;
    Color originalColor;
};

class LineShape : public RectangleShape, public Widget
{
public:
    LineShape(const Vector2f &point1, const Vector2f &point2, float thickness)
        : m_p1(point1), m_p2(point2), m_thickness(thickness)
    {
        recalculate();
        originalColor = Color::White;
    }

    void setPoints(const Vector2f &p1, const Vector2f &p2)
    {
        m_p1 = p1;
        m_p2 = p2;
        recalculate();
    }

    void setThickness(float t)
    {
        m_thickness = t;
        recalculate();
    }

    void setFillColor(const Color &color)
    {
        RectangleShape::setFillColor(color);
        originalColor = color;
    }

    void setTransparency(int fillAlpha, int outlineAlpha)
    {
        Color c = originalColor;
        c.a = static_cast<Uint8>(std::clamp(fillAlpha, 0, 255));
        RectangleShape::setFillColor(c);

        Color o = getOutlineColor();
        o.a = static_cast<Uint8>(std::clamp(outlineAlpha, 0, 255));
        setOutlineColor(o);
    }

    void setTransparency(float fillAlpha, float outlineAlpha)
    {
        setTransparency(static_cast<int>(fillAlpha * 255.f), static_cast<int>(outlineAlpha * 255.f));
    }

    void enableFakeAA()
    {

        Color c = getFillColor();
        c.a = 200;
        RectangleShape::setFillColor(c);
    }

    void logicUpdate(const RenderWindow &window)
    {
        if (!isEnabled)
            return;

        if (checkHover(*this, window))
        {
            Color hoverColor = originalColor;
            hoverColor.r = std::max(0, originalColor.r - 40);
            hoverColor.g = std::max(0, originalColor.g - 40);
            hoverColor.b = std::max(0, originalColor.b - 40);
            RectangleShape::setFillColor(hoverColor);
            if (checkClick())
            {
                Color clickColor = Color::Green;
                clickColor.a = originalColor.a;
                RectangleShape::setFillColor(clickColor);
            }
        }
        else
        {
            RectangleShape::setFillColor(originalColor);
        }
    }

private:
    void recalculate()
    {
        Vector2f diff = m_p2 - m_p1;
        float length = std::sqrt(diff.x * diff.x + diff.y * diff.y);
        float angle = std::atan2(diff.y, diff.x) * 180.f / 3.141592654f;

        setSize(Vector2f(length, m_thickness));
        setOrigin(0, m_thickness / 2.f);
        setPosition(m_p1);
        setRotation(angle);
    }

    Vector2f m_p1;
    Vector2f m_p2;
    float m_thickness;
    Color originalColor;
};

class Label : public Drawable, public Transformable, public Widget
{
public:
    Text text;
    Text shadowText;
    RoundedRectangleShape background;

    float padding;
    bool hasShadow;
    Vector2f shadowOffset;

    Label(Font &font, std::string content, float fontSize)
    {
        text.setFont(font);
        text.setString(content);
        text.setCharacterSize(fontSize);
        text.setFillColor(Color::Black);

        shadowText.setFont(font);
        shadowText.setString(content);
        shadowText.setCharacterSize(fontSize);
        shadowText.setFillColor(Color(0, 0, 0, 100));
        hasShadow = false;
        shadowOffset = Vector2f(3, 3);

        background.setFillColor(Color::White);
        background.setCornersRadius(8);
        background.setOutlineColor(Color::Black);

        padding = 10.0f;
        align();
    }

    void setPadding(float p)
    {
        padding = p;
        align();
    }

    void setBackgroundColor(Color c) { background.setFillColor(c); }
    void setTextColor(Color c) { text.setFillColor(c); }
    void setCornerRadius(float r) { background.setCornersRadius(r); }

    void setShadowEnabled(bool e)
    {
        hasShadow = e;
        align();
    }
    void setShadowOffset(float x, float y)
    {
        shadowOffset = Vector2f(x, y);
        align();
    }

    void align()
    {
        FloatRect textBounds = text.getLocalBounds();
        background.setSize(Vector2f(textBounds.width + (padding * 2), textBounds.height + (padding * 2) + 10));
        centerOrigin(background);
        centerOrigin(text);
        centerOrigin(shadowText);
        background.setPosition(0, 0);
        text.setPosition(0, -5);
        shadowText.setPosition(text.getPosition() + shadowOffset);
    }

    void update(const RenderWindow &window)
    {
        Vector2f oldPos = background.getPosition();
        background.setPosition(getPosition());
        if (checkHover(background, window))
        {
            setScale(1.1f, 1.1f);
            if (checkClick())
                background.setFillColor(Color(200, 255, 200));
        }
        else
        {
            setScale(1.0f, 1.0f);
        }
        background.setPosition(oldPos);
    }

private:
    virtual void draw(RenderTarget &target, RenderStates states) const
    {
        if (!isVisible)
            return;
        states.transform *= getTransform();
        target.draw(background, states);
        if (hasShadow)
            target.draw(shadowText, states);
        target.draw(text, states);
    }
};

class InputBox : public sf::Drawable, public sf::Transformable, public Widget
{
public:
    RoundedRectangleShape box;
    sf::Text text;
    std::string value;
    std::string placeholder;
    bool isFocused = false;
    int maxChars = 20;

    // NEW: Variable to store the selected input type
    InputType inputType;

    // UPDATED: Constructor now accepts 'InputType' (Default is Text)
    InputBox(float w, float h, sf::Font &font, std::string placehldr = "", InputType type = InputType::Text)
    {
        inputType = type; // Save the type
        placeholder = placehldr;

        box.setSize({w, h});
        box.setCornersRadius(5);
        box.setFillColor(sf::Color(5, 30, 45, 150)); // Dark Blue
        box.setOutlineThickness(1);
        box.setOutlineColor(sf::Color(0, 100, 150));

        text.setFont(font);
        text.setCharacterSize(14);
        text.setFillColor(sf::Color(150, 150, 150)); // Gray for placeholder
        text.setPosition(10, h / 2 - 8);
        text.setString(placeholder);
    }

    // --- NEW: Update Text ---
    void setString(const std::string &str)
    {
        value = str;
        updateText();
    }

    // --- NEW: Set Color (for Warnings) ---
    void setTextColor(sf::Color color)
    {
        text.setFillColor(color);
    }

    // --- NEW: Get Global Bounds for Clicks ---
    sf::FloatRect getGlobalBounds() const
    {
        return getTransform().transformRect(box.getGlobalBounds());
    }

    void handleEvent(sf::Event event)
    {
        if (!isFocused)
            return;
        if (event.type == sf::Event::TextEntered)
        {
            if (event.text.unicode == 8)
            { // Backspace
                if (!value.empty())
                    value.pop_back();
            }
            else if (event.text.unicode >= 32 && event.text.unicode < 128)
            {
                if (value.length() < maxChars)
                {
                    char charTyped = static_cast<char>(event.text.unicode);

                    // --- NEW: VALIDATION LOGIC ---
                    bool isValid = false;

                    if (inputType == InputType::Text)
                    {
                        isValid = true; // Accept everything
                    }
                    else if (inputType == InputType::Integer)
                    {
                        // Only accept 0-9
                        if (isdigit(charTyped))
                            isValid = true;
                    }
                    else if (inputType == InputType::Decimal)
                    {
                        // Accept 0-9
                        if (isdigit(charTyped))
                            isValid = true;
                        // Accept Dot (.) ONLY if we don't have one yet
                        else if (charTyped == '.' && value.find('.') == std::string::npos)
                            isValid = true;
                    }

                    // Only add the character if it passed the check
                    if (isValid)
                    {
                        value += charTyped;
                    }
                    // -----------------------------
                }
            }
            updateText();
        }
    }
    void update(const sf::RenderWindow &window)
    {
        // 1. Get Mouse Position in the World
        sf::Vector2i mousePixels = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixels);

        // 2. Convert Mouse to "Local Space" (Account for the InputBox position)
        sf::Vector2f mouseLocal = getInverseTransform().transformPoint(mouseWorld);

        // 3. Check collision using the Local Mouse position
        bool isHovering = box.getGlobalBounds().contains(mouseLocal);

        // Handle Clicks
        if (sf::Mouse::isButtonPressed(sf::Mouse::Left))
        {
            if (isHovering)
            {
                isFocused = true;
                std::cout << "Is Hover: " << value << std::endl;
                box.setOutlineColor(sf::Color(0, 255, 255)); // Cyan Glow
            }
            else
            {
                isFocused = false;
                box.setOutlineColor(sf::Color(0, 100, 150)); // Dim Blue
            }
        }
    }

    std::string getString() { return value; }

private:
    void updateText()
    {
        if (value.empty())
        {
            text.setString(placeholder);
            text.setFillColor(sf::Color(150, 150, 150));
        }
        else
        {
            text.setString(value);
            text.setFillColor(sf::Color::White);
        }
    }

    virtual void draw(sf::RenderTarget &target, sf::RenderStates states) const
    {
        states.transform *= getTransform();
        target.draw(box, states);
        target.draw(text, states);
    }
};
// 3. TOGGLE SWITCH (Animated)
class ToggleSwitch : public sf::Drawable, public sf::Transformable, public Widget
{
public:
    bool isOn = false;
    RoundedRectangleShape bg;
    sf::CircleShape knob;
    float currentKnobX;

    // FIX 1: Move this variable here. "static" breaks if you have 2 switches.
    bool wasMousePressed = false;

    ToggleSwitch(float x, float y)
    {
        setPosition(x, y); // This moves the CONTAINER, but 'bg' stays at 0,0 locally

        bg.setSize({50, 24});
        bg.setCornersRadius(12);
        bg.setOutlineThickness(1);
        bg.setOutlineColor(sf::Color(0, 200, 255));
        bg.setFillColor(sf::Color(0, 20, 30));

        knob.setRadius(9);
        knob.setOrigin(9, 9);
        knob.setPosition(12, 12);
        currentKnobX = 12;
        knob.setFillColor(sf::Color(100, 100, 100));
    }

    void update(const sf::RenderWindow &window)
    {
        // --- FIX 2: COORDINATE CONVERSION ---
        // 1. Get Mouse in World Space
        sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

        // 2. Convert World Space -> Local Space (This fixes the offset issue)
        sf::Vector2f localPos = getInverseTransform().transformPoint(worldPos);

        // 3. Check collision using LOCAL position
        bool isHovering = bg.getGlobalBounds().contains(localPos);
        // ------------------------------------

        // Click Logic
        if (sf::Mouse::isButtonPressed(sf::Mouse::Left))
        {
            if (!wasMousePressed && isHovering)
            {
                isOn = !isOn; // Flip state
            }
            wasMousePressed = true;
        }
        else
        {
            wasMousePressed = false;
        }

        // Animation Logic (Lerp)
        float targetX = isOn ? 38.0f : 12.0f;
        currentKnobX += (targetX - currentKnobX) * 0.2f;
        knob.setPosition(currentKnobX, 12);

        // Color Logic
        if (isOn)
        {
            bg.setFillColor(sf::Color(0, 255, 150, 100));
            knob.setFillColor(sf::Color::White);
        }
        else
        {
            bg.setFillColor(sf::Color(0, 20, 30));
            knob.setFillColor(sf::Color(150, 150, 150));
        }
    }

private:
    virtual void draw(sf::RenderTarget &target, sf::RenderStates states) const
    {
        states.transform *= getTransform();
        target.draw(bg, states);
        target.draw(knob, states);
    }
};

// --- HELPER CLASS: DROPDOWN MENU ---
class DropdownList
{
public:
    sf::RectangleShape bg;
    Vector<string> itemStrings;
    bool isVisible = false;

    // SCROLLING & SELECTION VARIABLES
    int scrollOffset = 0;
    int selectedIndex = -1;
    const int maxVisible = 5;

    void setup(float x, float y, float w)
    {
        bg.setPosition(x, y);
        bg.setSize(sf::Vector2f(w, 0));
        bg.setFillColor(GuiTheme::DropdownBg);
        bg.setOutlineThickness(1);
        bg.setOutlineColor(GuiTheme::BorderBlue);
    }

    void updateList(const Vector<string> &data, const sf::Font &font)
    {
        if (itemStrings != data)
        {
            itemStrings = data;
            scrollOffset = 0;
            selectedIndex = -1;
        }

        int count = (itemStrings.size() < maxVisible) ? itemStrings.size() : maxVisible;
        bg.setSize(sf::Vector2f(bg.getSize().x, (count * 20) + 10));
    }

    string handleKeyEvent(sf::Event &event)
    {
        if (!isVisible || itemStrings.empty())
            return "";

        if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Down)
            {
                selectedIndex++;
                if (selectedIndex >= (int)itemStrings.size())
                    selectedIndex = 0;
                if (selectedIndex >= scrollOffset + maxVisible)
                    scrollOffset = selectedIndex - maxVisible + 1;
                if (selectedIndex == 0)
                    scrollOffset = 0;
            }
            else if (event.key.code == sf::Keyboard::Up)
            {
                selectedIndex--;
                if (selectedIndex < 0)
                    selectedIndex = (int)itemStrings.size() - 1;
                if (selectedIndex < scrollOffset)
                    scrollOffset = selectedIndex;
                if (selectedIndex == itemStrings.size() - 1)
                    scrollOffset = max(0, (int)itemStrings.size() - maxVisible);
            }
            else if (event.key.code == sf::Keyboard::Enter)
            {
                if (selectedIndex >= 0 && selectedIndex < (int)itemStrings.size())
                {
                    isVisible = false;
                    return itemStrings[selectedIndex];
                }
            }
        }
        return "";
    }

    string handleInput(const sf::RenderWindow &window)
    {
        if (!isVisible || itemStrings.empty())
            return "";

        sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        int start = scrollOffset;
        int end = min((int)itemStrings.size(), scrollOffset + maxVisible);
        float currentY = bg.getPosition().y + 5;

        for (int i = start; i < end; i++)
        {
            sf::FloatRect bounds(bg.getPosition().x, currentY, bg.getSize().x, 20);
            if (bounds.contains(mouse))
            {
                selectedIndex = i;
                if (sf::Mouse::isButtonPressed(sf::Mouse::Left))
                {
                    isVisible = false;
                    return itemStrings[i];
                }
            }
            currentY += 20;
        }
        return "";
    }

    void draw(sf::RenderWindow &window, sf::Font &font)
    {
        if (!isVisible || itemStrings.empty())
            return;
        window.draw(bg);

        int start = scrollOffset;
        int end = min((int)itemStrings.size(), scrollOffset + maxVisible);
        float currentY = bg.getPosition().y + 5;

        for (int i = start; i < end; i++)
        {
            if (i == selectedIndex)
            {
                sf::RectangleShape bar(sf::Vector2f(bg.getSize().x - 4, 20));
                bar.setPosition(bg.getPosition().x + 2, currentY);
                bar.setFillColor(GuiTheme::ActiveCyan);
                window.draw(bar);
            }

            sf::Text t;
            t.setFont(font);
            t.setString(itemStrings[i]);
            t.setCharacterSize(12);
            t.setPosition(bg.getPosition().x + 10, currentY);

            if (i == selectedIndex)
                t.setFillColor(sf::Color::Black);
            else
                t.setFillColor(sf::Color::White);

            window.draw(t);
            currentY += 20;
        }
    }
};
