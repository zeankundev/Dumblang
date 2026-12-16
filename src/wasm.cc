// Helper for WASM
#include <emscripten.h>
#include "interpreter.hh"
#include <string>

using namespace std;

extern "C" {
    void EmitToJavascript(const string& text, bool isError) {
        string escaped;
        escaped.reserve(text.size() + 16);
        for (char c : text) {
            switch (c) {
                case '\\': escaped += "\\\\"; break;
                case '"':  escaped += "\\\""; break;
                case '\n': escaped += "\\n";  break;
                case '\r': escaped += "\\r";  break;
                case '\t': escaped += "\\t";  break;
                default:   escaped += c;      break;
            }
        }

        const char* kind = isError ? "error" : "stdout";
        std::string js =
            "if (typeof window !== 'undefined' && typeof window.onDumblangOutput === 'function') {"
            "  window.onDumblangOutput(\"" + escaped + "\", \"" + kind + "\");"
            "} else if (typeof Module !== 'undefined' && typeof Module.onDumblangOutput === 'function') {"
            "  Module.onDumblangOutput(\"" + escaped + "\", \"" + kind + "\");"
            "} else {"
            + std::string(isError ? "console.error" : "console.log") +
            "(\"" + escaped + "\");"
            "}";

        emscripten_run_script(js.c_str());
    }
    // This has to be a multiline, JavaScript will pass these values from a <textarea> element
    EMSCRIPTEN_KEEPALIVE
    void RunDumblangScript(const char* script) {

    }


}