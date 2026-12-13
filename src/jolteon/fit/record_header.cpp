#include "jolteon/fit/record_header.h"

#include <cstdint>

namespace jolteon::fit
{
    RecordHeader parse_record_header(std::uint8_t byte)
    {
        if((byte & compressed_header_mask) != 0)
        {
            return RecordHeader{
                .kind = RecordKind::compressed_timestamp,
                .local_type = static_cast<std::uint8_t>((byte & compressed_local_type_mask) >>
                                                        compressed_local_type_shift),
                .has_developer_fields = false,
                .time_offset = static_cast<std::uint8_t>(byte & time_offset_mask),
            };
        }
        const bool is_definition{(byte & definition_mask) != 0};
        return RecordHeader{
            .kind = is_definition ? RecordKind::definition : RecordKind::data,
            .local_type = static_cast<std::uint8_t>(byte & local_type_mask),
            .has_developer_fields = is_definition && (byte & developer_data_mask) != 0,
            .time_offset = 0,
        };
    }
}
