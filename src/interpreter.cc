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
}

struct Parser {
    Itpr::Tokens tokens;
    size_t i = 0;

    string peek() const {
        return i < tokens.size() ? tokens[i]: string();
    }

    double multplicative() {
        double l = unary();
        while (peek() == "*" || peek() == "/" || peek() == "%") {
            string op = tokens[i++];
            double r = unary();
            if (op == "*") {
                l *= r;
            } else if (op == "%") {
                l = fmod(l, r);
            } else {
                if (r == 0) throw runtime_error("Cannot divide by zero");
                l /= r;
            }
        }
        return l;
    }

    double additive() {}

    double comparison() {

    }

    double primary() {
        if (i >= tokens.size()) throw runtime_error("Unexpected end of expression");
        string token = tokens[i++];

        if (token == "(") {

        }
    }

    double unary() {
        if (peek() == "-") {
            i++;
            return -unary();
        }

    }
};