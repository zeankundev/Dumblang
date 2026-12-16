// Helper for WASM
#include <emscripten.h>
#include "interpreter.hh"
#include <string>

using namespace std;

extern "C" {
    // This has to be a multiline, JavaScript will pass these values from a <textarea> element
    EMSCRIPTEN_KEEPALIVE
    void RunDumblangScript(const char* script) {
        
    }
}