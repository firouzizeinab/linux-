#include "Command.h"

ShellError::ShellError(const std::string& message)
    : std::runtime_error(message) {}
