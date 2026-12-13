#ifndef EXIT_COMMAND_H
#define EXIT_COMMAND_H

#include "Command.h"

class ExitException {};

class ExitCommand : public Command {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    void execute(FileSystem& fs,
                 const std::vector<std::string>& args,
                 std::istream& in,
                 std::ostream& out) override;
};

#endif
