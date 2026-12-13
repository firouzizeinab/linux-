#include "ExitCommand.h"

std::string ExitCommand::getName() const {
    return "exit";
}

std::string ExitCommand::getDescription() const {
    return "exit the shell";
}

void ExitCommand::execute(FileSystem&,
                          const std::vector<std::string>& args,
                          std::istream&,
                          std::ostream&) {
    if (!args.empty()) {
        throw ShellError("exit: too many arguments");
    }
    throw ExitException();
}
