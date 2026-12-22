#include "cli.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

int cmd_status() {
    return 7;
}

void cmd_void(hp::Args rest) {
    assert(rest.size() == 2);
    assert(rest[0] == "foo");
    assert(rest[1] == "bar");
}
[[nodiscard]] std::string cmd_string() {
    return "1.0.0";
}

[[nodiscard]] std::vector<std::string> cmd_vector(hp::Args rest) {
    return {std::string(rest[0])};
}

int main() {
    hp::Cli cli;

    cli.set_empty([] { return 10; });
    cli.set_unknown([](hp::Args all) {
        assert(all[0] == "nope");
        return 404;
    });
    cli.set_callback({"-s", "--status"}, cmd_status);
    cli.set_callback("void", cmd_void);
    cli.set_callback("str", cmd_string);
    cli.set_callback("vec", cmd_vector);
    cli.set_callback("nested", [](hp::Args rest) {
        hp::Cli sub;
        sub.set_callback("inner", [](hp::Args tail) {
            return static_cast<int>(tail.size());
        });
        return sub.run(rest);
    });

    const std::vector<std::string_view> empty_args{};
    assert(cli.run(empty_args) == 10);

    const std::vector<std::string_view> unknown_args{"nope"};
    assert(cli.run(unknown_args) == 404);

    const std::vector<std::string_view> short_alias{"-s"};
    const std::vector<std::string_view> long_alias{"--status"};
    assert(cli.run(short_alias) == 7);
    assert(cli.run(long_alias) == 7);

    const std::vector<std::string_view> void_args{"void", "foo", "bar"};
    assert(cli.run(void_args) == 0);

    const std::vector<std::string_view> str_args{"str"};
    assert(cli.run(str_args) == 0);

    const std::vector<std::string_view> vec_args{"vec", "Help_Cli"};
    assert(cli.run(vec_args) == 0);

    const std::vector<std::string_view> nested_args{"nested", "inner", "a", "b", "c"};
    assert(cli.run(nested_args) == 3);

    char prog[] = "cli";
    char arg1[] = "void";
    char arg2[] = "foo";
    char arg3[] = "bar";
    char *fake_argv[] = {prog, arg1, arg2, arg3};
    assert(cli.run(4, fake_argv) == 0);

    std::cout << "All hp::Cli tests passed.\n";
    return 0;
}
