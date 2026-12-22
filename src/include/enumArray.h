#pragma once

#include <array>
#include <cstddef>
#include <utility>

template <typename T, typename Enum, std::size_t N>
class EnumArray : public std::array<T, N> {
    public:
    template <typename Self>
    constexpr decltype(auto) operator[](this Self&& self, const Enum e) noexcept {
        return std::forward_like<Self>(self.std::template array<T, N>::operator[](std::to_underlying(e)));
    }
};
