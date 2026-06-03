#pragma once


#ifdef max
#undef max
#endif
#ifdef min
#undef min
#endif

#include <math.h>
#include <algorithm>
#include <cmath>

class Vector3 {
public:
    float x, y, z;

    Vector3() : x(0.0f), y(0.0f), z(0.0f) {}

    // 拷贝构造函数
    Vector3(const Vector3& a) : x(a.x), y(a.y), z(a.z) {}

    // 3个值构造
    Vector3(float nx, float ny, float nz) : x(nx), y(ny), z(nz) {}

    // 标准对象赋值
    Vector3& operator=(const Vector3& a) {
        x = a.x, y = a.y, z = a.z;
        return *this;
    }

    bool operator ==(const Vector3& a) const {
        return x == a.x && y == a.y && z == a.z;
    }

    bool operator !=(const Vector3& a) const {
        return x != a.x || y != a.y || z != a.z;
    }

    // 向量运算

    // 向量置零
    void zero() { x = y = z = 0.0f; }

    Vector3 operator-() const { return Vector3(-x, -y, -z); }

    Vector3 operator+(const Vector3& a) const {
        return Vector3(x + a.x, y + a.y, z + a.z);
    }

    Vector3 operator-(const Vector3& a) const {
        return Vector3(x - a.x, y - a.y, z - a.z);
    }

    // 标量乘法
    Vector3 operator*(float a) const {
        return Vector3(x * a, y * a, z * a);
    }

    Vector3 operator/(float a) const {
        float oneOverA = 1.0f / a;
        return Vector3(x * oneOverA, y * oneOverA, z * oneOverA);
    }

    // 复合赋值运算符
    Vector3& operator+=(const Vector3& a) {
        x += a.x, y += a.y, z += a.z;
        return *this;
    }

    Vector3& operator-=(const Vector3& a) {
        x -= a.x, y -= a.y, z -= a.z;
        return *this;
    }

    Vector3& operator*=(const Vector3& a) {
        x *= a.x, y *= a.y, z *= a.z;
        return *this;
    }

    Vector3& operator*=(float a) {
        x *= a, y *= a, z *= a;
        return *this;
    }

    Vector3& operator/=(const Vector3& a) {
        x /= a.x, y /= a.y, z /= a.z;
        return *this;
    }

    Vector3& operator/=(float a) {
        float oneOverA = 1.0f / a;
        x *= oneOverA, y *= oneOverA, z *= oneOverA;
        return *this;
    }

    Vector3 normalize() const {
        float magSq = x * x + y * y + z * z;
        if (magSq > 0.0f) {
            float oneOverMag = 1.0f / sqrtf(magSq);
            return Vector3(x * oneOverMag, y * oneOverMag, z * oneOverMag);
        }
        return Vector3(0.0f, 0.0f, 0.0f);
    }

    // 就地归一化 - 修改当前向量
    void normalizeInPlace() {
        float magSq = x * x + y * y + z * z;
        if (magSq > 0.0f) {
            float oneOverMag = 1.0f / sqrtf(magSq);
            x *= oneOverMag;
            y *= oneOverMag;
            z *= oneOverMag;
        }
    }

    // 点积
    float operator *(const Vector3& a) const {
        return x * a.x + y * a.y + z * a.z;
    }

    // 长度
    float length() const {
        return sqrtf(x * x + y * y + z * z);
    }


    // 长度的平方（避免开方运算，性能更好）
    float lengthSquared() const {
        return x * x + y * y + z * z;
    }

    // 叉积
    Vector3 cross(const Vector3& a) const {
        return Vector3(
            y * a.z - z * a.y,
            z * a.x - x * a.z,
            x * a.y - y * a.x
        );
    }
    

    // 距离
    float distance(const Vector3& a) const {
        return (*this - a).length();
    }

    // 距离的平方
    float distanceSquared(const Vector3& a) const {
        return (*this - a).lengthSquared();
    }

    // 线性插值
    Vector3 lerp(const Vector3& target, float t) const {
        return *this + (target - *this) * t;
    }

    // 自定义的max/min函数，避免宏冲突
    static float MaxFloat(float a, float b) {
        return (a > b) ? a : b;
    }

    static float MinFloat(float a, float b) {
        return (a < b) ? a : b;
    }

    static float AbsFloat(float a) {
        return (a < 0) ? -a : a;
    }

    // 分量wise最大值 - 使用自定义函数避免宏冲突
    Vector3 max(const Vector3& a) const {
        return Vector3(
            MaxFloat(x, a.x),
            MaxFloat(y, a.y),
            MaxFloat(z, a.z)
        );
    }

    // 分量wise最小值 - 使用自定义函数避免宏冲突
    Vector3 min(const Vector3& a) const {
        return Vector3(
            MinFloat(x, a.x),
            MinFloat(y, a.y),
            MinFloat(z, a.z)
        );
    }

    // 分量的绝对值 - 使用自定义函数避免宏冲突
    Vector3 abs() const {
        return Vector3(AbsFloat(x), AbsFloat(y), AbsFloat(z));
    }

    // 限制在某个范围内
    Vector3 clamp(const Vector3& minVec, const Vector3& maxVec) const {
        return Vector3(
            MaxFloat(minVec.x, MinFloat(x, maxVec.x)),
            MaxFloat(minVec.y, MinFloat(y, maxVec.y)),
            MaxFloat(minVec.z, MinFloat(z, maxVec.z))
        );
    }

    // 限制长度
    Vector3 clampLength(float maxLength) const {
        float len = length();
        if (len > maxLength && len > 0.0f) {
            return (*this / len) * maxLength;
        }
        return *this;
    }

    // 检查是否为零向量
    bool isZero() const {
        const float epsilon = 1e-6f;
        return AbsFloat(x) < epsilon && AbsFloat(y) < epsilon && AbsFloat(z) < epsilon;
    }

    // 检查是否为单位向量
    bool isNormalized() const {
        const float epsilon = 1e-6f;
        return AbsFloat(lengthSquared() - 1.0f) < epsilon;
    }

    // 投影到另一个向量上
    Vector3 project(const Vector3& onto) const {
        float ontoLengthSq = onto.lengthSquared();
        if (ontoLengthSq > 0.0f) {
            return onto * ((*this * onto) / ontoLengthSq);
        }
        return Vector3(0.0f, 0.0f, 0.0f);
    }

    // 反射
    Vector3 reflect(const Vector3& normal) const {
        return *this - normal * (2.0f * (*this * normal));
    }

    // 获取与此向量垂直的向量
    Vector3 perpendicular() const {
        Vector3 result;
        if (AbsFloat(x) > AbsFloat(y)) {
            result = Vector3(-z, 0.0f, x);
        }
        else {
            result = Vector3(0.0f, -z, y);
        }
        return result.normalize();
    }

    static float dot(const Vector3& a, const Vector3& b) {

        return a.x * b.x + a.y * b.y + a.z * b.z;

    }
    // 静态常用向量
    static Vector3 Zero() { return Vector3(0.0f, 0.0f, 0.0f); }
    static Vector3 One() { return Vector3(1.0f, 1.0f, 1.0f); }
    static Vector3 Up() { return Vector3(0.0f, 1.0f, 0.0f); }
    static Vector3 Down() { return Vector3(0.0f, -1.0f, 0.0f); }
    static Vector3 Left() { return Vector3(-1.0f, 0.0f, 0.0f); }
    static Vector3 Right() { return Vector3(1.0f, 0.0f, 0.0f); }
    static Vector3 Forward() { return Vector3(0.0f, 0.0f, 1.0f); }
    static Vector3 Back() { return Vector3(0.0f, 0.0f, -1.0f); }
};

// 全局运算符，支持 float * Vector3
inline Vector3 operator*(float scalar, const Vector3& vec) {
    return vec * scalar;
}

// 全局函数版本的常用操作
inline float dot(const Vector3& a, const Vector3& b) {
    
    return a * b;

}

inline Vector3 cross(const Vector3& a, const Vector3& b) {
    return a.cross(b);
}

inline float Distance(const Vector3& a, const Vector3& b) {
    return a.distance(b);
}

inline Vector3 normalize(const Vector3& vec) {
    return vec.normalize();
}

inline Vector3 lerp(const Vector3& start, const Vector3& end, float t) {
    return start.lerp(end, t);
}
inline float Lerp(float a, float b, float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return a + (b - a) * t;
}
