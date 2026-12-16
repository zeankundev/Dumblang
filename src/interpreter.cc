#include <algorithm>
#include "interpreter.hh"
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <memory>
#include <utility>

using namespace std;
using Itpr = Interpreter;

map<string, double> variables;
size_t currentLine = 0;

struct UserFunction {
    vector<string> params;
    shared_ptr<const Itpr::Program> body;
    size_t bodyLine = 0;
};

struct Frame {
    map<string, double> scalars;
    map<string, vector<double>> arrays;
    size_t lineBase = 0;
};

struct ReturnSignal { double value; };

const size_t maxCallStack = 1000;

map<string, vector<double>> arrays;
map<string, UserFunction> functions;
vector<Frame> callStack;

double CallFunction(const string& name, const vector<double>& args);

bool LookupScalar(const string& name, double& out) {
    if (!callStack.empty()) {
        const auto& locals = callStack.back().scalars;
        auto it = locals.find(name);
        if (it != locals.end()) { out = it->second; return true; }
    }
    auto it = variables.find(name);
    if (it != variables.end()) { out = it->second; return true; }
    return false;
}

vector<double>* FindArray(const string& name) {
    if (!callStack.empty()) {
        auto& locals = callStack.back().arrays;
        auto it = locals.find(name);
        if (it != locals.end()) return &it->second;
    }
    auto it = arrays.find(name);
    return it != arrays.end() ? &it->second : nullptr;
}

void SetScalar(const string& name, double value) {
    if (callStack.empty()) {
        arrays.erase(name);
        variables[name] = value;
    } else {
        callStack.back().arrays.erase(name);
        callStack.back().scalars[name] = value;
    }
}

void SetArray(const string& name, vector<double> value) {
    if (callStack.empty()) {
        variables.erase(name);
        arrays[name] = move(value);
    } else {
        callStack.back().scalars.erase(name);
        callStack.back().arrays[name] = move(value);
    }
}

size_t CheckIndex(const vector<double>& a, double idx, const string& name) {
    if (idx != floor(idx)) throw runtime_error("Array index must be a whole number");
    if (idx < 0 || idx >= static_cast<double>(a.size()))
        throw runtime_error("Index " + to_string(static_cast<long long>(idx)) +
                            " out of range for '" + name + "' (length " + to_string(a.size()) + ")");
    return static_cast<size_t>(idx);
}

void ArrayStore(const string& name, double idx, double value) {
    vector<double>* a = FindArray(name);
    if (!a) throw runtime_error("Undefined array: " + name);
    (*a)[CheckIndex(*a, idx, name)] = value;
}

size_t CurrentLineBase() {
    return callStack.empty() ? 0 : callStack.back().lineBase;
}

static bool IsPunct(char c) {
    return c == '[' || c == ']' || c == '(' || c == ')' || c == ',';
}

Itpr::Tokens Itpr::Tokenize(const string& line) {
    Itpr::Tokens out;
    size_t i = 0;
    const size_t n = line.size();

    while (i < n) {
        const char c = line[i];

        if (isspace((unsigned char) c)) { ++i; continue; }
        if (c == '#') break;

                if (c == '-') { out.push_back("-"); ++i; continue; }

        if (c == '"') {
            string s;
            ++i;
            while (i < n && line[i] != '"') {
                if (line[i] == '\\' && i + 1 < n) ++i;
                s += line[i++];
            }
            if (i < n) ++i;
            out.push_back("\"" + s);
            continue;
        }

        if (IsPunct(c)) {
            out.push_back(string(1, c));
            ++i;
            continue;
        }

        size_t start = i;
        while (i < n && !isspace((unsigned char) line[i]) && !IsPunct(line[i]) &&
               line[i] != '#' && line[i] != '"')
            ++i;
        out.push_back(line.substr(start, i - start));
    }
    return out;
}

struct Parser {
    Itpr::Tokens tokens;
    size_t i = 0;

    string peek() const {
        return i < tokens.size() ? tokens[i]: string();
    }

    double multiplicative() {
        double l = unary();
        while (peek() == "*" || peek() == "/" || peek() == "%" || peek() == "^") {
            string op = tokens[i++];
            double r = unary();
            if (op == "*") {
                l *= r;
            } else if (op == "%") {
                l = fmod(l, r);
            } else if (op == "^") {
                l = pow(l, r);
            } else {
                if (r == 0) throw runtime_error("Cannot divide by zero");
                l /= r;
            }
        }
        return l;
    }

    double additive() {
        double l = multiplicative();
        while (peek() == "+" || peek() == "-") {
            string op = tokens[i++];
            double r = multiplicative();
            l = (op == "+") ? l + r : l - r;
        }
        return l;
    }

    double comparison() {
        double l = additive();
        for (;;) {
            string op = peek();
            if (op != "<" && op != ">" && op != "<=" && op != ">=" && op != "==" && op != "!=") return l;
            ++i;
            double r = additive();
            bool res;
            // I'm just going to add indenting here
            if      (op == "<")     res = l <  r;
            else if (op == ">")     res = l >  r;
            else if (op == "<=")    res = l <= r;
            else if (op == ">=")    res = l >= r;
            else if (op == "==")    res = l == r;
            else                    res = l != r;
            l = res ? 1.0 : 0.0;
        }
    }

    double expr() {
        return comparison();
    }

    vector<double> argumentList() {
        vector<double> args;
        if (peek() != ")") {
            args.push_back(expr());
            while (peek() == ",") {
                ++i;
                args.push_back(expr());
            }
        }
        if (peek() != ")") throw runtime_error("Expected ')' after arguments");
        ++i;
        return args;
    }

        double primary() {
        if (i >= tokens.size()) throw runtime_error("Unexpected end of expression");
        string token = tokens[i++];

        if (token == "(") {
            double v = expr();
            if (peek() != ")") throw runtime_error("Expected ')'");
            ++i;
            return v;
        }

        if (isdigit((unsigned char) token[0]) || token[0] == '.') return stod(token);

        if (isalpha((unsigned char) token[0]) || token[0] == '_') {
            if (token == "len" && peek() == "(" && i + 2 < tokens.size() && tokens[i + 2] == ")") {
                vector<double>* a = FindArray(tokens[i + 1]);
                if (!a) throw runtime_error("len() needs an array, '" + tokens[i + 1] + "' is not one");
                i += 3;
                return static_cast<double>(a->size());
            }

            if (peek() == "(") {
                ++i;
                vector<double> args = argumentList();
                return CallFunction(token, args);
            }

            if (peek() == "[") {
                ++i;
                double idx = expr();
                if (peek() != "]") throw runtime_error("Expected ']'");
                ++i;
                vector<double>* a = FindArray(token);
                if (!a) throw runtime_error("Undefined array: " + token);
                return (*a)[CheckIndex(*a, idx, token)];
            }

            double v = 0;
            if (LookupScalar(token, v)) return v;
            if (FindArray(token)) throw runtime_error("'" + token + "' is an array; use " + token + "[index]");
            throw runtime_error("Undefined variable: " + token);
        }

        throw runtime_error("Unexpected token " + token);
    }

    double unary() {
        if (peek() == "-") {
            i++;
            return -unary();
        }
        return primary();
    }
};

double EvaluateRange(const Itpr::Tokens& token, size_t origin, size_t dest) {
    Parser parser;
    parser.tokens.assign(token.begin() + origin, token.begin() + dest);
    double v = parser.expr();
    if (parser.i != parser.tokens.size()) throw runtime_error("Unexpected token in expression");
    return v;
}

vector<double> EvaluateArrayLiteral(const Itpr::Tokens& t, size_t begin, size_t end) {
    if (end - begin < 2 || t[begin] != "[" || t[end - 1] != "]") throw runtime_error("Bad array literal");

    vector<double> out;
    size_t start = begin + 1;
    int depth = 0;
    for (size_t j = begin + 1; j < end - 1; ++j) {
        if (t[j] == "(") ++depth;
        else if (t[j] == ")") --depth;
        else if (t[j] == "," && depth == 0) {
            if (start == j) throw runtime_error("Empty element in array literal");
            out.push_back(EvaluateRange(t, start, j));
            start = j + 1;
        }
    }
    if (start < end - 1) out.push_back(EvaluateRange(t, start, end - 1));
    else if (!out.empty()) throw runtime_error("Trailing comma in array literal");
    return out;
}

void AssignName(const Itpr::Tokens& token, size_t n) {
    const string name = token[n];
    size_t rhs = n + 2;

    if (token[rhs] == "[") {
        SetArray(name, EvaluateArrayLiteral(token, rhs, token.size()));
    } else if (token.size() == rhs + 1 && FindArray(token[rhs])) {
        vector<double> copy = *FindArray(token[rhs]);
        SetArray(name, copy);
    } else {
        SetScalar(name, EvaluateRange(token, rhs, token.size()));
    }
}

void PrintArray(const Itpr::Tokens& token) {
    vector<double> vals = (token[1] == "[") ? EvaluateArrayLiteral(token, 1, token.size())
                                            : *FindArray(token[1]);
    cout << '[';
    for (size_t k = 0; k < vals.size(); ++k) {
        if (k) cout << ", ";
        cout << vals[k];
    }
    cout << ']';
}

double CallFunction(const string& name, const vector<double>& args) {
    auto it = functions.find(name);
    if (it == functions.end()) throw runtime_error("Undefined function: " + name);

    UserFunction f = it->second;
    if (args.size() != f.params.size())
        throw runtime_error("Function '" + name + "' expects " + to_string(f.params.size()) +
                            " argument(s), got " + to_string(args.size()));
    if (callStack.size() >= maxCallStack)
        throw runtime_error("Maximum call depth exceeded in '" + name + "'");

    Frame frame;
    frame.lineBase = f.bodyLine;
    for (size_t k = 0; k < args.size(); ++k) frame.scalars[f.params[k]] = args[k];
    callStack.push_back(move(frame));

    struct PopFrame { ~PopFrame() { callStack.pop_back(); } } popFrame;

    size_t pos = 0;
    try {
        Itpr::RunBlock(*f.body, pos, true);
    } catch (const ReturnSignal& r) {
        return r.value;
    }
    return 0.0;
}

void ExpectEnd (const Itpr::Program& prog, size_t p, const string& word) {
    if (p >= prog.size() || prog[p].size() < 2 || prog[p][0] != "end" || prog[p][1] != word) throw runtime_error("Missing 'end' word in " + word);
}

string Itpr::RunBlock(const Program& prog, size_t& counter, bool exec) {
    while (counter < prog.size()) {
        const Tokens& token = prog[counter];
        if (token.empty()) {
            ++counter;
            continue;
        }

        const string& kw = token[0];
        if (kw == "end" || kw == "else") return kw;

        currentLine = CurrentLineBase() + counter + 1;

        if (kw == "var" || (token.size() > 1 && token[1] == "=")) {
            size_t n = (kw == "var") ? 1 : 0;
            if (token.size() < n + 3 || token[n + 1] != "=") throw runtime_error("Bad variable assignment");
            if (exec) AssignName(token, n);
            ++counter;
        }

        else if (kw == "print") {
            if (exec) {
                if (token.size() < 2) throw runtime_error("print needs a value");
                if (token[1][0] == '"')                                                  cout << token[1].substr(1);
                else if (token[1] == "[" || (token.size() == 2 && FindArray(token[1]))) PrintArray(token);
                else                                                                     cout << EvaluateRange(token, 1, token.size());
                cout << '\n';
            }
            ++counter;
        }

        else if (kw == "for") {
            auto toInt = find(token.begin(), token.end(), string("to"));
            if (token.size() < 6 || token[2] != "=" || toInt == token.end()) throw runtime_error("Bad 'for' statement");
            size_t toIdx = toInt - token.begin();
            string name = token[1];

            double from = 0, to = 0;

            if (exec) {
                from = EvaluateRange(token, 3, toIdx);
                to = EvaluateRange(token, toIdx + 1, token.size());
            }

            size_t bodyStart = counter + 1, p = bodyStart;
            bool ran = false;
            if (exec) {
                for (double i = from; i <= to; i++) {
                    SetScalar(name, i);
                    p = bodyStart;
                    RunBlock(prog, p, true);
                    ran = true;
                }
            }
            if (!ran) {
                p = bodyStart;
                RunBlock(prog, p, false);
            }
            ExpectEnd(prog, p, "for");
            counter = p + 1;
        }

        else if (kw == "if") {
            bool cond = exec && (EvaluateRange(token, 1, token.size()) != 0);
            size_t p = counter + 1;

            RunBlock(prog, p, exec && cond);
            if (p < prog.size() && !prog[p].empty() && prog[p][0] == "else") {
                ++p;
                RunBlock(prog, p, exec && !cond);
            }
            ExpectEnd(prog, p, "if");
            counter = p + 1;
        }

        else if (kw == "while") {
            if (token.size() < 2) throw runtime_error("Bad 'while' statement");
            size_t bodyStart = counter + 1, endPos = bodyStart;
            RunBlock(prog, endPos, false);
            ExpectEnd(prog, endPos, "while");
            if (exec) {
                for (;;) {
                    currentLine = CurrentLineBase() + counter + 1;
                    if (EvaluateRange(token, 1, token.size()) == 0) break;
                    size_t p = bodyStart;
                    RunBlock(prog, p, true);
                }
            }
            counter = endPos + 1;
        }

        else if (kw == "func") {
            if (token.size() < 4 || token[2] != "(" || token.back() != ")")
                throw runtime_error("Bad 'func' statement, expected: func name(params)");

            UserFunction f;
            for (size_t j = 3; j + 1 < token.size(); ++j) {
                if (token[j] == ",") continue;
                const string& p = token[j];
                if (!(isalpha((unsigned char) p[0]) || p[0] == '_')) throw runtime_error("Bad parameter name: " + p);
                f.params.push_back(p);
            }

            size_t bodyStart = counter + 1, endPos = bodyStart;
            RunBlock(prog, endPos, false);
            ExpectEnd(prog, endPos, "func");
            if (exec) {
                f.body = make_shared<Itpr::Program>(prog.begin() + bodyStart, prog.begin() + endPos);
                f.bodyLine = CurrentLineBase() + bodyStart;
                functions[token[1]] = f;
            }
            counter = endPos + 1;
        }

        else if (kw == "return") {
            if (exec) {
                if (callStack.empty()) throw runtime_error("'return' used outside of a function");
                double v = (token.size() > 1) ? EvaluateRange(token, 1, token.size()) : 0.0;
                throw ReturnSignal{v};
            }
            ++counter;
        }

        else if (token.size() > 1 && token[1] == "[") {
            size_t eq = find(token.begin(), token.end(), string("=")) - token.begin();
            if (eq == token.size() || eq < 4 || token[eq - 1] != "]")
                throw runtime_error("Bad array assignment, expected: name[index] = value");
            if (exec) {
                double idx = EvaluateRange(token, 2, eq - 1);
                double val = EvaluateRange(token, eq + 1, token.size());
                ArrayStore(token[0], idx, val);
            }
            ++counter;
        }

        else if (token.size() > 1 && token[1] == "(") {
            if (exec) EvaluateRange(token, 0, token.size());
            ++counter;
        }

        else {
            throw runtime_error("Unknown statement: " + kw);
        }
    }
    return "";
}

void Itpr::RunProgram(Program& prog, bool isRepl) {
    size_t counter = 0;
    try {
        string stop = Interpreter::RunBlock(prog, counter, true);
        if (counter < prog.size()) throw runtime_error("Unexpected " + stop + " with no matching block");
        if (isRepl) prog.clear();
    } catch (const exception& e) {
        cerr << "Error on line " << currentLine << ": " << e.what() << '\n';
        if (isRepl) prog.clear();
        else throw;
    }
}
