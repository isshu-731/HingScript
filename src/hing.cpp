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
        parser.program(root);
        compile(root, program, globals, interactive);
        vm.run();
    }
};

// how many blocks and brackets are still open
int openBlocks(const string& source, int file) {
    static const set<string> opens = {"agar", "jabtak", "kaam", "koshish",
                                      "har", "baar", "{", "(", "["};
    static const set<string> closes = {"khatam", "}", ")", "]"};
    int open = 0;
    string before;
    int beforeLine = 0;
    for (const Token& t : lex(source, file)) {
        if (t.type != Type::KEYWORD && t.type != Type::SYMBOL) {
            before = "";
            continue;
        }
        // "warna agar" shares one khatam
        if (opens.count(t.text) && !(t.text == "agar" && before == "warna" &&
                                      beforeLine == t.loc.line))
            open++;
        if (closes.count(t.text)) open--;
        before = t.text;
        beforeLine = t.loc.line;
    }
    return open;
}

void report(const string& error) { cout << "\n" << error << "\n"; }

void interactive() {
    cout << "HingScript 2.1 (band likho to exit)\n";
    Session session;
    int file = addFile("<yahan>");
    string source, line;
    while (true) {
        cout << (source.empty() ? ">>> " : "... ") << flush;
        if (!getline(cin, line)) break;
        if (line == "band") {
            if (source.empty()) break;
            cout << "Adhoora code hata diya\n";
            source.clear();
            continue;
        }
        source += line + "\n";
        try {
            if (openBlocks(source, file) > 0) continue;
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
