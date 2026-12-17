#pragma once

#include <cassert>
#include <cmath>
#include <numbers>

namespace gl {
    class Angle {
    private:
        float m_Radians{0.f};

        explicit constexpr Angle(float radians) noexcept : m_Radians(radians) {}

        friend constexpr Angle Radians(float value) noexcept;

    public:
        constexpr Angle() = default;

        [[nodiscard]]
        constexpr float AsRadians() const noexcept {
            return m_Radians;
        }

        [[nodiscard]]
        constexpr float AsDegrees() const noexcept {
            return m_Radians * (180.f / std::numbers::pi_v<float>);
        }

        [[nodiscard]]
        Angle WrapSigned() const noexcept {
            constexpr float Pi = std::numbers::pi_v<float>;
            return Angle(Angle(m_Radians + Pi).WrapUnsigned().m_Radians - Pi);
        }

        [[nodiscard]]
        Angle WrapUnsigned() const noexcept {
            constexpr float Tau = 2.f * std::numbers::pi_v<float>;

            float wrapped = std::fmod(m_Radians, Tau);
            if (wrapped < 0.f) wrapped += Tau;

            return Angle(wrapped < Tau ? wrapped : 0.f);
        }

        [[nodiscard]]
        friend constexpr auto operator<=>(const Angle&, const Angle&) = default;

        [[nodiscard]]
        constexpr Angle operator-() const noexcept {
            return Angle(-m_Radians);
        }

        [[nodiscard]]
        friend constexpr Angle operator+(Angle lhs, Angle rhs) noexcept {
            return Angle(lhs.m_Radians + rhs.m_Radians);
        }

        [[nodiscard]]
        friend constexpr Angle operator-(Angle lhs, Angle rhs) noexcept {
            return Angle(lhs.m_Radians - rhs.m_Radians);
        }

        [[nodiscard]]
        friend constexpr Angle operator*(Angle angle, float scalar) noexcept {
            return Angle(angle.m_Radians * scalar);
        }

        [[nodiscard]]
        friend constexpr Angle operator*(float scalar, Angle angle) noexcept {
            return angle * scalar;
        }

        [[nodiscard]]
        friend constexpr Angle operator/(Angle angle, float scalar) noexcept {
            assert(scalar != 0.f && "division by 0");
            return Angle(angle.m_Radians / scalar);
        }

        [[nodiscard]]
        friend constexpr float operator/(Angle lhs, Angle rhs) noexcept {
            assert(rhs.m_Radians != 0.f && "division by 0");
            return lhs.m_Radians / rhs.m_Radians;
        }

        constexpr Angle& operator+=(Angle rhs) noexcept {
            return *this = *this + rhs;
        }

        constexpr Angle& operator-=(Angle rhs) noexcept {
            return *this = *this - rhs;
        }

        constexpr Angle& operator*=(float scalar) noexcept {
            return *this = *this * scalar;
        }

        constexpr Angle& operator/=(float scalar) noexcept {
            return *this = *this / scalar;
        }
    };

    [[nodiscard]]
    constexpr Angle Radians(float value) noexcept {
        return Angle(value);
    }

    [[nodiscard]]
    constexpr Angle Degrees(float value) noexcept {
        return Radians(value * (std::numbers::pi_v<float> / 180.f));
    }

    inline namespace Literals {
        [[nodiscard]]
        constexpr Angle operator""_deg(long double value) noexcept {
            return Degrees(static_cast<float>(value));
        }

        [[nodiscard]]
        constexpr Angle operator""_deg(unsigned long long value) noexcept {
            return Degrees(static_cast<float>(value));
        }

        [[nodiscard]]
        constexpr Angle operator""_rad(long double value) noexcept {
            return Radians(static_cast<float>(value));
        }

        [[nodiscard]]
        constexpr Angle operator""_rad(unsigned long long value) noexcept {
            return Radians(static_cast<float>(value));
        }
    }
}
