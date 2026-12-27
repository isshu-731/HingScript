#include <iostream>
#include "vm.h"

int main(int argc, char** argv) {
    if (argc < 2) { cout << "Use: hing file.hn\n"; return 1; }
    try {
        string path = argv[1];
        size_t slash = path.rfind('/');
        string folder = slash == string::npos ? "" : path.substr(0, slash + 1);
        set<string> loaded = {path};
        Parser parser{lex(readFile(path)), folder, loaded};
        Node root{"program", "", 1, {}};
        parser.program(root);             // tokens -> tree
        Program program = compile(root);  // tree -> bytecode
        VM vm{program, {}, {}};
        vm.run();                         // bytecode -> result
    } catch (const string& error) {
        cout << "\n" << error << "\n";
        return 1;
    } catch (const exception& error) {
        cout << "\nGadbad: " << error.what() << "\n";
        return 1;
    }
}