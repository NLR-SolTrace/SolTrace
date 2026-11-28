#include <cstdlib>
#include <iostream>
#include <string>
#ifndef A690_SCRIPT
#define A690_SCRIPT "a690_probe.sh"
#endif
int main() {
  std::string cmd = std::string("bash \"") + A690_SCRIPT + "\" full";
  int rc = std::system(cmd.c_str());
  std::cout << "A690_CPP_DONE rc=" << rc << std::endl;
  return 0;
}
