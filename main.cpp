#include "Shell.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    bool showBanner = true;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-banner") {
            showBanner = false;
        }
    }

    if (showBanner) {
        std::cout << "=== Linux Simulator (Phase 1) ===\n";
    }

    Shell shell;
    shell.run(std::cin, std::cout, std::cerr);
    return 0;
}
