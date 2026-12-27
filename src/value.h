#pragma once
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>
using namespace std;

struct Value;
using List = vector<Value>;
using Dict = map<string, Value>;

enum class Kind { NUMBER, TEXT, LIST, DICT };

struct Value {
    Kind kind = Kind::NUMBER;
    double num = 0;
    string text;
    shared_ptr<List> list;  // shared, so changes are seen everywhere
    shared_ptr<Dict> dict;

    Value() {}
    Value(double n) : num(n) {}
    Value(const string& s) : kind(Kind::TEXT), text(s) {}
};

string show(const Value& v, int depth = 0) {
    if (v.kind == Kind::TEXT) return v.text;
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
    for (const auto& pair : *v.dict)
        out += (out.empty() ? "" : ", ") + pair.first + ": " +
               show(pair.second, depth + 1);
    return "{" + out + "}";
}

bool truth(const Value& v) {
    if (v.kind == Kind::NUMBER) return v.num != 0;
    if (v.kind == Kind::TEXT) return !v.text.empty();
    if (v.kind == Kind::LIST) return !v.list->empty();
    return !v.dict->empty();
}

bool same(const Value& a, const Value& b) {
    if (a.kind != b.kind) return false;
    if (a.kind == Kind::NUMBER) return a.num == b.num;
    return show(a) == show(b);
}

// turns "12.5" into a number; returns false for other text
bool toNumber(const string& s, double& out) {
    if (s.find_first_not_of("0123456789.-") != string::npos) return false;
    char* end = nullptr;
    out = strtod(s.c_str(), &end);
    return !s.empty() && *end == '\0';
}