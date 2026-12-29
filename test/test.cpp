#include "cli.hpp"

int main(int argc, char **argv) {
    hp::Cli cli("demo", "a small example", true);
    cli.set_version("1.2.0");
    cli.add_info("author", "Help_Industries");
    cli.add_info("license", "MIT");

    cli.add_option({"build", "b"}, [](hp::Args args) {
        for (std::string_view arg : args)
            hp::info(std::format("argument: {}", arg));
        hp::success("built ✨"); }, "Build the project");

    cli.add_option({"-o", "--output"}, [](hp::Args args) {
        if (args.empty()) {
            hp::error("--output needs a file");
            return 1;
        }
        hp::info(std::format("output: {}", args[0]));
        return 0; }, "Set the output file", "<file>");

    cli.add_example("demo build");
    cli.add_example("demo build --output=app.txt", "choose the output file");

    return cli.run(argc, argv);
}