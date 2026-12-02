// the mac layer's entry, for the launcher.
#pragma once

#include <string>

namespace port::mac {

int Run(int argc, char** argv);
std::string IosLanguage(const std::string& preferred);
void DumpFrame();

}
