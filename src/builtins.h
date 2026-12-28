#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <thread>
#include "value.h"

string readFile(const string& path) {
    ifstream file(path);
    if (!file) throw "File nahi mili: " + path;
    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// every built-in kaam and how many values it takes (min, max)
const map<string, pair<size_t, size_t>>& builtinList() {
    static const map<string, pair<size_t, size_t>> list = {
        {"poocho", {0, 1}}, {"lambai", {1, 1}}, {"jodo", {2, 2}},
        {"nikalo", {1, 1}}, {"ank", {1, 1}}, {"shabd", {1, 1}},
        {"chabi", {1, 1}},  {"hai", {2, 2}},    {"padho", {1, 1}},
        {"likho", {2, 2}},  {"kism", {1, 1}},   {"ruko", {1, 1}},
        {"samay", {0, 0}},  {"tareekh", {0, 0}}, {"koi_bhi", {2, 2}},
        {"jad", {1, 1}},    {"ghaat", {2, 2}},  {"gol", {1, 1}},
        {"neeche", {1, 1}}, {"upar", {1, 1}},   {"abs", {1, 1}},
        {"sabse_chhota", {2, 2}},    {"sabse_bada", {2, 2}},    {"todo", {2, 2}},
        {"milao", {2, 2}},  {"bade", {1, 1}},   {"chhote", {1, 1}},
        {"saaf", {1, 1}},   {"dhundo", {2, 2}}, {"badlo", {3, 3}},
        {"hissa", {3, 3}},  {"kram", {1, 1}},   {"#items", {1, 1}}};
    return list;
}

void need(const Value& v, Kind kind, const string& what) {
    if (v.kind != kind) throw what + " chahiye";
}
double num(const Value& v) { need(v, Kind::NUMBER, "number"); return v.num; }
const string& str(const Value& v) { need(v, Kind::TEXT, "text"); return *v.text; }
List& items(const Value& v) { need(v, Kind::LIST, "list"); return *v.list; }

Key toKey(const Value& v) {
    if (v.kind == Kind::TEXT) return {(int)v.kind, 0, *v.text};
    if ((v.kind == Kind::NUMBER || v.kind == Kind::BOOL) && v.num == v.num)
        return {(int)v.kind, v.num, ""};
    throw string("chabi number, text ya boolean honi chahiye");
}

Value keys(const Value& d) {
    need(d, Kind::DICT, "dictionary");
    Value out = Value::makeList();
    for (const auto& pair : *d.dict) {
        const Key& k = pair.first;
        Value v = k.kind == (int)Kind::TEXT ? Value(k.text) : Value(k.num);
        v.kind = (Kind)k.kind;
        out.list->push_back(v);
    }
    return out;
}

Value callBuiltin(const string& fn, const List& a) {
    auto entry = builtinList().find(fn);
    if (entry == builtinList().end()) throw "kaam nahi mila: " + fn;
    if (a.size() < entry->second.first || a.size() > entry->second.second)
        throw fn + " ko galat ginti mein value mili";

    if (fn == "poocho") {
        if (!a.empty()) cout << show(a[0]);
        cout << flush;
        string s;
        if (!getline(cin, s)) return Value();
        return Value(s);
    }
    if (fn == "#items") {
        if (a[0].kind == Kind::DICT) return keys(a[0]);
        if (a[0].kind != Kind::LIST && a[0].kind != Kind::TEXT)
            throw string("har ko list chahiye");
        return a[0];
    }
    if (fn == "lambai") {
        if (a[0].kind == Kind::LIST) return Value((double)a[0].list->size());
        if (a[0].kind == Kind::DICT) return Value((double)a[0].dict->size());
        return Value((double)str(a[0]).size());
    }
    if (fn == "jodo") { items(a[0]).push_back(a[1]); return Value(); }
    if (fn == "nikalo") {
        List& l = items(a[0]);
        if (l.empty()) throw string("list khali hai");
        Value last = l.back();
        l.pop_back();
        return last;
    }
    if (fn == "ank") {
        if (a[0].kind == Kind::NUMBER || a[0].kind == Kind::BOOL)
            return Value(a[0].num);
        double n;
        string t = str(a[0]);
        size_t from = t.find_first_not_of(" \t\r\n");
        t = from == string::npos
                ? ""
                : t.substr(from, t.find_last_not_of(" \t\r\n") - from + 1);
        if (!toNumber(t, n)) throw "number nahi hai: '" + str(a[0]) + "'";
        return Value(n);
    }
    if (fn == "shabd") return Value(show(a[0]));
    if (fn == "kism") {
        static const char* names[] = {"khali", "boolean", "number",
                                      "text", "list", "dictionary"};
        return Value(string(names[(int)a[0].kind]));
    }
    if (fn == "chabi") return keys(a[0]);
    if (fn == "hai") {
        need(a[0], Kind::DICT, "dictionary");
        return Value::boolean(a[0].dict->count(toKey(a[1])) > 0);
    }
    if (fn == "padho") return Value(readFile(str(a[0])));
    if (fn == "likho") {
        ofstream file(str(a[0]));
        file << show(a[1]);
        if (!file) throw string("file likh nahi paye");
        return Value();
    }

    // time and random
    if (fn == "ruko") {
        double seconds = num(a[0]);
        if (!(seconds >= 0 && seconds <= 86400))
            throw string("ruko: 0 se 86400 second");
        cout << flush;
        this_thread::sleep_for(chrono::duration<double>(seconds));
        return Value();
    }
    if (fn == "samay") return Value((double)time(nullptr));
    if (fn == "tareekh") {
        time_t now = time(nullptr);
        char buf[32];
        strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", localtime(&now));
        return Value(string(buf));
    }
    if (fn == "koi_bhi") {
        static mt19937 engine(random_device{}());
        double low = ceil(num(a[0])), high = floor(num(a[1]));
        if (!(low <= high && fabs(low) <= 1e15 && fabs(high) <= 1e15))
            throw string("koi_bhi: galat range");
        uniform_int_distribution<long long> pick((long long)low,
                                                 (long long)high);
        return Value((double)pick(engine));
    }

    // maths
    if (fn == "jad") {
        if (num(a[0]) < 0) throw string("negative ka jad nahi");
        return Value(sqrt(a[0].num));
    }
    if (fn == "ghaat") return Value(pow(num(a[0]), num(a[1])));
    if (fn == "gol") return Value(round(num(a[0])));
    if (fn == "neeche") return Value(floor(num(a[0])));
    if (fn == "upar") return Value(ceil(num(a[0])));
    if (fn == "abs") return Value(fabs(num(a[0])));
    if (fn == "sabse_chhota") return Value(fmin(num(a[0]), num(a[1])));
    if (fn == "sabse_bada") return Value(fmax(num(a[0]), num(a[1])));

    // lists
    if (fn == "kram") {  // sorted copy
        List copy = items(a[0]);
        for (const Value& v : copy)
            if (v.kind != copy[0].kind ||
                (v.kind != Kind::NUMBER && v.kind != Kind::TEXT))
                throw string("kram: sirf number ya sirf text");
        sort(copy.begin(), copy.end(), [](const Value& x, const Value& y) {
            return x.kind == Kind::TEXT ? *x.text < *y.text : x.num < y.num;
        });
        return Value::makeList(copy);
    }
    if (fn == "milao") {  // list -> text
        string out, between = str(a[1]);
        bool first = true;
        for (const Value& v : items(a[0])) {
            if (!first) out += between;
            out += show(v);
            first = false;
        }
        return Value(out);
    }

    // text
    string s = str(a[0]);
    if (fn == "bade") {
        for (char& c : s) c = toupper((unsigned char)c);
        return Value(s);
    }
    if (fn == "chhote") {
        for (char& c : s) c = tolower((unsigned char)c);
        return Value(s);
    }
    if (fn == "saaf") {  // remove spaces at both ends
        size_t from = s.find_first_not_of(" \t\r\n");
        if (from == string::npos) return Value(string());
        size_t to = s.find_last_not_of(" \t\r\n");
        return Value(s.substr(from, to - from + 1));
    }
    if (fn == "dhundo") {
        size_t at = s.find(str(a[1]));
        return Value(at == string::npos ? -1.0 : (double)at);
    }
    if (fn == "badlo") {
        const string &old = str(a[1]), &fresh = str(a[2]);
        if (old.empty()) return Value(s);
        for (size_t p = s.find(old); p != string::npos;
             p = s.find(old, p + fresh.size()))
            s.replace(p, old.size(), fresh);
        return Value(s);
    }
    if (fn == "hissa") {  // hissa(text, start, length)
        double start = num(a[1]), length = num(a[2]);
        if (!(start >= 0 && start <= s.size() && length >= 0))
            throw string("hissa: galat jagah");
        return Value(s.substr((size_t)start,
                              (size_t)fmin(length, (double)s.size())));
    }
    // only "todo" is left: text -> list
    const string& by = str(a[1]);
    if (by.empty()) throw string("todo: alag karne wala text do");
    Value out = Value::makeList();
    size_t from = 0, p;
    while ((p = s.find(by, from)) != string::npos) {
        out.list->push_back(Value(s.substr(from, p - from)));
        from = p + by.size();
    }
    out.list->push_back(Value(s.substr(from)));
    return out;
}