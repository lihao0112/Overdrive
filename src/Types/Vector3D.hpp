#pragma once

#include <cmath>
#include <iostream>

class Vector3D
{
    // private:
  public:
    float x_;
    float y_;
    float z_;

    Vector3D() : x_(0), y_(0), z_(0) {}
    Vector3D(float x, float y, float z) : x_(x), y_(y), z_(z) {}

    float getX() const { return x_; }
    float getY() const { return y_; }
    float getZ() const { return z_; }

    float &getRefX() { return x_; }
    float &getRefY() { return y_; }
    float &getRefZ() { return z_; }

    void setX(float x) { x_ = x; }
    void setY(float y) { y_ = y; }
    void setZ(float z) { z_ = z; }

    void addX(float x) { x_ += x; }
    void addY(float y) { y_ += y; }
    void addZ(float z) { z_ += z; }

    void set(float x, float y, float z)
    {
        x_ = x;
        y_ = y;
        z_ = z;
    }

    Vector3D operator+(const Vector3D &other) const { return Vector3D(x_ + other.x_, y_ + other.y_, z_ + other.z_); }
    Vector3D operator-(const Vector3D &other) const { return Vector3D(x_ - other.x_, y_ - other.y_, z_ - other.z_); }
    Vector3D operator*(float scalar) const { return Vector3D(x_ * scalar, y_ * scalar, z_ * scalar); }
    Vector3D operator/(float scalar) const { return Vector3D(x_ / scalar, y_ / scalar, z_ / scalar); }
    //calcula el producto vectorial
    Vector3D operator*(const Vector3D &other) const { return 
            {
                y_ * other.z_ - z_ * other.y_,
                z_ * other.x_ - x_ * other.z_,
                x_ * other.y_ - y_ * other.x_
            };
    }
    Vector3D &operator+=(const Vector3D &other)
    {
        x_ += other.x_;
        y_ += other.y_;
        z_ += other.z_;
        return *this;
    }
    Vector3D &operator-=(const Vector3D &other)
    {
        x_ -= other.x_;
        y_ -= other.y_;
        z_ -= other.z_;
        return *this;
    }
    Vector3D &operator*=(float scalar)
    {
        x_ *= scalar;
        y_ *= scalar;
        z_ *= scalar;
        return *this;
    }
    Vector3D &operator/=(float scalar)
    {
        x_ /= scalar;
        y_ /= scalar;
        z_ /= scalar;
        return *this;
    }

    bool operator==(const Vector3D &other) const { return x_ == other.x_ && y_ == other.y_ && z_ == other.z_; }
    bool operator!=(const Vector3D &other) const { return !(*this == other); }
    bool operator == ( float number ) const {
        return ( x_ == number && y_ == number && z_ == number );
    }
    bool operator > ( Vector3D& other )  { 
        float this_ = this->magnitud();
        float other_ = other.magnitud();
        return this_ > other_;
    }

    friend std::ostream &operator<<(std::ostream &os, const Vector3D &v)
    {
        os << "(" << v.x_ << ", " << v.y_ << ", " << v.z_ << ")";
        return os;
    }
    inline float DistanceSq(const Vector3D &b) const
    {
        float dx = getX() - b.getX();
        float dy = getY() - b.getY();
        float dz = getZ() - b.getZ();
        return dx * dx + dy * dy + dz * dz;
    }
    inline float Distance(const Vector3D &b) const { return std::sqrt(DistanceSq(b)); }
    inline Vector3D Lerp(const Vector3D &other, float t) const
    {
        return Vector3D(x_ + (other.getX() - x_) * t, y_ + (other.getY() - y_) * t, z_ + (other.getZ() - z_) * t);
    }
    inline Vector3D PerpendicularY(const Vector3D &other) const
    {
        // Direction from this point to other
        Vector3D dir(other.x_ - x_, 0.0f, other.z_ - z_);

        // Perpendicular in XZ plane (Y-aligned normal)
        Vector3D perp(-dir.z_, 0.0f, dir.x_);

        // Normalize
        float len = std::sqrt(perp.x_ * perp.x_ + perp.z_ * perp.z_);
        if (len > 0.00001f)
        {
            perp.x_ /= len;
            perp.z_ /= len;
        }

        return perp;
    }
    static Vector3D Vec3Suma(Vector3D Position, Vector3D position2)
    {

        return {Position.x_ + position2.x_, Position.y_ + position2.y_, Position.z_ + position2.z_};
    }

    static Vector3D Vec3Resta(Vector3D Position, Vector3D position2)
    {

        return {Position.x_ - position2.x_, Position.y_ - position2.y_, Position.z_ - position2.z_};
    }

    static float Vec3Length(Vector3D Position)
    {

        return (sqrtf(Position.x_ * Position.x_ + Position.y_ * Position.y_ + Position.z_ * Position.z_));
    }

    static Vector3D Vec3Scale(Vector3D Position, float scale)
    {
        return {Position.x_ * scale, Position.y_ * scale, Position.z_ * scale};
    }
    static Vector3D Vector3Normalize(const Vector3D &v)
    {
        float length = std::sqrt(v.x_ * v.x_ + v.y_ * v.y_ + v.z_ * v.z_);

        // Avoid division by zero
        if (length == 0.0f)
            return {0.0f, 0.0f, 0.0f};

        return {v.x_ / length, v.y_ / length, v.z_ / length};
    }

    float magnitud() {
        return static_cast<float>( sqrt(x_ * x_ + y_ * y_ + z_ * z_) ) ;
        
    }

    Vector3D Vec3DUnitario(){
        float x = x_, y = y_, z = z_;
        float mag = magnitud();
        return { x / mag, y / mag, z / mag };
    };

    //producto escalar
    static float dot(const Vector3D& A, const Vector3D& B) {
        return static_cast<float>(A.x_ * B.x_ + A.y_ * B.y_ + A.z_ * B.z_); 
    }
    
    const float Distance ( const Vector3D& Node_B ) {
        Vector3D Node_A { this->x_, this->y_, this->z_ };
        Vector3D AB { Node_A - Node_B };

        return AB.magnitud();
    };
    
};

// Constantes matemáticas globales
namespace Math
{
    constexpr float MATH_PI = 3.14159265359f;
    constexpr float MATH_DEG2RAD = MATH_PI / 180.0f;
    constexpr float MATH_RAD2DEG = 180.0f / MATH_PI;
    constexpr float MATH_EPSILON = 0.0001f;
}