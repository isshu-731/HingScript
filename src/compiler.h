#pragma once
#include <map>
#include "parser.h"
#include "value.h"

enum class Op { PUSH, LOAD, STORE, POP, MATH, NEGATIVE, NOT, PRINT,
                JUMP, JUMP_IF_FALSE, LIST, DICT, INDEX, SET_INDEX,
                CALL, RETURN, TRY, END_TRY, THROW };

struct Instr {
    Op op;
    int line;
    string name;   // variable, function or operator
    size_t arg;    // jump address or item count
    Value value;   // for PUSH
};
using Code = vector<Instr>;

struct Function {
    vector<string> params;
    Code code;
};

struct Program {
    Code main;
    map<string, Function> functions;
};

bool isBuiltin(const string& n) {
    static const set<string> names = {
        "poocho", "lambai", "jodo", "nikalo", "number", "text",
        "chabi", "hai", "padho", "likho"};
    return names.count(n) > 0;
}

struct Loop {
    int tries;                         // koshish open outside the loop
    vector<size_t> breaks, continues;  // jumps to fill in later
};

struct Compiler {
    Code code;
    vector<Loop> loops;
    bool inKaam = false;
    int hidden = 0;
    int tries = 0;  // how many koshish blocks we are inside

    size_t add(Op op, int line, const string& name = "", size_t arg = 0,
               Value v = Value()) {
        code.push_back({op, line, name, arg, v});
        return code.size() - 1;
    }
    void here(size_t jump) { code[jump].arg = code.size(); }
    void kids(const Node& n) {
        for (const auto& k : n.kids) emit(*k);
    }

    void emit(const Node& n) {
        const string& k = n.kind;
        int line = n.line;

        if (k == "program" || k == "block") {
            kids(n);
        } else if (k == "number") {
            add(Op::PUSH, line, "", 0, Value(strtod(n.text.c_str(), nullptr)));
        } else if (k == "string") {
            add(Op::PUSH, line, "", 0, Value(n.text));
        } else if (k == "name") {
            add(Op::LOAD, line, n.text);
        } else if (k == "rakho") {
            kids(n);
            add(Op::STORE, line, n.text);
        } else if (k == "set") {
            kids(n);
            add(Op::SET_INDEX, line);
        } else if (k == "index") {
            kids(n);
            add(Op::INDEX, line);
        } else if (k == "list") {
            kids(n);
            add(Op::LIST, line, "", n.kids.size());
        } else if (k == "dict") {
            kids(n);
            add(Op::DICT, line, "", n.kids.size() / 2);
        } else if (k == "call") {
            kids(n);
            add(Op::CALL, line, n.text, n.kids.size());
        } else if (k == "ignore") {
            kids(n);
            add(Op::POP, line);
        } else if (k == "dikhao") {
            for (const auto& kid : n.kids) {
                emit(*kid);
                add(Op::PRINT, line);
            }
        } else if (k == "negative") {
            kids(n);
            add(Op::NEGATIVE, line);
        } else if (k == "nahi") {
            kids(n);
            add(Op::NOT, line);
        } else if (k == "aur" || k == "ya") {
            // the right side runs only if it is needed
            emit(*n.kids[0]);
            if (k == "ya") add(Op::NOT, line);
            size_t skip = add(Op::JUMP_IF_FALSE, line);
            emit(*n.kids[1]);
            add(Op::NOT, line);
            add(Op::NOT, line);
            size_t end = add(Op::JUMP, line);
            here(skip);
            add(Op::PUSH, line, "", 0, Value(k == "ya" ? 1.0 : 0.0));
            here(end);
        } else if (k == "agar") {
            emit(*n.kids[0]);
            size_t skip = add(Op::JUMP_IF_FALSE, line);
            emit(*n.kids[1]);
            if (n.kids.size() == 3) {
                size_t end = add(Op::JUMP, line);
                here(skip);
                emit(*n.kids[2]);
                here(end);
            } else {
                here(skip);
            }
        } else if (k == "jabtak") {
            size_t start = code.size();
            emit(*n.kids[0]);
            size_t exit = add(Op::JUMP_IF_FALSE, line);
            loops.push_back({tries, {}, {}});
            emit(*n.kids[1]);
            add(Op::JUMP, line, "", start);
            here(exit);
            finishLoop(start);
        } else if (k == "har") {
            forLoop(n);
        } else if (k == "roko" || k == "agla") {
            if (loops.empty()) throw at(line) + k + " sirf loop ke andar";
            // leaving the loop also leaves any koshish inside it
            for (int t = loops.back().tries; t < tries; t++)
                add(Op::END_TRY, line);
            size_t jump = add(Op::JUMP, line);
            if (k == "roko") loops.back().breaks.push_back(jump);
            else loops.back().continues.push_back(jump);
        } else if (k == "koshish") {
            size_t handler = add(Op::TRY, line);
            tries++;
            emit(*n.kids[0]);
            tries--;
            add(Op::END_TRY, line);
            size_t end = add(Op::JUMP, line);
            here(handler);  // errors land here
            add(Op::STORE, line, n.text);
            emit(*n.kids[1]);
            here(end);
        } else if (k == "phenko") {
            kids(n);
            add(Op::THROW, line);
        } else if (k == "wapas") {
            if (!inKaam) throw at(line) + "wapas sirf kaam ke andar";
            if (n.kids.empty()) add(Op::PUSH, line);
            else kids(n);
            add(Op::RETURN, line);
        } else if (k == "kaam") {
            throw at(line) + "kaam yahan nahi ban sakta";
        } else {  // + - * / % == != < > <= >=
            kids(n);
            add(Op::MATH, line, k);
        }
    }

    void finishLoop(size_t continueAt) {
        for (size_t j : loops.back().breaks) here(j);
        for (size_t j : loops.back().continues) code[j].arg = continueAt;
        loops.pop_back();
    }

    // har x mein seq  is a jabtak loop with two secret variables
    void forLoop(const Node& n) {
        int line = n.line;
        string id = to_string(hidden++);
        string seq = "#seq" + id, i = "#i" + id;
        emit(*n.kids[0]);
        add(Op::CALL, line, "#items", 1);
        add(Op::STORE, line, seq);
        add(Op::PUSH, line, "", 0, Value(0.0));
        add(Op::STORE, line, i);
        size_t start = code.size();
        add(Op::LOAD, line, i);
        add(Op::LOAD, line, seq);
        add(Op::CALL, line, "lambai", 1);
        add(Op::MATH, line, "<");
        size_t exit = add(Op::JUMP_IF_FALSE, line);
        add(Op::LOAD, line, seq);
        add(Op::LOAD, line, i);
        add(Op::INDEX, line);
        add(Op::STORE, line, n.text);
        loops.push_back({tries, {}, {}});
        emit(*n.kids[1]);
        size_t step = code.size();
        add(Op::LOAD, line, i);
        add(Op::PUSH, line, "", 0, Value(1.0));
        add(Op::MATH, line, "+");
        add(Op::STORE, line, i);
        add(Op::JUMP, line, "", start);
        here(exit);
        finishLoop(step);
    }
};

Program compile(const Node& root) {
    Program program;
    Compiler top;
    for (const auto& n : root.kids) {
        if (n->kind != "kaam") {
            top.emit(*n);
            continue;
        }
        if (isBuiltin(n->text) || program.functions.count(n->text))
            throw at(n->line) + "ye naam pehle se hai: " + n->text;
        Compiler inner;
        inner.inKaam = true;
        inner.emit(*n->kids[1]);
        inner.add(Op::PUSH, n->line);  // "wapas 0" at the end
        inner.add(Op::RETURN, n->line);
        Function f;
        for (const auto& p : n->kids[0]->kids) f.params.push_back(p->text);
        f.code = inner.code;
        program.functions[n->text] = f;
    }
    program.main = top.code;
    return program;
}