#include "interpreter.h"
#include <fstream>
#include <iostream>

using namespace std;

void runSource(const string& src, Interpreter& interp, shared_ptr<Env> globalEnv) {
    Lexer lex(src);
    auto tokens = lex.tokenize();
    Parser parser(tokens);
    auto ast = parser.parse();
    interp.eval(ast, globalEnv);
}

void runRepl() {
    auto globalEnv = createGlobalEnv();
    Interpreter interp;
    string line;

    cout << "Mini JS Engine REPL\n";
    cout << "Type JavaScript code, or type exit to quit.\n";

    while (true) {
        cout << "js> ";
        if (!getline(cin, line)) break;
        if (line == "exit" || line == "quit") break;
        if (line.empty()) continue;

        try {
            runSource(line, interp, globalEnv);
        } catch (const exception& e) {
            cerr << "Error: " << e.what() << endl;
        }
    }
}

int main(int argc, char* argv[]) {
    // Seed the random number generator for Math.random()
    srand(time(nullptr));

    if (argc < 2) {
        runRepl();
        return 0;
    }

    string filename = argv[1];
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Failed to open file: " << filename << endl;
        return 1;
    }

    string src((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    try {
        auto globalEnv = createGlobalEnv();
        Interpreter interp;
        runSource(src, interp, globalEnv);
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
