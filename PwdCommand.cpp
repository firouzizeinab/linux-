#include "PwdCommand.h"

std::string PwdCommand::getName() const {
    return "pwd";
}

std::string PwdCommand::getDescription() const {
    return "print name of current/working directory";
}

void PwdCommand::execute(FileSystem& fs,
                         const std::vector<std::string>& args,
                         std::istream&,
                         std::ostream& out) {
    if (!args.empty()) {
        throw ShellError("pwd: too many arguments");
    }
    out << fs.getAbsolutePath(fs.getCurrentDir()) << "\n";
}
