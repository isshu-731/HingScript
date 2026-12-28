#pragma once
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>
using namespace std;

struct Key {
    int kind;
    double num;
    string text;
    bool operator<(const Key& o) const {
        return tie(kind, num, text) < tie(o.kind, o.num, o.text);
    }
};

struct Value;
using List = vector<Value>;
using Dict = map<Key, Value>;

enum class Kind { NONE, BOOL, NUMBER, TEXT, LIST, DICT };

template <class T>
shared_ptr<T> share(T* object) {
    return shared_ptr<T>(object, [](T* dead) {
        static vector<T*> waiting;
        static bool busy = false;
        waiting.push_back(dead);
        if (busy) return;  // the loop below will get to it
        busy = true;
        while (!waiting.empty()) {
            T* next = waiting.back();
            waiting.pop_back();
            delete next;
        }
        busy = false;
    });
}

struct Value {
    Kind kind = Kind::NONE;  // "khali" unless given something
    double num = 0;          // numbers, and 1/0 for sach/jhooth
    shared_ptr<const string> text;
    shared_ptr<List> list;   // shared, so changes are seen everywhere
    shared_ptr<Dict> dict;

    Value() {}
    Value(double n) : kind(Kind::NUMBER), num(n) {}
    Value(const string& s)
        : kind(Kind::TEXT), text(make_shared<const string>(s)) {}
    static Value boolean(bool b) {
        Value v;
        v.kind = Kind::BOOL;
        v.num = b;
        return v;
    }
    static Value makeList(const List& items = {}) {
        Value v;
        v.kind = Kind::LIST;
        v.list = share(new List(items));
        return v;
    }
};

string show(const Value& v, int depth = 0) {
    if (v.kind == Kind::NONE) return "khali";
    if (v.kind == Kind::BOOL) return v.num ? "sach" : "jhooth";
    if (v.kind == Kind::TEXT) return *v.text;
    if (v.kind == Kind::NUMBER) {
        char buf[32];
        snprintf(buf, sizeof buf, "%.15g", v.num);
        return buf;
    }
    if (depth > 20) return "...";
    string out;
    if (v.kind == Kind::LIST) {
        for (const Value& item : *v.list)
            out += (out.empty() ? "" : ", ") + show(item, depth + 1);
        return "[" + out + "]";
    }
    for (const auto& pair : *v.dict) {
        const Key& k = pair.first;
        Value key = k.kind == (int)Kind::TEXT ? Value(k.text) : Value(k.num);
        key.kind = (Kind)k.kind;
        out += (out.empty() ? "" : ", ") + show(key) + ": " +
               show(pair.second, depth + 1);
    }
    return "{" + out + "}";
}

bool truth(const Value& v) {
    if (v.kind == Kind::TEXT) return !v.text->empty();
    if (v.kind == Kind::LIST) return !v.list->empty();
    if (v.kind == Kind::DICT) return !v.dict->empty();
    return v.num != 0;  // khali is 0, so it is false
}

bool same(const Value& a, const Value& b, int depth = 0) {
    if (depth > 200) throw string("compare ke liye bahut gehra hai");
    if (a.kind != b.kind) return false;
    if (a.kind == Kind::TEXT) return *a.text == *b.text;
    if (a.kind == Kind::LIST) {
        if (a.list == b.list) return true;  // the very same list
        if (a.list->size() != b.list->size()) return false;
        for (size_t i = 0; i < a.list->size(); i++)
            if (!same((*a.list)[i], (*b.list)[i], depth + 1)) return false;
        return true;
    }
    if (a.kind == Kind::DICT) {
        if (a.dict == b.dict) return true;
        if (a.dict->size() != b.dict->size()) return false;
        for (const auto& pair : *a.dict) {
            auto other = b.dict->find(pair.first);
            if (other == b.dict->end() ||
                !same(pair.second, other->second, depth + 1)) return false;
        }
        return true;
    }
    return a.num == b.num;
}

// turns "12.5" into a number; returns false for other text
bool toNumber(const string& s, double& out) {
    if (s.find_first_not_of("0123456789.-") != string::npos) return false;
    char* end = nullptr;
    out = strtod(s.c_str(), &end);
    return !s.empty() && *end == '\0';
}