#include "jolteon/garmin/unzip.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <zip.h>
#include <zipconf.h>

namespace jolteon::garmin
{
    namespace
    {
        struct SourceDeleter
        {
            void operator()(zip_source_t * source) const noexcept
            {
                zip_source_free(source);
            }
        };

        struct ArchiveDeleter
        {
            void operator()(zip_t * archive) const noexcept
            {
                zip_discard(archive);
            }
        };

        struct EntryFileDeleter
        {
            void operator()(zip_file_t * file) const noexcept
            {
                static_cast<void>(zip_fclose(file));
            }
        };

        using Source = std::unique_ptr<zip_source_t, SourceDeleter>;
        using Archive = std::unique_ptr<zip_t, ArchiveDeleter>;
        using EntryFile = std::unique_ptr<zip_file_t, EntryFileDeleter>;

        class LibraryError
        {
        public:
            LibraryError()
            {
                zip_error_init(&error);
            }
            ~LibraryError()
            {
                zip_error_fini(&error);
            }
            LibraryError(const LibraryError &) = delete;
            LibraryError & operator=(const LibraryError &) = delete;
            LibraryError(LibraryError &&) = delete;
            LibraryError & operator=(LibraryError &&) = delete;

            [[nodiscard]] zip_error_t * get()
            {
                return &error;
            }

            [[nodiscard]] std::string text()
            {
                return std::string{zip_error_strerror(&error)};
            }

        private:
            zip_error_t error{};
        };

        std::unexpected<ZipError> failure(std::string reason)
        {
            return std::unexpected{ZipError{.reason = std::move(reason)}};
        }

        std::expected<Archive, ZipError> open_archive(std::span<const std::byte> bytes)
        {
            LibraryError error{};
            Source source{zip_source_buffer_create(bytes.data(), bytes.size(), 0, error.get())};
            if(source == nullptr)
            {
                return failure(std::format("the archive cannot be read: {}", error.text()));
            }
            Archive archive{
                zip_open_from_source(source.get(), ZIP_RDONLY | ZIP_CHECKCONS, error.get())};
            if(archive == nullptr)
            {
                return failure(std::format("not a valid archive: {}", error.text()));
            }
            [[maybe_unused]] const zip_source_t * const owned_by_archive = source.release();
            return archive;
        }

        std::expected<std::vector<std::byte>, ZipError> read_entry(zip_t * archive,
                                                                   zip_uint64_t index,
                                                                   std::uint64_t size,
                                                                   const std::string & name)
        {
            const EntryFile file{zip_fopen_index(archive, index, 0)};
            if(file == nullptr)
            {
                return failure(std::format("{}: {}", name, zip_strerror(archive)));
            }
            std::vector<std::byte> bytes(static_cast<std::size_t>(size));
            const zip_int64_t read = zip_fread(file.get(), bytes.data(), size);
            if(read < 0 || std::cmp_not_equal(read, size))
            {
                return failure(std::format("{}: {}", name, zip_file_strerror(file.get())));
            }
            std::byte extra{};
            if(zip_fread(file.get(), &extra, 1) != 0)
            {
                return failure(std::format("{}: holds more than the archive declares", name));
            }
            return bytes;
        }
    }

    std::expected<std::vector<ZipEntry>, ZipError> unzip(std::span<const std::byte> archive_bytes,
                                                         std::uint64_t max_bytes)
    {
        const auto archive = open_archive(archive_bytes);
        if(!archive.has_value())
        {
            return std::unexpected{archive.error()};
        }
        const zip_int64_t count = zip_get_num_entries(archive->get(), 0);
        std::vector<ZipEntry> entries{};
        std::uint64_t total{0};
        for(zip_int64_t index{0}; index < count; ++index)
        {
            const auto position = static_cast<zip_uint64_t>(index);
            zip_stat_t stat{};
            zip_stat_init(&stat);
            if(zip_stat_index(archive->get(), position, 0, &stat) != 0 ||
               (stat.valid & ZIP_STAT_NAME) == 0 || (stat.valid & ZIP_STAT_SIZE) == 0)
            {
                return failure(std::format("entry {}: {}", index, zip_strerror(archive->get())));
            }
            const std::string name{stat.name};
            if(name.ends_with('/'))
            {
                continue;
            }
            if(stat.size > max_bytes - total)
            {
                return failure(
                    std::format("{}: the archive holds more than {} bytes", name, max_bytes));
            }
            total += stat.size;
            auto bytes = read_entry(archive->get(), position, stat.size, name);
            if(!bytes.has_value())
            {
                return std::unexpected{bytes.error()};
            }
            entries.push_back(ZipEntry{.name = name, .bytes = std::move(*bytes)});
        }
        return entries;
    }
}
