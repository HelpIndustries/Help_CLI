# Help_Cli

C++20 CLI Library. Part of the [Help_Industries](https://github.com/HelpIndustries)

## Features

- Single `hp::Cli` class with `include/cli.hpp` and `src/cli.cpp`
- Accepts functions and lambdas taking `hp::Args` (`std::span<const std::string_view>`) or no parameters
- Supports alias lists via initializer lists (`{"-h", "--help", "help"}`)
- Composes cleanly for nested subcommands via `Cli::run(hp::Args)`

## Layout

```txt
Help_Cli/
├── include/
│   └── cli.hpp
├── src/
│   └── cli.cpp
└── test/
    └── test.cpp
```

## Build

### Requirement
- C++20 Compiler
- [HelpMake](https://gag91.github.io/HelpMake/)

### Using HelpMake

```bash
hm -b --config test
```
This will build a static lib and test it. Use `hm -b --config cli-lib` to just build the static library.
If you do not have HelpMake, please install it from [here](https://gag91.github.io/HelpMake/).

## Usage
See `test/test.cpp`
Here is nother example
```cpp
#include "cli.hpp"

#include <iostream>
#include <string>

int show_help() {
    std::cout << "Usage: tool <command> [args...]\n";
    return 0;
}

int main(int argc, char* argv[]) {
    hp::Cli cli;

    cli.set_empty(show_help); // Trigger when no args
    cli.set_callback({"-h", "--help", "help"}, show_help);

    cli.set_callback("build", [](hp::Args rest) -> int {
        if (rest.empty()) {
            std::cerr << "Missing input file.\n";
            return 1;
        }

        std::cout << "Building " << rest[0] << '\n';
        return 0;
    });

    cli.set_callback("sub", [](hp::Args rest) {
        hp::Cli nested; // nested hp::Cli to allow sub commands.
        nested.set_callback("run", [](hp::Args tail) {
            return static_cast<int>(tail.size());
        });

        return nested.run(rest);
    });

    cli.set_unknown([](hp::Args all) { // trigger when unknown flag
        std::cerr << "Unknown command: " << all[0] << '\n';
        return 1;
    });

    return cli.run(argc, argv); // run the program.
}
```

## License
This program is under the MIT License. See `LICENSE` for details.
