#pragma once
#include <map>
#include "parser.h"
#include "value.h"

enum class Op { PUSH, LOAD_GLOBAL, STORE_GLOBAL, LOAD_LOCAL, STORE_LOCAL,
                ADD, SUB, MUL, DIV, MOD, EQ, NE, LT, GT, LE, GE,
                POP, NEGATIVE, NOT, PRINT,
                JUMP, JUMP_IF_FALSE, LIST, DICT, INDEX, SET_INDEX,
                CALL, RETURN, TRY, END_TRY, THROW,
                DECLARE, PREVIOUS, UNDO, COUNT };

struct Function;

struct Instr {
    Op op;
    Loc loc;
    string name;   // variable or function name
    size_t arg;    // slot number, jump address or item count
    Value value;   // for PUSH
    size_t global = 0;           // global slot, used by LOAD_LOCAL
    const Function* fn = nullptr;  // for calling your own kaam
    int flags = 0;                 // powers, used by DECLARE
    bool local = false;            // is arg a local slot?
};
using Code = vector<Instr>;

struct Function {
    vector<size_t> params;  // slot of each parameter
    size_t locals = 0;      // how many slots it needs
    Code code;
    vector<string> names;  // of the locals, for suggestions
};

using Slots = map<string, size_t>;  // variable name -> number

// gives a name its number, making a new one the first time
size_t slotOf(Slots& slots, const string& name) {
    return slots.emplace(name, slots.size()).first->second;
}

struct Program {
    Code main;
    map<string, Function> functions;
    size_t globals = 0;
    vector<string> names;  // of the globals
};

struct Loop {
    int tries;                         // koshish open outside the loop
    vector<size_t> breaks, continues;  // jumps to fill in later
};

Op mathOp(const string& k) {
    static const map<string, Op> ops = {
        {"+", Op::ADD}, {"-", Op::SUB}, {"*", Op::MUL}, {"/", Op::DIV},
        {"%", Op::MOD}, {"==", Op::EQ}, {"!=", Op::NE}, {"<", Op::LT},
        {">", Op::GT}, {"<=", Op::LE}, {">=", Op::GE}};
    return ops.at(k);
}

struct Compiler {
    Slots& globals;
    Slots locals;
    set<string> outer;  // names marked with "bahar"
    Code code;
    vector<Loop> loops;
    bool inKaam = false;
    int hidden = 0;
    int tries = 0;  // how many koshish blocks we are inside

    size_t add(Op op, Loc line, const string& name = "", size_t arg = 0,
               Value v = Value()) {
        code.push_back({op, line, name, arg, v});
        return code.size() - 1;
    }
    void load(const string& name, Loc line) {
        size_t g = slotOf(globals, name);
        auto local = locals.find(name);
        if (local == locals.end()) {
            add(Op::LOAD_GLOBAL, line, name, g);
        } else {
            add(Op::LOAD_LOCAL, line, name, local->second);
            code.back().global = g;  // used if the local is not set yet
        }
    }
    void store(const string& name, Loc line) {
        if (inKaam && !outer.count(name))
            add(Op::STORE_LOCAL, line, name, slotOf(locals, name));
        else
            add(Op::STORE_GLOBAL, line, name, slotOf(globals, name));
    }
    void findOuter(const Node& n) {
        if (n.kind == "bahar") outer.insert(n.text);
        for (const auto& k : n.kids) findOuter(*k);
    }
    // find every variable a kaam creates, before compiling it
    void findLocals(const Node& n) {
        if ((n.kind == "rakho" || n.kind == "declare" || n.kind == "har" || n.kind == "koshish")
            && !outer.count(n.text))
            slotOf(locals, n.text);
        for (const auto& k : n.kids) findLocals(*k);
    }
    void here(size_t jump) { code[jump].arg = code.size(); }
    void kids(const Node& n) {
        for (const auto& k : n.kids) emit(*k);
    }

    void emit(const Node& n) {
        const string& k = n.kind;
        Loc line = n.loc;

        if (k == "program" || k == "block") {
            kids(n);
        } else if (k == "number") {
            add(Op::PUSH, line, "", 0, Value(strtod(n.text.c_str(), nullptr)));
        } else if (k == "bool") {
            add(Op::PUSH, line, "", 0, Value::boolean(n.text == "sach"));
        } else if (k == "khali") {
            add(Op::PUSH, line);
        } else if (k == "string") {
            add(Op::PUSH, line, "", 0, Value(n.text));
        } else if (k == "name") {
            load(n.text, line);
        } else if (k == "rakho") {
            kids(n);
            store(n.text, line);
        } else if (k == "declare") {
            kids(n);
            bool local = inKaam && !outer.count(n.text);
            add(Op::DECLARE, line, n.text,
                slotOf(local ? locals : globals, n.text));
            code.back().flags = n.flags;
            code.back().local = local;
        } else if (k == "undo") {
            bool local = inKaam && !outer.count(n.text);
            if (local && !locals.count(n.text))
                throw at(line) + "bahar wala badalna hai to 'bahar_wala " + n.text +
                    "' likho";
            add(Op::UNDO, line, n.text,
                slotOf(local ? locals : globals, n.text));
            code.back().local = local;
        } else if (k == "repeat") {
            repeat(n);
        } else if (k == "call" && n.text == "pichla") {
            if (n.kids.size() != 1 || n.kids[0]->kind != "name")
                throw at(line) + "aise likho: pichla(score)";
            const string& var = n.kids[0]->text;
            size_t g = slotOf(globals, var);
            bool local = locals.count(var) > 0;
            add(Op::PREVIOUS, line, var, local ? locals[var] : g);
            code.back().global = g;
            code.back().local = local;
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
            add(Op::PUSH, line, "", 0, Value::boolean(k == "ya"));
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
            if (loops.empty()) throw at(line) + (k == "agla" ? "aage_badho" : "roko") +
                    " sirf loop ke andar";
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
            store(n.text, line);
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
        } else if (k == "bahar") {
            // no bytecode needed, it only changes where rakho stores
            if (!inKaam) throw at(line) + "bahar_wala sirf kaam ke andar";
        } else if (k == "kaam") {
            throw at(line) + "kaam yahan nahi ban sakta";
        } else {  // + - * / % == != < > <= >=
            kids(n);
            add(mathOp(k), line);
        }
    }

    void finishLoop(size_t continueAt) {
        for (size_t j : loops.back().breaks) here(j);
        for (size_t j : loops.back().continues) code[j].arg = continueAt;
        loops.pop_back();
    }

    // n baar karo: a loop with a secret counter
    void repeat(const Node& n) {
        Loc line = n.loc;
        string id = to_string(hidden++);
        string times = "#times" + id, i = "#count" + id;
        emit(*n.kids[0]);
        add(Op::COUNT, line);
        store(times, line);
        add(Op::PUSH, line, "", 0, Value(0.0));
        store(i, line);
        size_t start = code.size();
        load(i, line);
        load(times, line);
        add(Op::LT, line);
        size_t exit = add(Op::JUMP_IF_FALSE, line);
        loops.push_back({tries, {}, {}});
        emit(*n.kids[1]);
        size_t step = code.size();
        load(i, line);
        add(Op::PUSH, line, "", 0, Value(1.0));
        add(Op::ADD, line);
        store(i, line);
        add(Op::JUMP, line, "", start);
        here(exit);
        finishLoop(step);
    }

    // har x mein seq  is a jabtak loop with two secret variables
    void forLoop(const Node& n) {
        Loc line = n.loc;
        string id = to_string(hidden++);
        string seq = "#seq" + id, i = "#i" + id;
        emit(*n.kids[0]);
        add(Op::CALL, line, "#items", 1);
        store(seq, line);
        add(Op::PUSH, line, "", 0, Value(0.0));
        store(i, line);
        size_t start = code.size();
        load(i, line);
        load(seq, line);
        add(Op::CALL, line, "lambai", 1);
        add(Op::LT, line);
        size_t exit = add(Op::JUMP_IF_FALSE, line);
        load(seq, line);
        load(i, line);
        add(Op::INDEX, line);
        store(n.text, line);
        loops.push_back({tries, {}, {}});
        emit(*n.kids[1]);
        size_t step = code.size();
        load(i, line);
        add(Op::PUSH, line, "", 0, Value(1.0));
        add(Op::ADD, line);
        store(i, line);
        add(Op::JUMP, line, "", start);
        here(exit);
        finishLoop(step);
    }
};

vector<string> namesOf(const Slots& slots) {
    vector<string> names(slots.size());
    for (const auto& pair : slots) names[pair.second] = pair.first;
    return names;
}

// connect every call to its kaam, so the VM need not search by name
void link(Code& code, const Program& program) {
    for (Instr& in : code) {
        if (in.op != Op::CALL) continue;
        auto it = program.functions.find(in.name);
        if (it != program.functions.end()) in.fn = &it->second;
    }
}

// adds to a program; interactive mode calls this again and again
void compile(const Node& root, Program& program, Slots& globals,
             bool interactive) {
    Compiler top{globals};
    for (const auto& n : root.kids) {
        if (n->kind != "kaam") {
            top.emit(*n);
            continue;
        }
        if (builtinList().count(n->text) || n->text == "pichla" ||
            (!interactive && program.functions.count(n->text)))
            throw at(n->loc) + "ye naam pehle se hai: " + n->text;
        Compiler inner{globals};
        inner.inKaam = true;
        Function f;
        for (const auto& p : n->kids[0]->kids)
            f.params.push_back(slotOf(inner.locals, p->text));
        inner.findOuter(*n->kids[1]);
        for (const auto& p : n->kids[0]->kids)
            if (inner.outer.count(p->text))
                throw at(n->loc) + "parameter bahar nahi ho sakta: " + p->text;
        inner.findLocals(*n->kids[1]);
        inner.emit(*n->kids[1]);
        inner.add(Op::PUSH, n->loc);  // "wapas khali" at the end
        inner.add(Op::RETURN, n->loc);
        f.locals = inner.locals.size();
        f.code = inner.code;
        f.names = namesOf(inner.locals);
        program.functions[n->text] = f;
    }
    program.main = top.code;
    program.globals = globals.size();
    program.names = namesOf(globals);
    link(program.main, program);
    for (auto& pair : program.functions) link(pair.second.code, program);
}