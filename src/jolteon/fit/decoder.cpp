#include "jolteon/fit/decoder.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/definition.h"
#include "jolteon/fit/header.h"
#include "jolteon/fit/record_header.h"
#include "jolteon/fit/value.h"
#include "jolteon/support/byte_reader.h"
#include "jolteon/support/crc16.h"

namespace jolteon::fit
{
    namespace
    {
        using support::ByteReader;
        using support::Endian;

        constexpr std::size_t local_type_count{16};
        constexpr std::uint32_t time_offset_bits{0x1F};
        constexpr std::uint32_t time_offset_rollover{0x20};

        DecodeError error_at(DecodeErrorCode code, std::size_t offset)
        {
            return DecodeError{.code = code, .offset = offset};
        }

        std::uint32_t expand_timestamp(std::uint32_t last, std::uint8_t time_offset)
        {
            const std::uint32_t base{last & ~time_offset_bits};
            const std::uint32_t candidate{base + time_offset};
            return time_offset >= (last & time_offset_bits) ? candidate
                                                            : candidate + time_offset_rollover;
        }

        std::optional<std::uint32_t> timestamp_of(const Message & message)
        {
            const Field * field = find_field(message, timestamp_field);
            if(field == nullptr)
            {
                return std::nullopt;
            }
            const auto * seconds = std::get_if<std::uint64_t>(&field->value);
            if(seconds == nullptr || *seconds > std::numeric_limits<std::uint32_t>::max())
            {
                return std::nullopt;
            }
            return static_cast<std::uint32_t>(*seconds);
        }

        class RecordDecoder
        {
            std::array<std::optional<Definition>, local_type_count> definitions{};
            std::optional<std::uint32_t> last_timestamp{};

            std::expected<Message, DecodeError> read_message(ByteReader & records,
                                                             const RecordHeader & header,
                                                             std::size_t record_offset) const
            {
                const auto & definition = definitions.at(header.local_type);
                if(!definition.has_value())
                {
                    return std::unexpected{
                        error_at(DecodeErrorCode::undefined_local_type, record_offset)};
                }
                if(message_size(*definition) > records.remaining())
                {
                    return std::unexpected{
                        error_at(DecodeErrorCode::truncated_record, record_offset)};
                }

                Message message{.global_number = definition->global_number,
                                .local_type = header.local_type,
                                .offset = record_offset};
                message.fields.reserve(definition->fields.size());
                for(const FieldDefinition & field : definition->fields)
                {
                    auto value =
                        read_value(records, field.base_type, field.size, definition->architecture);
                    if(!value.has_value())
                    {
                        return std::unexpected{
                            error_at(DecodeErrorCode::truncated_record, record_offset)};
                    }
                    message.fields.push_back(Field{.number = field.number,
                                                   .base_type = field.base_type,
                                                   .value = std::move(*value)});
                }
                for(const DeveloperFieldDefinition & field : definition->developer_fields)
                {
                    const auto raw = records.read_bytes(field.size);
                    if(!raw.has_value())
                    {
                        return std::unexpected{
                            error_at(DecodeErrorCode::truncated_record, record_offset)};
                    }
                    message.developer_fields.push_back(
                        DeveloperField{.number = field.number,
                                       .developer_index = field.developer_index,
                                       .bytes = Bytes(raw->begin(), raw->end())});
                }
                return message;
            }

            void track_timestamp(Message & message, const RecordHeader & header)
            {
                if(header.kind == RecordKind::compressed_timestamp && last_timestamp.has_value() &&
                   find_field(message, timestamp_field) == nullptr)
                {
                    const auto seconds = expand_timestamp(*last_timestamp, header.time_offset);
                    message.fields.push_back(Field{.number = timestamp_field,
                                                   .base_type = BaseType::uint32,
                                                   .value = std::uint64_t{seconds}});
                }
                if(const auto seconds = timestamp_of(message); seconds.has_value())
                {
                    last_timestamp = seconds;
                }
            }

        public:
            std::expected<std::vector<Message>, DecodeError> decode(ByteReader records)
            {
                std::vector<Message> messages{};
                while(records.remaining() > 0)
                {
                    const auto record_offset = records.position();
                    const auto byte = records.read<std::uint8_t>(Endian::little);
                    if(!byte.has_value())
                    {
                        return std::unexpected{
                            error_at(DecodeErrorCode::truncated_record, record_offset)};
                    }
                    const auto header = parse_record_header(*byte);
                    if(header.kind == RecordKind::definition)
                    {
                        auto definition = parse_definition(records, header, record_offset);
                        if(!definition.has_value())
                        {
                            return std::unexpected{definition.error()};
                        }
                        definitions.at(header.local_type) = std::move(*definition);
                        continue;
                    }
                    auto message = read_message(records, header, record_offset);
                    if(!message.has_value())
                    {
                        return std::unexpected{message.error()};
                    }
                    track_timestamp(*message, header);
                    messages.push_back(std::move(*message));
                }
                return messages;
            }
        };

        std::expected<File, DecodeError> decode_file(ByteReader & reader)
        {
            const auto file_start = reader.position();
            auto covered = reader;
            const auto header = parse_header(reader);
            if(!header.has_value())
            {
                return std::unexpected{header.error()};
            }

            const std::size_t covered_size{std::size_t{header->header_size} + header->data_size};
            const auto crc_input = covered.read_bytes(covered_size);
            const auto records = reader.read_section(header->data_size);
            const auto stored_crc = reader.read<std::uint16_t>(Endian::little);
            if(!crc_input.has_value() || !records.has_value() || !stored_crc.has_value())
            {
                return std::unexpected{error_at(DecodeErrorCode::truncated_data,
                                                reader.position() + reader.remaining())};
            }
            if(support::crc16(*crc_input) != *stored_crc)
            {
                return std::unexpected{
                    error_at(DecodeErrorCode::file_crc_mismatch, file_start + covered_size)};
            }

            auto messages = RecordDecoder{}.decode(*records);
            if(!messages.has_value())
            {
                return std::unexpected{messages.error()};
            }
            return File{.header = *header, .messages = std::move(*messages)};
        }
    }

    std::expected<std::vector<File>, DecodeError> decode(std::span<const std::byte> bytes)
    {
        ByteReader reader{bytes};
        std::vector<File> files{};
        while(files.empty() || reader.remaining() > 0)
        {
            auto file = decode_file(reader);
            if(!file.has_value())
            {
                return std::unexpected{file.error()};
            }
            files.push_back(std::move(*file));
        }
        return files;
    }

    const Field * find_field(const Message & message, std::uint8_t number)
    {
        const auto found = std::ranges::find(message.fields, number, &Field::number);
        return found == message.fields.end() ? nullptr : &*found;
    }
}
