# Linux Simulator (Phase 1)

A C++17 in-memory Linux shell simulator with `Node`, `File`, and `Directory` classes, polymorphic `Command` classes, custom exceptions (`ShellError`, `ExitException`), wildcard matching (`*`, `?`, `[...]`), and `std::istream` / `std::ostream` streams, without `std::filesystem` or `std::system`.

## Build and Run

### Main Shell
```powershell
g++ -std=c++17 Node.cpp File.cpp Directory.cpp FileSystem.cpp Command.cpp PwdCommand.cpp CdCommand.cpp FileCommand.cpp LsCommand.cpp MvCommand.cpp NanoCommand.cpp ExitCommand.cpp Wildcard.cpp Shell.cpp CreativeCommands.cpp main.cpp -o linux_sim.exe
.\linux_sim.exe
.\linux_sim.exe --no-banner
.\linux_sim.exe --color
```

### Automated Tests
```powershell
g++ -std=c++17 Node.cpp File.cpp Directory.cpp FileSystem.cpp Command.cpp PwdCommand.cpp CdCommand.cpp FileCommand.cpp LsCommand.cpp MvCommand.cpp NanoCommand.cpp ExitCommand.cpp Wildcard.cpp Shell.cpp CreativeCommands.cpp tests.cpp -o tests.exe
.\tests.exe
```

## Commands

- `pwd`: Print current working directory.
- `cd [DIR|-|~]`: Change current directory (supports `.`, `..`, `-`, and `~`).
- `ls [-la] [PATH...]`: List directory contents or file names (`-l` long format, `-a` hidden files).
- `file PATH...`: Show entry type (directory, empty file, ASCII text, or binary/data).
- `mv SOURCE... DEST`: Move or rename files and directories (supports wildcards and target directories).
- `nano FILE`: Stream-based text editor (`:w` save, `:q` quit, `:wq` save and quit).
- `exit`: Exit the shell.
- `tree [DIR]`: Show directory tree.
- `history`: Show command history.
- `help`: Show commands and descriptions.
- `clear`: Clear the screen.

## Project Structure

- `Node.h`, `Node.cpp`, `File.h`, `File.cpp`, `Directory.h`, `Directory.cpp`: In-memory node hierarchy.
- `FileSystem.h`, `FileSystem.cpp`: Virtual file system state and path resolution.
- `Command.h`, `PwdCommand.*`, `CdCommand.*`, `FileCommand.*`, `LsCommand.*`, `MvCommand.*`, `NanoCommand.*`, `ExitCommand.*`: Shell commands.
- `Wildcard.h`, `Wildcard.cpp`: Pattern matching and expansion (`*`, `?`, `[...]`).
- `Shell.h`, `Shell.cpp`, `CreativeCommands.*`, `main.cpp`: Line parser, command map, creative commands, and entry point.
- `tests.cpp`: Automated unit and integration tests.
- `README.md`: Project documentation.
