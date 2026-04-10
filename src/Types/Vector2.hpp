#pragma once

#include <iostream>

class Vector2D
{
  public:
    float x_;
    float y_;
    Vector2D() : x_(0), y_(0) {}
    Vector2D(float x, float y) : x_(x), y_(y) {}

    float getX() const { return x_; }
    float getY() const { return y_; }

    void setX(float x) { x_ = x; }
    void setY(float y) { y_ = y; }

    void set(float x, float y)
    {
        x_ = x;
        y_ = y;
    }

    Vector2D operator+(const Vector2D &other) const { return Vector2D(x_ + other.x_, y_ + other.y_); }
    Vector2D operator-(const Vector2D &other) const { return Vector2D(x_ - other.x_, y_ - other.y_); }
    Vector2D operator*(float scalar) const { return Vector2D(x_ * scalar, y_ * scalar); }
    Vector2D operator/(float scalar) const { return Vector2D(x_ / scalar, y_ / scalar); }

    Vector2D &operator+=(const Vector2D &other)
    {
        x_ += other.x_;
        y_ += other.y_;
        return *this;
    }
    Vector2D &operator-=(const Vector2D &other)
    {
        x_ -= other.x_;
        y_ -= other.y_;
        return *this;
    }
    Vector2D &operator*=(float scalar)
    {
        x_ *= scalar;
        y_ *= scalar;
        return *this;
    }
    Vector2D &operator/=(float scalar)
    {
        x_ /= scalar;
        y_ /= scalar;
        return *this;
    }

    bool operator==(const Vector2D &other) const { return x_ == other.x_ && y_ == other.y_; }
    bool operator!=(const Vector2D &other) const { return !(*this == other); }

    friend std::ostream &operator<<(std::ostream &os, const Vector2D &v)
    {
        os << "(" << v.x_ << ", " << v.y_ << ")";
        return os;
    }
};
