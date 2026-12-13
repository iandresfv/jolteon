#include "support/fixtures.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "jolteon/support/byte_reader.h"

#include "support/bytes.h"
#include "support/fit_builder.h"

namespace jolteon::test
{
    namespace
    {
        using support::Endian;

        constexpr std::uint32_t start_time{1100000000};
        constexpr std::int32_t start_latitude{11930465};
        constexpr std::int32_t start_longitude{-357913941};
        constexpr std::int32_t step_semicircles{1000};
        constexpr std::uint32_t serial_number{12345};

        std::vector<std::byte> signed_little(std::int32_t value, std::size_t size)
        {
            return little(static_cast<std::uint32_t>(value), size);
        }

        std::vector<std::byte> signed_big(std::int32_t value, std::size_t size)
        {
            return big(static_cast<std::uint32_t>(value), size);
        }

        std::vector<std::byte> text(const std::string & value, std::size_t size)
        {
            std::vector<std::byte> out(size, std::byte{0});
            for(std::size_t index{0}; index < value.size() && index < size; ++index)
            {
                out.at(index) = static_cast<std::byte>(value.at(index));
            }
            return out;
        }

        void add_activity(FitBuilder & builder, Endian order)
        {
            const bool is_little{order == Endian::little};
            const auto u = [is_little](std::uint64_t value, std::size_t size)
            { return is_little ? little(value, size) : big(value, size); };
            const auto s = [is_little](std::int32_t value, std::size_t size)
            { return is_little ? signed_little(value, size) : signed_big(value, size); };

            builder
                .definition(
                    {.local_type = 0,
                     .global_number = 0,
                     .fields =
                         {{0, 1, 0x00}, {1, 2, 0x84}, {2, 2, 0x84}, {3, 4, 0x8C}, {4, 4, 0x86}},
                     .architecture = order})
                .data(0,
                      concat({u(4, 1), u(255, 2), u(1, 2), u(serial_number, 4), u(start_time, 4)}))
                .definition({.local_type = 1,
                             .global_number = 21,
                             .fields = {{253, 4, 0x86}, {0, 1, 0x00}, {1, 1, 0x00}},
                             .architecture = order})
                .data(1, concat({u(start_time, 4), u(0, 1), u(0, 1)}))
                .definition({.local_type = 2,
                             .global_number = 20,
                             .fields = {{253, 4, 0x86},
                                        {0, 4, 0x85},
                                        {1, 4, 0x85},
                                        {3, 1, 0x02},
                                        {5, 4, 0x86},
                                        {73, 4, 0x86},
                                        {78, 4, 0x86}},
                             .architecture = order});
            const std::array<std::uint8_t, 3> heart_rates{120, 122, 125};
            for(std::uint32_t second{0}; second < 3; ++second)
            {
                const auto step = static_cast<std::int32_t>(second) * step_semicircles;
                builder.data(2,
                             concat({u(start_time + second, 4), s(start_latitude + step, 4),
                                     s(start_longitude + step, 4), u(heart_rates.at(second), 1),
                                     u(std::uint64_t{second} * 300, 4), u(3000, 4), u(2600, 4)}));
            }
            builder.data(1, concat({u(start_time + 2, 4), u(0, 1), u(4, 1)}));
        }

        std::vector<std::byte> minimal()
        {
            FitBuilder builder{};
            add_activity(builder, Endian::little);
            return builder.build();
        }

        std::vector<std::byte> big_endian()
        {
            FitBuilder builder{};
            add_activity(builder, Endian::big);
            return builder.build();
        }

        std::vector<std::byte> chained()
        {
            const auto second = FitBuilder{}
                                    .with_header_size(12)
                                    .definition({.local_type = 0,
                                                 .global_number = 0,
                                                 .fields = {{0, 1, 0x00}, {4, 4, 0x86}}})
                                    .data(0, concat({little(4, 1), little(start_time + 60, 4)}))
                                    .build();
            return concat({minimal(), second});
        }

        std::vector<std::byte> compressed_timestamps()
        {
            FitBuilder builder{};
            builder
                .definition({.local_type = 0,
                             .global_number = 20,
                             .fields = {{253, 4, 0x86}, {3, 1, 0x02}, {5, 4, 0x86}}})
                .data(0, concat({little(start_time, 4), little(120, 1), little(0, 4)}))
                .definition(
                    {.local_type = 1, .global_number = 20, .fields = {{3, 1, 0x02}, {5, 4, 0x86}}});
            const std::array<std::uint8_t, 4> offsets{1, 2, 3, 0};
            for(std::uint32_t index{0}; index < 4; ++index)
            {
                builder.compressed(
                    1, offsets.at(index),
                    concat({little(121 + index, 1), little(std::uint64_t{300} * (index + 1), 4)}));
            }
            return builder.build();
        }

        std::vector<std::byte> developer_fields()
        {
            return FitBuilder{}
                .definition({.local_type = 0,
                             .global_number = 207,
                             .fields = {{3, 1, 0x02}, {1, 16, 0x0D}}})
                .data(0, concat({little(0, 1), little(0x0102030405060708ULL, 8),
                                 little(0x090A0B0C0D0E0F10ULL, 8)}))
                .definition(
                    {.local_type = 1,
                     .global_number = 206,
                     .fields =
                         {{0, 1, 0x02}, {1, 1, 0x02}, {2, 1, 0x02}, {3, 8, 0x07}, {8, 6, 0x07}}})
                .data(1, concat({little(0, 1), little(0, 1), little(0x84, 1), text("power2", 8),
                                 text("watts", 6)}))
                .definition({.local_type = 2,
                             .global_number = 20,
                             .fields = {{253, 4, 0x86}, {3, 1, 0x02}},
                             .developer_fields = {{0, 2, 0}}})
                .data(2, concat({little(start_time, 4), little(130, 1), little(250, 2)}))
                .build();
        }

        std::vector<std::byte> values()
        {
            return FitBuilder{}
                .definition(
                    {.local_type = 0, .global_number = 0, .fields = {{0, 1, 0x00}, {8, 16, 0x07}}})
                .data(0, concat({little(4, 1), text("Synthetic Watch", 16)}))
                .definition({.local_type = 1, .global_number = 78, .fields = {{0, 10, 0x84}}})
                .data(1, concat({little(800, 2), little(810, 2), little(0xFFFF, 2), little(790, 2),
                                 little(805, 2)}))
                .definition({.local_type = 2,
                             .global_number = 65280,
                             .fields = {{0, 4, 0x88},
                                        {1, 2, 0x83},
                                        {2, 3, 0x0D},
                                        {3, 8, 0x8F},
                                        {4, 8, 0x89},
                                        {5, 3, 0x84},
                                        {6, 6, 0x07}}})
                .data(2, concat({little(0x3FA00000, 4), signed_little(-5, 2), little(0x030201, 3),
                                 little(0x0102030405060708ULL, 8), little(0x3FB999999999999AULL, 8),
                                 little(0x070605, 3), bytes({'a', 0, 'b', 0, 'c', 0})}))
                .build();
        }
    }

    std::vector<Fixture> fixtures()
    {
        return {
            {.name = "big_endian.fit", .bytes = big_endian()},
            {.name = "chained.fit", .bytes = chained()},
            {.name = "compressed_timestamps.fit", .bytes = compressed_timestamps()},
            {.name = "developer_fields.fit", .bytes = developer_fields()},
            {.name = "minimal.fit", .bytes = minimal()},
            {.name = "values.fit", .bytes = values()},
        };
    }
}
