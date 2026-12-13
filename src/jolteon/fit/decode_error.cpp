#include "jolteon/fit/decode_error.h"

#include <format>
#include <string>
#include <string_view>

namespace jolteon::fit
{
    std::string_view name(DecodeErrorCode code)
    {
        switch(code)
        {
        case DecodeErrorCode::not_fit:
            return "not_fit";
        case DecodeErrorCode::truncated_header:
            return "truncated_header";
        case DecodeErrorCode::unsupported_header_size:
            return "unsupported_header_size";
        case DecodeErrorCode::header_crc_mismatch:
            return "header_crc_mismatch";
        case DecodeErrorCode::truncated_data:
            return "truncated_data";
        case DecodeErrorCode::file_crc_mismatch:
            return "file_crc_mismatch";
        case DecodeErrorCode::undefined_local_type:
            return "undefined_local_type";
        case DecodeErrorCode::unknown_base_type:
            return "unknown_base_type";
        case DecodeErrorCode::truncated_record:
            return "truncated_record";
        }
        return "unknown_error";
    }

    std::string_view explanation(DecodeErrorCode code)
    {
        switch(code)
        {
        case DecodeErrorCode::not_fit:
            return "the header does not carry the .FIT signature";
        case DecodeErrorCode::truncated_header:
            return "the input ends inside the file header";
        case DecodeErrorCode::unsupported_header_size:
            return "the header size is neither 12 nor 14 bytes";
        case DecodeErrorCode::header_crc_mismatch:
            return "the header CRC does not match the header bytes";
        case DecodeErrorCode::truncated_data:
            return "the input ends before the data section and file CRC the header declares";
        case DecodeErrorCode::file_crc_mismatch:
            return "the file CRC does not match the header and data bytes";
        case DecodeErrorCode::undefined_local_type:
            return "a data message uses a local message type that was never defined";
        case DecodeErrorCode::unknown_base_type:
            return "a field definition names a base type that does not exist";
        case DecodeErrorCode::truncated_record:
            return "a record runs past the end of the data section";
        }
        return "unknown error";
    }

    std::string describe(const DecodeError & error)
    {
        return std::format("{} at byte {}: {}", name(error.code), error.offset,
                           explanation(error.code));
    }
}
