#pragma once
#include <cstdint>

namespace csu {

struct Fixed {
    int32_t raw = 0;

    static constexpr int32_t SHIFT = 16;
    static constexpr int32_t ONE   = 1 << SHIFT;

    constexpr Fixed() = default;
    constexpr explicit Fixed(int32_t r) : raw(r) {}

    static constexpr Fixed FromInt(int32_t v) { return Fixed(v << SHIFT); }
    static constexpr Fixed FromRatio(int32_t num, int32_t den) {
        return Fixed(static_cast<int32_t>((static_cast<int64_t>(num) << SHIFT) / den));
    }

    constexpr int32_t ToInt() const { return raw >> SHIFT; }

    constexpr Fixed operator+(Fixed o) const { return Fixed(raw + o.raw); }
    constexpr Fixed operator-(Fixed o) const { return Fixed(raw - o.raw); }
    constexpr Fixed operator-() const { return Fixed(-raw); }
    constexpr Fixed& operator+=(Fixed o) { raw += o.raw; return *this; }
    constexpr Fixed& operator-=(Fixed o) { raw -= o.raw; return *this; }

    constexpr Fixed operator*(Fixed o) const {
        return Fixed(static_cast<int32_t>((static_cast<int64_t>(raw) * o.raw) >> SHIFT));
    }
    constexpr Fixed operator*(int32_t s) const { return Fixed(raw * s); }

    constexpr bool operator==(Fixed o) const { return raw == o.raw; }
    constexpr bool operator!=(Fixed o) const { return raw != o.raw; }
    constexpr bool operator<(Fixed o)  const { return raw < o.raw; }
    constexpr bool operator<=(Fixed o) const { return raw <= o.raw; }
    constexpr bool operator>(Fixed o)  const { return raw > o.raw; }
    constexpr bool operator>=(Fixed o) const { return raw >= o.raw; }
};

struct AABB {
    Fixed x, y, w, h; // Ground-center relative (x = left edge, y = bottom edge)

    static bool Overlaps(const AABB& a, const AABB& b) {
        return (a.x < b.x + b.w) && (a.x + a.w > b.x) &&
               (a.y < b.y + b.h) && (a.y + a.h > b.y);
    }
};

} // namespace csu