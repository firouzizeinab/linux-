#ifndef COMMAND_H
#define COMMAND_H

#include "FileSystem.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

class ShellError : public std::runtime_error {
public:
    explicit ShellError(const std::string& message);
};

class Command {
public:
    virtual ~Command() = default;

    virtual std::string getName() const = 0;
    virtual std::string getDescription() const = 0;
    virtual void execute(FileSystem& fs,
                         const std::vector<std::string>& args,
                         std::istream& in,
                         std::ostream& out) = 0;
};

#endif
