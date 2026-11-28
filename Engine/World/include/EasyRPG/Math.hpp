#pragma once

#include <cmath>

namespace easyrpg
{
struct Vec2
{
    float x = 0.f;
    float y = 0.f;
};

inline Vec2  operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2  operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2  operator*(Vec2 a, float s) { return {a.x * s, a.y * s}; }
inline Vec2& operator+=(Vec2& a, Vec2 b) { a = a + b; return a; }
inline bool  operator==(Vec2 a, Vec2 b) { return a.x == b.x && a.y == b.y; }
inline bool  operator!=(Vec2 a, Vec2 b) { return !(a == b); }

inline float length(Vec2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }

/// Vetor unitario, ou (0,0) se o vetor for nulo. Use para a diagonal nao ficar mais rapida.
inline Vec2 normalized(Vec2 v)
{
    const float len = length(v);
    return len > 0.f ? Vec2{v.x / len, v.y / len} : Vec2{};
}

/// Retangulo alinhado aos eixos. (x, y) e o canto superior esquerdo.
struct Rect
{
    float x = 0.f;
    float y = 0.f;
    float width = 0.f;
    float height = 0.f;

    float right() const { return x + width; }
    float bottom() const { return y + height; }

    bool contains(Vec2 p) const { return p.x >= x && p.x < right() && p.y >= y && p.y < bottom(); }

    /// Bordas apenas encostadas NAO contam como intersecao.
    bool intersects(const Rect& o) const
    {
        return x < o.right() && o.x < right() && y < o.bottom() && o.y < bottom();
    }
};
} // namespace easyrpg
