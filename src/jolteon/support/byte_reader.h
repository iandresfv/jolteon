#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

namespace jolteon::support
{
    enum class Endian : std::uint8_t
    {
        little,
        big
    };

    struct ReadError
    {
        std::size_t offset{};
        std::size_t wanted{};
        std::size_t available{};

        bool operator==(const ReadError &) const = default;
    };

    template <class T>
    concept integer = std::integral<T> && !std::same_as<T, bool>;

    [[nodiscard]] constexpr bool is_native(Endian order)
    {
        return (order == Endian::little) == (std::endian::native == std::endian::little);
    }

    class ByteReader
    {
        std::span<const std::byte> bytes{};
        std::size_t origin{};
        std::size_t offset{};

        ByteReader(std::span<const std::byte> input_bytes, std::size_t input_origin);
        [[nodiscard]] ReadError shortfall(std::size_t wanted) const;

    public:
        explicit ByteReader(std::span<const std::byte> input_bytes);

        [[nodiscard]] std::size_t position() const;
        [[nodiscard]] std::size_t remaining() const;

        [[nodiscard]] std::expected<void, ReadError> skip(std::size_t count);
        [[nodiscard]] std::expected<std::span<const std::byte>, ReadError>
        read_bytes(std::size_t count);
        [[nodiscard]] std::expected<ByteReader, ReadError> read_section(std::size_t count);

        template <integer T> [[nodiscard]] std::expected<T, ReadError> read(Endian order)
        {
            const auto raw = read_bytes(sizeof(T));
            if(!raw.has_value())
            {
                return std::unexpected{raw.error()};
            }
            std::array<std::byte, sizeof(T)> buffer{};
            std::ranges::copy(raw->template first<sizeof(T)>(), buffer.begin());
            const auto value = std::bit_cast<T>(buffer);
            return is_native(order) ? value : std::byteswap(value);
        }
    };
}
