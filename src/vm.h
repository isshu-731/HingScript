#pragma once
#include <cmath>
#include <iostream>
#include "compiler.h"

struct Powers {
    int flags = 0;
    double low = 0, high = 0;  // for had
    vector<Value> history;     // for yaad
};

struct Slot {
    bool set = false;
    Value value;
    shared_ptr<Powers> powers;  // most variables have none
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
            try {
                a = Value::boolean(same(a, b) == (op == Op::EQ));
            } catch (const string& error) {
                fail(error);
            }
            return;
        }
        if (a.kind == Kind::TEXT && b.kind == Kind::TEXT) {
            const string &s = *a.text, &t = *b.text;
            if (op == Op::ADD) { a = Value(s + t); return; }
            if (op == Op::LT) { a = Value::boolean(s < t); return; }
            if (op == Op::GT) { a = Value::boolean(s > t); return; }
            if (op == Op::LE) { a = Value::boolean(s <= t); return; }
            if (op == Op::GE) { a = Value::boolean(s >= t); return; }
        }
        if (a.kind != Kind::NUMBER || b.kind != Kind::NUMBER)
            fail(op == Op::ADD && (a.kind == Kind::TEXT || b.kind == Kind::TEXT)
                     ? "text ke saath jodne ke liye shabd() lagao"
                     : "is hisaab ke liye do number chahiye");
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

    Key lookup(const Value& v) {
        try {
            return toKey(v);
        } catch (const string& error) {
            fail(error);
        }
        return {};
    }

    Value index(const Value& box, const Value& key) {
        if (box.kind == Kind::LIST)
            return (*box.list)[position(key, box.list->size())];
        if (box.kind == Kind::TEXT)
            return Value(string(1, (*box.text)[position(key, box.text->size())]));
        if (box.kind != Kind::DICT) fail("list, text ya dictionary chahiye");
        auto it = box.dict->find(lookup(key));
        if (it == box.dict->end()) fail("chabi nahi mili: " + show(key));
        return it->second;
    }

    // nazar: tell about every change
    void announce(const Slot& slot, const Value& v, const string& name) {
        if (!slot.powers || !(slot.powers->flags & NAZAR)) return;
        if (midLine) cout << "\n";
        cout << "[nazar] " << name << ": " << show(slot.value) << " -> "
             << show(v) << "\n";
        midLine = false;
    }

    Value limit(const Powers& p, const Value& v, const string& name) {
        if (!(p.flags & HAD)) return v;
        if (v.kind != Kind::NUMBER) fail("'" + name + "' mein sirf number");
        return Value(fmin(fmax(v.num, p.low), p.high));
    }

    // every change of a variable comes through here
    void write(Slot& slot, Value v, const string& name) {
        if (slot.powers) {
            Powers& p = *slot.powers;
            if (p.flags & PAKKA)
                fail("'" + name + "' pakka hai, badal nahi sakta");
            v = limit(p, v, name);
            if (p.flags & YAAD) {
                p.history.push_back(slot.value);
                if (p.history.size() > 100) p.history.erase(p.history.begin());
            }
            announce(slot, v, name);
        }
        slot.value = move(v);
        slot.set = true;
    }

    void declare(Slot& slot, const Instr& in) {
        if (slot.powers && (slot.powers->flags & PAKKA))
            fail("'" + in.name + "' pakka hai, badal nahi sakta");
        Value v = pop();
        auto p = make_shared<Powers>();
        p->flags = in.flags;
        if (in.flags & HAD) {
            Value high = pop(), low = pop();
            if (high.kind != Kind::NUMBER || low.kind != Kind::NUMBER ||
                !(low.num <= high.num))
                fail("had(chhota, bada) mein do sahi number do");
            p->low = low.num;
            p->high = high.num;
        }
        slot.value = limit(*p, v, in.name);
        slot.powers = p;
        slot.set = true;
    }

    Powers& remembers(Slot& slot, const Instr& in) {
        if (!slot.set) missing(in.name);
        if (!slot.powers || !(slot.powers->flags & YAAD))
            fail("'" + in.name + "' yaad wala nahi hai, 'yaad rakho' likho");
        return *slot.powers;
    }

    // how many letters must change to turn a into b
    static size_t distance(const string& a, const string& b) {
        vector<size_t> row(b.size() + 1);
        for (size_t j = 0; j <= b.size(); j++) row[j] = j;
        for (size_t i = 1; i <= a.size(); i++) {
            size_t corner = row[0];
            row[0] = i;
            for (size_t j = 1; j <= b.size(); j++) {
                size_t above = row[j];
                row[j] = min({above + 1, row[j - 1] + 1,
                              corner + (a[i - 1] != b[j - 1])});
                corner = above;
            }
        }
        return row[b.size()];
    }

    // the closest known name, to suggest for a typing mistake
    string closest(const string& wrong, const vector<string>& names) {
        string best;
        size_t score = wrong.size() > 3 ? 3 : 2;
        for (const string& n : names) {
            if (n.empty() || n[0] == '#' || n == wrong) continue;
            size_t d = distance(wrong, n);
            if (d < score) { score = d; best = n; }
        }
        return best.empty() ? "" : ". Kya aap '" + best + "' likhna chahte the?";
    }

    void missing(const string& name) {
        vector<string> known;
        for (size_t i = 0; i < program.names.size(); i++)
            if (frames.front().vars[i].set) known.push_back(program.names[i]);
        for (const auto& pair : program.functions)
            if (&pair.second.code == frames.back().code)
                known.insert(known.end(), pair.second.names.begin(),
                             pair.second.names.end());
        fail("'" + name + "' nahi mila" + closest(name, known));
    }

    void load(const Slot& slot, const Instr& in) {
        if (!slot.set) missing(in.name);
        stack.push_back(slot.value);
    }

    void call(const Instr& in) {
        List args(stack.end() - in.arg, stack.end());
        stack.resize(stack.size() - in.arg);
        if (!in.fn) {  // not your kaam, so it must be built in
            if (!builtinList().count(in.name)) {
                vector<string> known;
                for (const auto& pair : program.functions)
                    known.push_back(pair.first);
                for (const auto& pair : builtinList())
                    known.push_back(pair.first);
                static const map<string, string> renamed = {
                    {"number", "ank"}, {"text", "shabd"}, {"pehle_ka", "pichla"},
                    {"random", "koi_bhi"}, {"min", "sabse_chhota"},
                    {"max", "sabse_bada"}};
                if (renamed.count(in.name))
                    fail("'" + in.name + "' ab '" + renamed.at(in.name) +
                         "' hai");
                fail("'" + in.name + "' naam ka kaam nahi hai" +
                     closest(in.name, known));
            }
            try {
                stack.push_back(callBuiltin(in.name, args));
            } catch (const string& error) {
                // add the kaam's name, unless the message has it already
                fail(error.rfind(in.name, 0) == 0 ? error
                                                  : in.name + ": " + error);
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
                write(frames.front().vars[in.arg], pop(), in.name);
                break;
            case Op::STORE_LOCAL:
                write(frame.vars[in.arg], pop(), in.name);
                break;
            case Op::DECLARE:
                declare(in.local ? frame.vars[in.arg]
                                 : frames.front().vars[in.arg], in);
                break;
            case Op::COUNT:
                if (stack.back().kind != Kind::NUMBER)
                    fail("'baar' se pehle number chahiye");
                break;
            case Op::PREVIOUS: {
                Slot* slot = &frames.front().vars[in.global];
                if (in.local && frame.vars[in.arg].set) slot = &frame.vars[in.arg];
                Powers& p = remembers(*slot, in);
                stack.push_back(p.history.empty() ? Value() : p.history.back());
                break;
            }
            case Op::UNDO: {
                Slot& slot = in.local ? frame.vars[in.arg]
                                      : frames.front().vars[in.arg];
                Powers& p = remembers(slot, in);
                if (p.history.empty())
                    fail("'" + in.name + "' ki koi purani value nahi hai");
                announce(slot, p.history.back(), in.name);
                slot.value = p.history.back();
                p.history.pop_back();
                break;
            }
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
                v.dict = share(new Dict);
                size_t first = stack.size() - in.arg * 2;
                for (size_t i = first; i < stack.size(); i += 2)
                    (*v.dict)[lookup(stack[i])] = stack[i + 1];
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
                    (*box.dict)[lookup(key)] = v;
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