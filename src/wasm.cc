#include <emscripten.h>
#include <exception>
#include <sstream>
#include "interpreter.hh"

extern "C" EMSCRIPTEN_KEEPALIVE int RunDumblangScript(const char* script) {
    try {
        std::istringstream input(script);
        Interpreter::Program program;
        std::string line;
        while (std::getline(input, line)) {
            program.push_back(Interpreter::Tokenize(line));
        }
        Interpreter::RunProgram(program, false);
        return 0;
    } catch (const std::exception&) {
        // RunProgram reports interpreter errors on stderr.
        return 1;
    }
}
