# Help_Cli

A small C++20 command-line library. Part of [Help_Industries](https://github.com/HelpIndustries).

## Features

- One `hp::Cli` class
- Handlers are functions or lambdas taking `hp::Args` (`std::span<const std::string_view>`) or nothing
- Command and option aliases: `{"build", "b"}`
- Nested subcommands through `Cli::run(hp::Args)`
- Generated help, per-command help and version screens
- "Did you mean" suggestions for typos
- Colored messages: `hp::info`, `hp::success`, `hp::warn`, `hp::error`
- UTF-8 console and arguments on Windows

## Quick start

```cpp
#include "cli.hpp"

int main(int argc, char *argv[]) {
    hp::Cli cli("tool", "my tool", true); // name, description, enable help
    cli.set_version("1.0.0");

    cli.add_option({"--build", "-b"}, [](hp::Args rest) {
        if (rest.empty()) {
            hp::error("missing input file");
            return 1;
        }
        hp::success(std::format("building {}", rest[0]));
        return 0;
    }, "Build a file", "<file>");

    return cli.run(argc, argv);
}
```

```txt
tool --build main.cpp
tool --help
tool help build
tool --version
```

## Nested commands

A handler creates another `hp::Cli` and runs it with the remaining arguments:

```cpp
cli.add_option({"remote"}, [](hp::Args rest) {
    hp::Cli remote("tool remote", "manage remotes", true);
    remote.add_option({"add"}, [](hp::Args tail) { return tail.empty() ? 1 : 0; }, "Add a remote", "<name>");
    remote.add_option({"list"}, [] {}, "List remotes");
    
    return remote.run(rest);
}, "Manage remotes");
```

This gives `tool remote add <name>` and `tool remote list`. Repeat the pattern for deeper levels.

Use `tool remote help` to list the subcommands. `tool remote --help` shows only the parent's short help for `remote`.

## API

| Call | What it does |
| --- | --- |
| `add_option(names, fn, description, value_hint)` | Registers a command, or an option if the name starts with `-` |
| `set_callback(names, fn)` | Same, without a description |
| `set_empty(fn)` | Runs when there are no arguments |
| `set_unknown(fn)` | Runs when the first argument is not registered |
| `set_version(text)` | Enables `-v` and `--version` |
| `add_info(key, value)` | Adds a line to the version screen |
| `add_example(line, description)` | Adds a line to the help screen |
| `set_footer(text)` | Replaces the last line of the help screen |
| `run(argc, argv)` / `run(args)` | Dispatches and returns the exit code |

Only the first argument picks the command. Its handler receives everything after it.

## Layout

```txt
Help_Cli/
├── include/
│   └── cli.hpp
└── test/
    └── test.cpp
```

## Build

### Requirements

- C++20 compiler
- [HelpMake](https://gag91.github.io/HelpMake/)

### Using HelpMake

```bash
hm -b --config test     # build the static library and run the tests
```

## Examples

`test/test.cpp` is a commented tour of every main feature.

## License

This project is under the MIT License. See `LICENSE` for details.
