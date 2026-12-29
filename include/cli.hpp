#pragma once

#include <algorithm>
#include <cctype>
#include <concepts>
#include <format>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace hp {

    namespace color {
        inline constexpr std::string_view reset = "\033[0m";
        inline constexpr std::string_view bold = "\033[1m";
        inline constexpr std::string_view border = "\033[38;5;240m";
        inline constexpr std::string_view muted = "\033[38;5;245m";
        inline constexpr std::string_view text = "\033[38;5;250m";
        inline constexpr std::string_view title = "\033[1;38;5;39m";
        inline constexpr std::string_view heading = "\033[1;38;5;221m";
        inline constexpr std::string_view command = "\033[38;5;78m";
        inline constexpr std::string_view option = "\033[38;5;39m";
        inline constexpr std::string_view hint = "\033[38;5;180m";
        inline constexpr std::string_view red = "\033[38;5;203m";
    } // namespace color

    [[nodiscard]] inline std::string style(std::string_view code, std::string_view text) {
        return std::format("{}{}{}", code, text, color::reset);
    }

    namespace symbol {
        inline constexpr std::string_view info = "ℹ";
        inline constexpr std::string_view success = "✔";
        inline constexpr std::string_view warn = "⚠";
        inline constexpr std::string_view error = "✖";
        inline constexpr std::string_view arrow = "→";
        inline constexpr std::string_view bullet = "•";
    } // namespace symbol

#ifdef _WIN32
    static void console_ready() {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }
#endif

    [[nodiscard]] inline std::size_t text_width(std::string_view text) {
        return std::ranges::count_if(text, [](unsigned char c) { return (c & 0xC0) != 0x80; });
    }

    [[nodiscard]] inline std::string to_lower(std::string_view str) {
        std::string out(str);
        std::ranges::transform(out, out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return out;
    }

    [[nodiscard]] inline bool is_typo(std::string_view str1, std::string_view str2) {
        if (str1 == str2)
            return false;

        std::string a = to_lower(str1);
        std::string b = to_lower(str2);

        if (a == b)
            return true;
        if (std::min(a.size(), b.size()) < 3)
            return false;
        if (a.size() > b.size())
            std::swap(a, b);
        if (b.size() - a.size() > 1)
            return false;

        std::size_t i = 0;
        while (i < a.size() && a[i] == b[i])
            ++i;

        const std::string_view x = a, y = b;
        if (x.size() != y.size())
            return x.substr(i) == y.substr(i + 1);
        if (x.substr(i + 1) == y.substr(i + 1))
            return true;
        return i + 1 < x.size() && x[i] == y[i + 1] && x[i + 1] == y[i] && x.substr(i + 2) == y.substr(i + 2);
    }

    inline void info(std::string_view msg) {
        std::cout << std::format("{}{}{} {}\n", color::option, symbol::info, color::reset, msg);
    }
    inline void success(std::string_view msg) {
        std::cout << std::format("{}{}{} {}\n", color::command, symbol::success, color::reset, msg);
    }
    inline void warn(std::string_view msg) {
        std::cerr << std::format("{}{}{} {}\n", color::heading, symbol::warn, color::reset, msg);
    }
    inline void error(std::string_view msg) {
        std::cerr << std::format("{}{}{} {}\n", color::red, symbol::error, color::reset, msg);
    }

    using Args = std::span<const std::string_view>;
    using Handler = std::function<int(Args)>;

    template <class Fn>
    concept Callback = std::invocable<std::decay_t<Fn> &, Args> || std::invocable<std::decay_t<Fn> &>;

    template <Callback Fn>
    Handler wrap_handler(Fn &&fn) {
        using F = std::decay_t<Fn>;
        return [f = F(std::forward<Fn>(fn))](Args rest) mutable -> int {
            auto call = [&](auto &&...args) -> int {
                using R = std::invoke_result_t<F &, decltype(args)...>;
                if constexpr (std::convertible_to<R, int>) {
                    return static_cast<int>(std::invoke(f, std::forward<decltype(args)>(args)...));
                } else {
                    static_cast<void>(std::invoke(f, std::forward<decltype(args)>(args)...));
                    return 0;
                }
            };

            if constexpr (std::invocable<F &, Args>) {
                return call(rest);
            } else {
                return call();
            }
        };
    }

    class Cli {
      private:
        struct Entry {
            std::vector<std::string> names;
            std::string description;
            std::string value_hint;
            Handler handler;
        };

        std::vector<Entry> entries;
        using Pair = std::pair<std::string, std::string>;

        struct Row {
            std::string plain;
            std::string painted;
            std::string description;
        };

        std::vector<Pair> examples;
        std::vector<Pair> details;

        std::string name;
        std::string description;
        std::string version;
        std::string program_name;
        std::string footer;

        Handler on_empty;
        Handler on_unknown;

        bool enable_help = false;

        [[nodiscard]] std::string_view display_name() const {
            return !name.empty() ? std::string_view(name) : std::string_view(program_name);
        }

        [[nodiscard]] const Entry *find(std::string_view arg) const {
            for (const Entry &entry : entries) {
                if (std::ranges::find(entry.names, arg) != entry.names.end())
                    return &entry;
            }
            return nullptr;
        }

        [[nodiscard]] std::string suggest(std::string_view arg) const {
            for (const Entry &entry : entries) {
                for (const std::string &candidate : entry.names) {
                    if (is_typo(arg, candidate))
                        return candidate;
                }
            }
            if (enable_help && is_typo(arg, "--help"))
                return "--help";
            if (!version.empty() && is_typo(arg, "--version"))
                return "--version";
            return {};
        }

        static Row make_row(const std::vector<std::string> &names, std::string_view value_hint, std::string description) {
            Row row{{}, {}, std::move(description)};
            for (const std::string &n : names) {
                if (!row.plain.empty()) {
                    row.plain += ", ";
                    row.painted += style(color::muted, ", ");
                }
                row.plain += n;
                row.painted += style(n.starts_with('-') ? color::option : color::command, n);
            }
            if (!value_hint.empty()) {
                row.plain += std::format(" {}", value_hint);
                row.painted += std::format(" {}", style(color::hint, value_hint));
            }
            return row;
        }

        static std::size_t column_width(std::initializer_list<const std::vector<Row> *> groups) {
            std::size_t width = 24;
            for (const auto *rows : groups) {
                for (const Row &row : *rows)
                    width = std::max(width, text_width(row.plain) + 3);
            }
            return width;
        }

        static void print_title(std::string_view title) {
            std::cout << std::format("\n{}\n", style(color::heading, title));
        }

        static void print_rows(std::string_view title, const std::vector<Row> &rows, std::size_t width) {
            if (rows.empty())
                return;
            print_title(title);
            for (const Row &row : rows)
                std::cout << std::format("  {}{:{}}{}\n", row.painted, "", width - text_width(row.plain), row.description);
        }

        void print_header() const {
            const std::string tag = version.empty() ? std::string{} : std::format("v{}", version);
            const std::size_t top = text_width(display_name()) + (tag.empty() ? 0 : text_width(tag) + 2);
            const std::size_t inner = std::max({std::size_t{56}, top + 4, text_width(description) + 4});

            std::string line;
            for (std::size_t i = 0; i < inner; ++i)
                line += "─";

            const std::string side = style(color::border, "│");
            auto print_line = [&](std::string_view painted, std::size_t width) { std::cout << std::format("{}  {}{:{}}{}\n", side, painted, "", inner - width - 2, side); };

            std::cout << style(color::border, std::format("╭{}╮", line)) << '\n';
            std::string heading = style(color::title, display_name());
            if (!tag.empty())
                heading += std::format("  {}", style(color::muted, tag));
            print_line(heading, top);

            if (!description.empty())
                print_line(style(color::text, description), text_width(description));
            std::cout << style(color::border, std::format("╰{}╯", line)) << '\n';
        }

        [[nodiscard]] std::string paint_example(std::string_view line) const {
            std::string out;
            while (!line.empty()) {
                const auto space = line.find(' ');
                const std::string_view word = line.substr(0, space);
                if (word.starts_with('-'))
                    out += style(color::option, word);
                else if (find(word))
                    out += style(color::command, word);
                else
                    out += word;
                if (space == line.npos)
                    break;
                out += ' ';
                line.remove_prefix(space + 1);
            }
            return out;
        }

        void print_footer() const {
            std::string text = footer;
            if (text.empty() && enable_help)
                text = std::format("Run '{} help <command>' for details.", display_name());
            if (text.empty())
                return;

            const auto open = text.find('\'');
            const auto close = text.rfind('\'');
            if (open == text.npos || open == close) {
                std::cout << std::format("\n{}\n", style(color::muted, text));
                return;
            }
            const std::string_view view = text;
            std::cout << std::format("\n{}{}{}\n", style(color::muted, view.substr(0, open + 1)), style(color::bold, view.substr(open + 1, close - open - 1)), style(color::muted, view.substr(close)));
        }

      public:
        Cli() {
            console_ready();
        }
        Cli(std::same_as<bool> auto help) : enable_help(help) {
            console_ready();
        }
        Cli(std::string app_name, std::string app_description = {}, bool help = false) : name(std::move(app_name)), description(std::move(app_description)), enable_help(help) {
            console_ready();
        }

        void set_name(std::string app_name) {
            name = std::move(app_name);
        }

        void set_description(std::string app_description) {
            description = std::move(app_description);
        }

        void set_version(std::string app_version) {
            version = std::move(app_version);
        }

        void set_footer(std::string text) {
            footer = std::move(text);
        }

        void add_info(std::string key, std::string value) {
            details.emplace_back(std::move(key), std::move(value));
        }

        void add_example(std::string command_line, std::string example_description = {}) {
            examples.emplace_back(std::move(command_line), std::move(example_description));
        }

        template <Callback Fn>
        int set_callback(std::string_view arg, Fn &&func) {
            return set_callback({arg}, std::forward<Fn>(func));
        }

        template <Callback Fn>
        int set_callback(std::initializer_list<std::string_view> names, Fn &&func) {
            add_option(names, std::forward<Fn>(func), {});
            return 0;
        }

        template <Callback Fn>
        void set_empty(Fn &&func) {
            on_empty = wrap_handler(std::forward<Fn>(func));
        }

        template <Callback Fn>
        void set_unknown(Fn &&func) {
            on_unknown = wrap_handler(std::forward<Fn>(func));
        }

        template <Callback Fn>
        void add_option(std::initializer_list<std::string_view> names, Fn &&func, std::string opt_description, std::string value_hint = {}) {
            entries.push_back({{names.begin(), names.end()}, std::move(opt_description), std::move(value_hint), wrap_handler(std::forward<Fn>(func))});
        }

        void print_version() const {
            print_header();
            std::vector<Row> rows;
            for (const auto &[key, value] : details)
                rows.push_back({key, style(color::muted, key), value});

            print_rows("Info:", rows, column_width({&rows}));
        }

        void print_help() const {
            std::vector<Row> commands, options;

            for (const Entry &entry : entries) {
                const bool is_option = !entry.names.empty() && entry.names.front().starts_with('-');
                (is_option ? options : commands).push_back(make_row(entry.names, entry.value_hint, entry.description));
            }

            if (enable_help && !find("help"))
                commands.push_back(make_row({"help"}, {}, "Show help for a command"));
            if (enable_help && !find("-h") && !find("--help"))
                options.push_back(make_row({"-h", "--help"}, {}, "Show this help message"));
            if (!version.empty() && !find("-v") && !find("--version"))
                options.push_back(make_row({"-v", "--version"}, {}, "Show version information"));

            const std::size_t width = column_width({&commands, &options});

            print_header();
            print_title("Usage:");
            std::cout << std::format("  {} {} {}\n", style(color::bold, display_name()), style(color::option, "<command>"), style(color::muted, "[options]"));
            print_rows("Commands:", commands, width);
            print_rows("Options:", options, width);

            if (!examples.empty()) {
                std::size_t longest = 0;
                for (const auto &[line, _] : examples)
                    longest = std::max(longest, text_width(line));

                print_title("Examples:");
                for (const auto &[line, text] : examples) {
                    std::cout << std::format("  {} {}", style(color::muted, "$"), paint_example(line));
                    if (!text.empty())
                        std::cout << std::format("{:{}}{}", "", longest - text_width(line) + 4, style(color::muted, std::format("# {}", text)));
                    std::cout << '\n';
                }
            }
            print_footer();
        }

        bool print_command_help(std::string_view command) const {
            const Entry *entry = find(command);
            if (!entry)
                return false;

            print_title("Usage:");
            std::cout << std::format("  {} {}", style(color::bold, display_name()), style(command.starts_with('-') ? color::option : color::command, command));
            if (!entry->value_hint.empty())
                std::cout << std::format(" {}", style(color::hint, entry->value_hint));
            std::cout << '\n';

            if (!entry->description.empty())
                std::cout << std::format("\n  {}\n", entry->description);
            if (entry->names.size() > 1) {
                print_title("Aliases:");
                std::cout << std::format("  {}\n", make_row(entry->names, {}, {}).painted);
            }
            return true;
        }

        int run(Args all) const {
            if (all.empty()) {
                if (on_empty)
                    return on_empty(all);
                if (enable_help)
                    print_help();
                return 1;
            }

            const std::string_view first = all[0];
            if (const Entry *entry = find(first)) {
                const bool wants_help = all.size() > 1 && (all[1] == "-h" || all[1] == "--help");
                if (enable_help && wants_help && print_command_help(first))
                    return 0;
                return entry->handler(all.subspan(1));
            }

            if (const auto eq = first.find('='); first.starts_with("--") && eq != first.npos) {
                if (const Entry *entry = find(first.substr(0, eq))) {
                    std::vector<std::string_view> rest{first.substr(eq + 1)};
                    rest.insert(rest.end(), all.begin() + 1, all.end());
                    return entry->handler(Args(rest));
                }
            }

            if (enable_help && (first == "-h" || first == "--help")) {
                print_help();
                return 0;
            }
            if (enable_help && first == "help") {
                if (all.size() == 1) {
                    print_help();
                    return 0;
                }
                if (print_command_help(all[1]))
                    return 0;
                error(std::format("no help for '{}'", all[1]));
                return 1;
            }
            if (!version.empty() && (first == "-v" || first == "--version")) {
                print_version();
                return 0;
            }

            if (on_unknown)
                return on_unknown(all);

            error(std::format("unknown argument '{}'", first));
            if (const std::string hint = suggest(first); !hint.empty())
                std::cerr << std::format("  {} did you mean {}{}{}?\n", symbol::arrow, color::command, hint, color::reset);
            else if (enable_help)
                std::cerr << std::format("  {} run {} --help\n", symbol::arrow, display_name());
            return 1;
        }

        int run(int argc, char **argv) {
            if (argc <= 0)
                return run(Args{});

            std::vector<std::string> utf8(argv, argv + argc);
            program_name = utf8.front();
            const std::vector<std::string_view> all(utf8.begin() + 1, utf8.end());
            return run(Args(all));
        }
    };

} // namespace hp