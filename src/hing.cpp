#include <iostream>
#include "vm.h"

// everything that must stay alive between two pieces of code
struct Session {
    Program program;
    Slots globals;
    set<string> loaded;
    VM vm{program};

    void run(const string& source, int file, const string& folder,
             bool interactive) {
        Parser parser{lex(source, file), folder, loaded};
        Node root{"program", "", {file, 1}, {}};
        parser.program(root);                             // tokens -> tree
        compile(root, program, globals, interactive);     // tree -> bytecode
        vm.run();                                         // bytecode -> result
    }
};

// how many { ( [ are still open
int openBrackets(const string& source, int file) {
    int open = 0;
    for (const Token& t : lex(source, file)) {
        if (t.type != Type::SYMBOL) continue;
        if (t.text == "{" || t.text == "(" || t.text == "[") open++;
        if (t.text == "}" || t.text == ")" || t.text == "]") open--;
    }
    return open;
}

void report(const string& error) { cout << "\n" << error << "\n"; }

void interactive() {
    cout << "HingScript 1.2 (band likho to exit)\n";
    Session session;
    int file = addFile("<yahan>");
    string source, line;
    while (true) {
        cout << (source.empty() ? ">>> " : "... ") << flush;
        if (!getline(cin, line)) break;
        if (source.empty() && line == "band") break;
        source += line + "\n";
        try {
            if (openBrackets(source, file) > 0) continue;  // not finished
            session.vm.midLine = false;
            session.run(source, file, "", true);
            if (session.vm.midLine) cout << "\n";
        } catch (const string& error) {
            report(error);
        } catch (const exception& error) {
            report(string("Gadbad: ") + error.what());
        }
        source.clear();
    }
}

int main(int argc, char** argv) {
    if (argc < 2) { interactive(); return 0; }
    try {
        string path = argv[1];
        size_t slash = path.rfind('/');
        string folder = slash == string::npos ? "" : path.substr(0, slash + 1);
        Session session;
        session.loaded.insert(path);
        session.run(readFile(path), addFile(path), folder, false);
    } catch (const string& error) {
        report(error);
        return 1;
    } catch (const exception& error) {
        report(string("Gadbad: ") + error.what());
        return 1;
    }
}