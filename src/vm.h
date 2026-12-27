#pragma once
#include <cmath>
#include <iostream>
#include "compiler.h"

struct Slot {
    bool set = false;
    Value value;
};

struct Frame {
    const Code* code;
    size_t ip;
    vector<Slot> vars;  // found by number, not by name
};

struct Handler {  // where to go if an error happens
    size_t frames, stack, ip;
};

struct VM {
    const Program& program;
    vector<Value> stack;
    vector<Frame> frames;
    Loc loc = {0, 0};  // of the instruction now running
    vector<Handler> handlers;
    bool midLine = false;  // did the last print end without \n?

    void fail(const string& msg) { throw at(loc) + msg; }
    Value pop() {
        Value v = move(stack.back());
        stack.pop_back();
        return v;
    }
    size_t position(const Value& i, size_t size) {
        if (i.kind != Kind::NUMBER) fail("index mein number chahiye");
        if (i.num < 0 || i.num >= size || i.num != floor(i.num))
            fail("galat index " + show(i));
        return (size_t)i.num;
    }

    // takes two values off the stack and pushes the answer
    void math(Op op) {
        Value b = pop();
        Value& a = stack.back();  // the answer replaces it
        if (op == Op::EQ || op == Op::NE) {
            a = Value::boolean(same(a, b) == (op == Op::EQ));
            return;
        }
        if (a.kind == Kind::TEXT && b.kind == Kind::TEXT) {
            if (op == Op::ADD) { a.text += b.text; return; }
            if (op == Op::LT) { a = Value::boolean(a.text < b.text); return; }
            if (op == Op::GT) { a = Value::boolean(a.text > b.text); return; }
            if (op == Op::LE) { a = Value::boolean(a.text <= b.text); return; }
            if (op == Op::GE) { a = Value::boolean(a.text >= b.text); return; }
        }
        if (a.kind != Kind::NUMBER || b.kind != Kind::NUMBER)
            fail("is hisaab ke liye do number chahiye");
        double x = a.num, y = b.num;
        if ((op == Op::DIV || op == Op::MOD) && y == 0)
            fail("zero se divide nahi kar sakte");
        switch (op) {
            case Op::ADD: a.num = x + y; break;
            case Op::SUB: a.num = x - y; break;
            case Op::MUL: a.num = x * y; break;
            case Op::DIV: a.num = x / y; break;
            case Op::MOD: a.num = fmod(x, y); break;
            case Op::LT: a = Value::boolean(x < y); break;
            case Op::GT: a = Value::boolean(x > y); break;
            case Op::LE: a = Value::boolean(x <= y); break;
            default: a = Value::boolean(x >= y); break;
        }
    }

    Value index(const Value& box, const Value& key) {
        if (box.kind == Kind::LIST)
            return (*box.list)[position(key, box.list->size())];
        if (box.kind == Kind::TEXT)
            return Value(string(1, box.text[position(key, box.text.size())]));
        if (box.kind != Kind::DICT) fail("list, text ya dictionary chahiye");
        auto it = box.dict->find(show(key));
        if (it == box.dict->end()) fail("chabi nahi mili: " + show(key));
        return it->second;
    }

    void load(const Slot& slot, const Instr& in) {
        if (!slot.set) fail("'" + in.name + "' nahi mila");
        stack.push_back(slot.value);
    }

    void call(const Instr& in) {
        List args(stack.end() - in.arg, stack.end());
        stack.resize(stack.size() - in.arg);
        if (!in.fn) {  // not your kaam, so it must be built in
            try {
                stack.push_back(callBuiltin(in.name, args));
            } catch (const string& error) {
                fail(error);  // add the file and line
            }
            if (in.name == "poocho") midLine = false;
            return;
        }
        const Function& f = *in.fn;
        if (f.params.size() != args.size())
            fail(in.name + " ko " + to_string(f.params.size()) + " value chahiye");
        if (frames.size() >= 1000) fail("bahut zyada recursion");
        Frame fresh{&f.code, 0, vector<Slot>(f.locals)};
        for (size_t i = 0; i < args.size(); i++)
            fresh.vars[f.params[i]] = {true, args[i]};
        frames.push_back(move(fresh));
    }

    // runs program.main; global variables stay for the next run
    void run() {
        if (frames.empty()) frames.push_back({nullptr, 0, {}});
        frames.resize(1);
        frames[0].code = &program.main;
        frames[0].ip = 0;
        frames[0].vars.resize(program.globals);
        stack.clear();
        handlers.clear();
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
        loc = in.loc;
        switch (in.op) {
            case Op::PUSH: stack.push_back(in.value); break;
            case Op::LOAD_GLOBAL: load(frames.front().vars[in.arg], in); break;
            case Op::LOAD_LOCAL: {
                Slot& local = frame.vars[in.arg];
                load(local.set ? local : frames.front().vars[in.global], in);
                break;
            }
            case Op::STORE_GLOBAL:
                frames.front().vars[in.arg] = {true, pop()};
                break;
            case Op::STORE_LOCAL:
                frame.vars[in.arg] = {true, pop()};
                break;
            case Op::POP: pop(); break;
            case Op::ADD: case Op::SUB: case Op::MUL: case Op::DIV:
            case Op::MOD: case Op::EQ: case Op::NE: case Op::LT:
            case Op::GT: case Op::LE: case Op::GE:
                math(in.op);
                break;
            case Op::NEGATIVE: {
                Value v = pop();
                if (v.kind != Kind::NUMBER) fail("number chahiye");
                stack.push_back(Value(-v.num));
                break;
            }
            case Op::NOT:
                stack.push_back(Value::boolean(!truth(pop())));
                break;
            case Op::PRINT: {
                string out = show(pop());
                if (!out.empty()) midLine = out.back() != '\n';
                cout << out;
                break;
            }
            case Op::JUMP: frame.ip = in.arg; break;
            case Op::JUMP_IF_FALSE:
                if (!truth(pop())) frame.ip = in.arg;
                break;
            case Op::LIST: {
                Value v = Value::makeList(
                    List(stack.end() - in.arg, stack.end()));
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
                    if (box.kind != Kind::DICT) fail("list ya dictionary chahiye");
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