// uicfg: GET /api/ui-config's answer for a saved config (stdin), through the sketch's own
// uiConfigForPages() (extracted by extract.py).
#include <ArduinoJson.h>
#include <cstring>
#include <iostream>
#include <iterator>
#include <string>
#define String std::string
#include "uicfg_fn.h"
#undef String
int main() {
  std::string in((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
  std::cout << uiConfigForPages(in);
}
