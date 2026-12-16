// REPL/direct file executor
#include <string>
#include <string_view>
#include <vector>
#include <iostream>
#include <fstream>
#include "interpreter.hh"

using namespace std;

bool HasFlag(const vector<string_view>& args, string_view flag) {
    return std::find(args.begin(), args.end(), flag) != args.end();
}

static bool NeedsMoreInput(const Interpreter::Program& prog) {
    vector<string_view> openBlocks;
    for (const auto& tokens : prog) {
        if (tokens.empty()) continue;

        const string& keyword = tokens.front();
        if (keyword == "if" || keyword == "for") {
            openBlocks.push_back(keyword);
        } else if (keyword == "end") {
            if (openBlocks.empty() || tokens.size() < 2 || tokens[1] != openBlocks.back()) {
                return false;
            }
            openBlocks.pop_back();
        }
    }
    return !openBlocks.empty();
}

void StartInReplMode() {
    Interpreter::Program pending;
    string line;

    cout << "Dumblang, a shitty and dumb language" << endl;
    cout << "(c) 2027 zeankun." << endl;
    cout << "" << endl;

    while (true) {
        cout << (pending.empty() ? "repl > ": "... ");
        if (!getline(cin, line)) {
            cout << '\n';
            break;
        }
        if (pending.empty() && (line == "/quit" || line == "/q")) break;
        if (line.empty() && pending.empty()) continue;
        pending.push_back(Interpreter::Tokenize(line));
        if (NeedsMoreInput(pending)) continue;

        Interpreter::RunProgram(pending, true);
    }
}

void StartParsingTypicalCodeFile(ifstream& file) {
    Interpreter::Program prog;
    string line;
    while (getline(file, line)) {
        prog.push_back(Interpreter::Tokenize(line));
    }
    Interpreter::RunProgram(prog, false);
}

int main(int argc, char* argv[]) {
    vector<string_view> args(argv + 1, argv + argc);
    
    const bool replRequested = HasFlag(args, "--repl");
    if (replRequested) {
        StartInReplMode();
    }

    string_view filePath;
    for (string_view arg : args) {
        if (!arg.starts_with('-')) {
            filePath = arg;
            break;
        }
    }

    if (!filePath.empty()) {
        ifstream file{string(filePath)};
        if (!file) {
            cerr << "Cannot open " << filePath << '\n';
            return 1;
        }
        try {
            StartParsingTypicalCodeFile(file);
        } catch (const exception&) {
            return 1;
        } return 0;
    }

    if (!replRequested) StartInReplMode();
    return 0;
}
