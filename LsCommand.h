#ifndef LS_COMMAND_H
#define LS_COMMAND_H

#include "Command.h"

class LsCommand : public Command {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    void execute(FileSystem& fs,
                 const std::vector<std::string>& args,
                 std::istream& in,
                 std::ostream& out) override;
};

#endif
