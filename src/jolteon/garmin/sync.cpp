#include "jolteon/garmin/sync.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "jolteon/garmin/personal_api.h"
#include "jolteon/garmin/unzip.h"
#include "jolteon/library/activity_library.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/library/read_file.h"

namespace jolteon::garmin
{
    namespace
    {
        bool is_fit_name(const std::string & name)
        {
            std::string lower = name;
            std::ranges::transform(lower, lower.begin(), [](unsigned char next)
                                   { return static_cast<char>(std::tolower(next)); });
            return lower.ends_with(".fit");
        }

        bool stops_the_run(const ApiError & error)
        {
            return error.status == 0 || error.status == status_unauthorized ||
                   error.status == status_forbidden || error.status == status_too_many_requests ||
                   error.status >= first_server_error;
        }

        enum class Step : std::uint8_t
        {
            next,
            stop,
        };

        class Run
        {
        public:
            Run(PersonalApi & personal_api, library::ActivityLibrary & activity_library,
                const SyncOptions & sync_options, const Wait & wait_function)
                : api{&personal_api}, library{&activity_library}, options{&sync_options},
                  wait{&wait_function}
            {
            }

            SyncReport finish()
            {
                return std::move(report);
            }

            Step fetch(std::int64_t activity_id)
            {
                if(report.stored.size() >= options->limit)
                {
                    return Step::stop;
                }
                if(downloads > 0)
                {
                    (*wait)(options->pause);
                }
                ++downloads;
                const auto archive = api->download(activity_id);
                if(!archive.has_value())
                {
                    if(stops_the_run(archive.error()))
                    {
                        report.stopped_by = describe(archive.error());
                        return Step::stop;
                    }
                    report.rejected.push_back(
                        std::format("{}: {}", activity_id, describe(archive.error())));
                    return Step::next;
                }
                return keep(activity_id, *archive);
            }

            void stop_with(std::string reason)
            {
                report.stopped_by = std::move(reason);
            }

            void count_present()
            {
                ++report.already_present;
            }

        private:
            Step keep(std::int64_t activity_id, const std::vector<std::byte> & archive)
            {
                const auto entries = unzip(archive);
                if(!entries.has_value())
                {
                    report.rejected.push_back(
                        std::format("{}: {}", activity_id, entries.error().reason));
                    return Step::next;
                }
                const auto found = std::ranges::find_if(*entries, [](const ZipEntry & entry)
                                                        { return is_fit_name(entry.name); });
                if(found == entries->end())
                {
                    report.rejected.push_back(
                        std::format("{}: the archive holds no FIT file", activity_id));
                    return Step::next;
                }
                const auto start = library::activity_start(found->bytes);
                if(!start.has_value())
                {
                    report.rejected.push_back(std::format("{}: {}", activity_id, start.error()));
                    return Step::next;
                }
                const auto stored = library->store(activity_id, *start, found->bytes);
                if(!stored.has_value())
                {
                    report.stopped_by = library::describe(stored.error());
                    return Step::stop;
                }
                report.stored.push_back(*stored);
                return Step::next;
            }

            PersonalApi * api{};
            library::ActivityLibrary * library{};
            const SyncOptions * options{};
            const Wait * wait{};
            SyncReport report{};
            std::size_t downloads{};
        };
    }

    SyncReport sync(PersonalApi & api, library::ActivityLibrary & library,
                    const SyncOptions & options, const Wait & wait)
    {
        Run run{api, library, options, wait};
        if(options.page_size == 0)
        {
            run.stop_with("the page size must be at least 1");
            return run.finish();
        }
        std::size_t start{0};
        for(;;)
        {
            const auto page = api.list_activities(
                ListQuery{.start = start, .limit = options.page_size, .since = options.since});
            if(!page.has_value())
            {
                run.stop_with(describe(page.error()));
                return run.finish();
            }
            bool all_present{true};
            for(const ListedActivity & listed : *page)
            {
                if(library.contains(listed.id))
                {
                    run.count_present();
                    continue;
                }
                all_present = false;
                if(run.fetch(listed.id) == Step::stop)
                {
                    return run.finish();
                }
            }
            if(page->size() < options.page_size || (all_present && !options.full))
            {
                return run.finish();
            }
            start += page->size();
        }
    }
}
