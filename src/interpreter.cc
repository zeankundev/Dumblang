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

using namespace std;
using Itpr = Interpreter;

map<string, double> variables;
size_t currentLine = 0;

Itpr::Tokens Itpr::Tokenize(const string& line) {
    istringstream stream(line);
    Itpr::Tokens out;

    while (stream >> ws && stream.peek() != EOF) {
        if (stream.peek() == '"') {
            string s;
            stream >> quoted(s);
            out.push_back("\"" + s);
        } else {
            string w;
            stream >> w;
            if (w[0] == '#') break;
            out.push_back(w);
        }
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
        if (isalpha((unsigned char)token[0]) || token[0] == '_') {
            auto it = variables.find(token);
            if (it == variables.end()) throw runtime_error("Undefined variable: " + token);
            return it->second;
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

        currentLine = counter + 1;

        if (kw == "var" || (token.size() > 1 && token[1] == "=")) {
            size_t n = (kw == "var") ? 1 : 0;
            if (token.size() < n + 3 || token[n + 1] != "=") throw runtime_error("Bad variable assignment");
            double v = exec ? EvaluateRange(token, n + 2, token.size()) : 0.0;
            if (exec) variables[token[n]] = v;
            ++counter;
        }

        else if (kw == "print") {
            if (exec) {
                if (token.size() < 2) throw runtime_error("print needs a value");
                if (token[1][0] == '"') cout << token[1].substr(1);
                else                cout << EvaluateRange(token, 1, token.size());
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
                    variables[name] = i;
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
            if (p < prog.size() && prog[p][0] == "else") {
                ++p;
                RunBlock(prog, p, exec && !cond);
            }
            ExpectEnd(prog, p, "if");
            counter = p + 1;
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
