#ifndef CAMERA_HPP
#define CAMERA_HPP

#include <SFML/Graphics.hpp>
#include <cmath>

using namespace sf;

class Camera
{
private:
    View mView;
    Vector2i mLastMousePos;
    bool mIsDragging;

    Vector2f mVelocity;
    float mFriction;

    float mTargetZoom;
    float mCurrentZoom;
    Vector2f mBaseSize;

public:
    Camera(float width, float height)
        : mIsDragging(false),
          mVelocity(0.f, 0.f),
          mFriction(0.90f), mTargetZoom(1.0f),
          mCurrentZoom(1.0f)
    {
        mView.setSize(Vector2f(width, height));
        mView.setCenter(Vector2f(width / 2.0f, height / 2.0f));
        mBaseSize = Vector2f(width, height);
    }

    // CHANGED: Pass map boundaries here
    void Update(RenderWindow &window, float mapWidth, float mapHeight)
    {
        HandlePan(window);

        // 1. Apply Zoom
        float zoomSpeed = 0.1f;
        mCurrentZoom += (mTargetZoom - mCurrentZoom) * zoomSpeed;
        mView.setSize(mBaseSize * mCurrentZoom);

        // 2. Clamp View to Map Boundaries
        KeepInsideMap(mapWidth, mapHeight);
    }

    const View &GetView() const
    {
        return mView;
    }

    void HandleEvent(const Event &event)
    {
        if (event.type == Event::MouseWheelScrolled)
        {
            if (event.mouseWheelScroll.wheel == Mouse::VerticalWheel)
            {
                if (event.mouseWheelScroll.delta > 0)
                {
                    mTargetZoom *= 0.85f;
                }
                else
                {
                    mTargetZoom *= 1.15f;
                }

                if (mTargetZoom < 0.25f)
                    mTargetZoom = 0.3f;
                if (mTargetZoom > 3.0f)
                    mTargetZoom = 3.0f;
            }
        }
    }

private:
    // NEW HELPER FUNCTION
    void KeepInsideMap(float mapWidth, float mapHeight)
    {
        Vector2f size = mView.getSize();
        Vector2f center = mView.getCenter();

        // Calculate half sizes to check edges
        float halfWidth = size.x / 2.0f;
        float halfHeight = size.y / 2.0f;

        // Check Left and Right edges
        if (center.x - halfWidth < 0)
            center.x = halfWidth;
        else if (center.x + halfWidth > mapWidth)
            center.x = mapWidth - halfWidth;

        // Check Top and Bottom edges
        if (center.y - halfHeight < 0)
            center.y = halfHeight;
        else if (center.y + halfHeight > mapHeight)
            center.y = mapHeight - halfHeight;

        mView.setCenter(center);
    }

    void HandlePan(RenderWindow &window)
    {
        if (Mouse::isButtonPressed(Mouse::Left))
        {
            Vector2i currentMousePos = Mouse::getPosition(window);

            if (mIsDragging)
            {
                Vector2i delta = mLastMousePos - currentMousePos;

                float dx = static_cast<float>(delta.x) * mCurrentZoom;
                float dy = static_cast<float>(delta.y) * mCurrentZoom;
                Vector2f moveDelta(dx, dy);

                mView.move(moveDelta);

                mVelocity = moveDelta;
            }

            mIsDragging = true;
            mLastMousePos = currentMousePos;
        }
        else
        {
            mIsDragging = false;
            mView.move(mVelocity);
            mVelocity *= mFriction;

            if (std::abs(mVelocity.x) < 0.01f && std::abs(mVelocity.y) < 0.01f)
            {
                mVelocity = {0.f, 0.f};
            }
        }
    }
};

#endif