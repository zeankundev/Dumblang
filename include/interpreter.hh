#ifndef INTERPRETER_HH
#define INTERPRETER_HH
#include <string>
#include <vector>
#include <map>
#include <algorithm>

using namespace std;

class Interpreter {
    public:
        using Tokens = vector<string>;
        using Program = vector<Tokens>;

        Tokens Tokenize(const string& line);
        string RunBlock(const Program& prog, size_t& counter, bool exec);
};
#endif