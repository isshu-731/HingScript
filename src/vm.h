#pragma once
#include <cmath>
#include <fstream>
#include <iostream>
#include "compiler.h"

struct Frame {
    const Code* code;
    size_t ip;
    map<string, Value> vars;
};

struct Handler {  // where to go if an error happens
    size_t frames, stack, ip;
};

struct VM {
    const Program& program;
    vector<Value> stack;
    vector<Frame> frames;
    int line = 0;
    vector<Handler> handlers;

    void fail(const string& msg) { throw at(line) + msg; }
    Value pop() {
        Value v = stack.back();
        stack.pop_back();
        return v;
    }
    void need(const Value& v, Kind kind, const string& what) {
        if (v.kind != kind) fail(what + " chahiye");
    }
    size_t position(const Value& i, size_t size) {
        need(i, Kind::NUMBER, "index mein number");
        if (i.num < 0 || i.num >= size || i.num != floor(i.num))
            fail("galat index " + show(i));
        return (size_t)i.num;
    }

    Value math(const string& op, const Value& a, const Value& b) {
        if (op == "==") return Value(same(a, b) ? 1.0 : 0.0);
        if (op == "!=") return Value(same(a, b) ? 0.0 : 1.0);
        if (a.kind == Kind::TEXT && b.kind == Kind::TEXT) {
            if (op == "+") return Value(a.text + b.text);
            if (op == "<") return Value(a.text < b.text ? 1.0 : 0.0);
            if (op == ">") return Value(a.text > b.text ? 1.0 : 0.0);
        }
        if (a.kind != Kind::NUMBER || b.kind != Kind::NUMBER)
            fail("'" + op + "' ke liye do number chahiye");
        double x = a.num, y = b.num;
        if ((op == "/" || op == "%") && y == 0)
            fail("zero se divide nahi kar sakte");
        if (op == "+") return Value(x + y);
        if (op == "-") return Value(x - y);
        if (op == "*") return Value(x * y);
        if (op == "/") return Value(x / y);
        if (op == "%") return Value(fmod(x, y));
        if (op == "<") return Value(x < y ? 1.0 : 0.0);
        if (op == ">") return Value(x > y ? 1.0 : 0.0);
        if (op == "<=") return Value(x <= y ? 1.0 : 0.0);
        return Value(x >= y ? 1.0 : 0.0);
    }

    Value index(const Value& box, const Value& key) {
        if (box.kind == Kind::LIST)
            return (*box.list)[position(key, box.list->size())];
        if (box.kind == Kind::TEXT)
            return Value(string(1, box.text[position(key, box.text.size())]));
        need(box, Kind::DICT, "list, text ya dictionary");
        auto it = box.dict->find(show(key));
        if (it == box.dict->end()) fail("chabi nahi mili: " + show(key));
        return it->second;
    }

    Value keys(const Value& d) {
        need(d, Kind::DICT, "dictionary");
        Value out;
        out.kind = Kind::LIST;
        out.list = make_shared<List>();
        for (const auto& pair : *d.dict) out.list->push_back(Value(pair.first));
        return out;
    }

    Value builtin(const string& fn, const List& a) {
        auto count = [&](size_t n) {
            if (a.size() != n)
                fail(fn + " ko " + to_string(n) + " value chahiye");
        };
        if (fn == "poocho") {
            if (a.size() > 1) fail("poocho ko 1 se zyada value nahi");
            if (!a.empty()) cout << show(a[0]) << flush;
            string s;
            getline(cin, s);
            double n;
            return toNumber(s, n) ? Value(n) : Value(s);
        }
        if (fn == "#items") {
            if (a[0].kind == Kind::DICT) return keys(a[0]);
            if (a[0].kind == Kind::NUMBER) fail("har ko list chahiye");
            return a[0];
        }
        if (fn == "lambai") {
            count(1);
            if (a[0].kind == Kind::LIST) return Value((double)a[0].list->size());
            if (a[0].kind == Kind::DICT) return Value((double)a[0].dict->size());
            need(a[0], Kind::TEXT, "list ya text");
            return Value((double)a[0].text.size());
        }
        if (fn == "jodo") {
            count(2);
            need(a[0], Kind::LIST, "list");
            a[0].list->push_back(a[1]);
            return Value();
        }
        if (fn == "nikalo") {
            count(1);
            need(a[0], Kind::LIST, "list");
            if (a[0].list->empty()) fail("list khali hai");
            Value last = a[0].list->back();
            a[0].list->pop_back();
            return last;
        }
        if (fn == "number") {
            count(1);
            double n;
            if (!toNumber(show(a[0]), n)) fail("number nahi hai: " + show(a[0]));
            return Value(n);
        }
        if (fn == "text") { count(1); return Value(show(a[0])); }
        if (fn == "chabi") { count(1); return keys(a[0]); }
        if (fn == "hai") {
            count(2);
            need(a[0], Kind::DICT, "dictionary");
            return Value(a[0].dict->count(show(a[1])) ? 1.0 : 0.0);
        }
        if (fn == "padho") {
            count(1);
            return Value(readFile(show(a[0])));
        }
        if (fn == "likho") {
            count(2);
            ofstream file(show(a[0]));
            file << show(a[1]);
            if (!file) fail("file likh nahi paye");
            return Value();
        }
        fail("kaam nahi mila: " + fn);
        return Value();
    }

    void call(const Instr& in) {
        List args(stack.end() - in.arg, stack.end());
        stack.resize(stack.size() - in.arg);
        auto it = program.functions.find(in.name);
        if (it == program.functions.end()) {
            stack.push_back(builtin(in.name, args));
            return;
        }
        const Function& f = it->second;
        if (f.params.size() != args.size())
            fail(in.name + " ko " + to_string(f.params.size()) + " value chahiye");
        if (frames.size() >= 1000) fail("bahut zyada recursion");
        Frame fresh{&f.code, 0, {}};
        for (size_t i = 0; i < args.size(); i++)
            fresh.vars[f.params[i]] = args[i];
        frames.push_back(fresh);
    }

    void run() {
        frames.push_back({&program.main, 0, {}});
        while (true) {
            try {
                if (!step()) break;
            } catch (const string& error) {
                if (handlers.empty()) throw;  // nobody is catching
                Handler h = handlers.back();
                handlers.pop_back();
                frames.resize(h.frames);
                stack.resize(h.stack);
                frames.back().ip = h.ip;
                stack.push_back(Value(error));
            }
        }
    }

    // runs one instruction; false means the program is over
    bool step() {
        Frame& frame = frames.back();
        if (frame.ip >= frame.code->size()) return false;
        const Instr& in = (*frame.code)[frame.ip++];
        line = in.line;
        switch (in.op) {
            case Op::PUSH: stack.push_back(in.value); break;
            case Op::LOAD: {
                auto& globals = frames.front().vars;
                if (frame.vars.count(in.name))
                    stack.push_back(frame.vars[in.name]);
                else if (globals.count(in.name))
                    stack.push_back(globals[in.name]);
                else fail("'" + in.name + "' nahi mila");
                break;
            }
            case Op::STORE: frame.vars[in.name] = pop(); break;
            case Op::POP: pop(); break;
            case Op::MATH: {
                Value b = pop(), a = pop();
                stack.push_back(math(in.name, a, b));
                break;
            }
            case Op::NEGATIVE: {
                Value v = pop();
                need(v, Kind::NUMBER, "number");
                stack.push_back(Value(-v.num));
                break;
            }
            case Op::NOT:
                stack.push_back(Value(truth(pop()) ? 0.0 : 1.0));
                break;
            case Op::PRINT: cout << show(pop()); break;
            case Op::JUMP: frame.ip = in.arg; break;
            case Op::JUMP_IF_FALSE:
                if (!truth(pop())) frame.ip = in.arg;
                break;
            case Op::LIST: {
                Value v;
                v.kind = Kind::LIST;
                v.list = make_shared<List>(stack.end() - in.arg, stack.end());
                stack.resize(stack.size() - in.arg);
                stack.push_back(v);
                break;
            }
            case Op::DICT: {
                Value v;
                v.kind = Kind::DICT;
                v.dict = make_shared<Dict>();
                size_t first = stack.size() - in.arg * 2;
                for (size_t i = first; i < stack.size(); i += 2)
                    (*v.dict)[show(stack[i])] = stack[i + 1];
                stack.resize(first);
                stack.push_back(v);
                break;
            }
            case Op::INDEX: {
                Value key = pop(), box = pop();
                stack.push_back(index(box, key));
                break;
            }
            case Op::SET_INDEX: {
                Value v = pop(), key = pop(), box = pop();
                if (box.kind == Kind::LIST) {
                    (*box.list)[position(key, box.list->size())] = v;
                } else {
                    need(box, Kind::DICT, "list ya dictionary");
                    (*box.dict)[show(key)] = v;
                }
                break;
            }
            case Op::CALL: call(in); break;
            case Op::RETURN:
                frames.pop_back();
                // forget koshish blocks of the kaam we just left
                while (!handlers.empty() && handlers.back().frames > frames.size())
                    handlers.pop_back();
                break;
            case Op::TRY:
                handlers.push_back({frames.size(), stack.size(), in.arg});
                break;
            case Op::END_TRY: handlers.pop_back(); break;
            case Op::THROW: fail(show(pop())); break;
        }
        return true;
    }
};