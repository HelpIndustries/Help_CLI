#include "cli.hpp"

namespace hp {

    int Cli::run(Args all) const {
        if (all.empty()) {
            return on_empty ? on_empty(all) : 1;
        }

        for (std::size_t i = 0; i < all.size(); ++i) {
            for (const auto &[arg, func] : arguments) {
                if (arg == all[i]) {
                    return func(all.subspan(i + 1));
                }
            }
        }

        return on_unknown ? on_unknown(all) : 1;
    }

    int Cli::run(int argc, char **argv) const {
        std::vector<std::string_view> all(argv + 1, argv + argc);
        return run(Args(all));
    }

} // namespace hp
