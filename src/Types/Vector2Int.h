#pragma once

#include <iostream> // for optional ostream overload

class Vector2Int
{
  private:
    int x_;
    int y_;

  public:
    Vector2Int() : x_(0), y_(0) {}
    Vector2Int(int x, int y) : x_(x), y_(y) {}

    int getX() const { return x_; }
    int getY() const { return y_; }

    void setX(int x) { x_ = x; }
    void setY(int y) { y_ = y; }

    void set(int x, int y)
    {
        x_ = x;
        y_ = y;
    }

    Vector2Int operator+(const Vector2Int &other) const { return Vector2Int(x_ + other.x_, y_ + other.y_); }

    Vector2Int operator-(const Vector2Int &other) const { return Vector2Int(x_ - other.x_, y_ - other.y_); }

    Vector2Int operator*(int scalar) const { return Vector2Int(x_ * scalar, y_ * scalar); }

    Vector2Int operator/(int scalar) const { return Vector2Int(x_ / scalar, y_ / scalar); }

    Vector2Int &operator+=(const Vector2Int &other)
    {
        x_ += other.x_;
        y_ += other.y_;
        return *this;
    }

    Vector2Int &operator-=(const Vector2Int &other)
    {
        x_ -= other.x_;
        y_ -= other.y_;
        return *this;
    }

    Vector2Int &operator*=(int scalar)
    {
        x_ *= scalar;
        y_ *= scalar;
        return *this;
    }

    Vector2Int &operator/=(int scalar)
    {
        x_ /= scalar;
        y_ /= scalar;
        return *this;
    }

    bool operator==(const Vector2Int &other) const { return x_ == other.x_ && y_ == other.y_; }

    bool operator!=(const Vector2Int &other) const { return !(*this == other); }

    friend std::ostream &operator<<(std::ostream &os, const Vector2Int &v)
    {
        os << "(" << v.x_ << ", " << v.y_ << ")";
        return os;
    }
};
