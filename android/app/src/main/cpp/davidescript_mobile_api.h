#pragma once
#include <string>
namespace ds {
struct MobileRunResult { std::string output; std::string error; int exitCode=0; };
MobileRunResult executeSource(const std::string& source, const std::string& scriptPath);
std::string validateSource(const std::string& source);
}
