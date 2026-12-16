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