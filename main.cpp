#include "Shell.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    bool showBanner = true;
    bool colorEnabled = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-banner") {
            showBanner = false;
        } else if (arg == "--color") {
            colorEnabled = true;
        }
    }

    if (showBanner) {
        std::cout << "====================================\n"
                  << "   Linux Simulator (Phase 1)       \n"
                  << "====================================\n";
    }

    Shell shell(colorEnabled);
    shell.run(std::cin, std::cout, std::cerr);
    return 0;
}
