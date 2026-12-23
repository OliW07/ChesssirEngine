#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <type_traits>
#include <utility>

template <typename T, typename Enum, std::size_t N>
    requires std::is_enum_v<Enum> && std::is_unsigned_v<std::underlying_type_t<Enum>>
class EnumArray : public std::array<T, N> {
    private:
    using Base = std::array<T, N>;
    using Base::at;
    using Base::data;
    using Base::swap;

    public:
    template <typename Self>
    constexpr decltype(auto) operator[](this Self&& self, const Enum e) noexcept {
        const std::size_t idx = std::to_underlying(e);
        assert(idx < N);
        return std::forward_like<Self>(self.Base::operator[](idx));
    }
};
