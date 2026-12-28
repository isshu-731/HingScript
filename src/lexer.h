#pragma once
#include <cctype>
#include <set>
#include <string>
#include <vector>
using namespace std;

enum class Type { KEYWORD, NAME, NUMBER, STRING, SYMBOL, END };

struct Loc {  // where something is in your code
    int file;
    int line;
};

vector<string> fileNames;  // every script that was read

int addFile(const string& name) {
    fileNames.push_back(name);
    return fileNames.size() - 1;
}

string at(Loc loc) {
    return fileNames[loc.file] + " line " + to_string(loc.line) + ": ";
}

struct Token {
    Type type;
    string text;
    Loc loc;
};

vector<Token> lex(const string& src, int file) {
    static const set<string> keywords = {
        "rakho", "dikhao", "agar", "warna", "jabtak", "har", "mein",
        "roko", "agla", "kaam", "wapas", "aur", "ya", "nahi", "lao",
        "sach", "jhooth",
        "koshish", "pakdo", "phenko", "bahar", "khali",
        "toh", "karo", "do", "wapas_lo", "khatam", "baar",
        "yaad", "pakka", "nazar", "had",
        "tabtak", "ke", "liye", "bahar_wala", "pehle_jaisa", "aage_badho"};
    vector<Token> out;
    // some editors put an invisible mark at the start of a file
    size_t i = src.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    int line = 1;
    auto digit = [&](size_t p) {
        return p < src.size() && isdigit((unsigned char)src[p]);
    };
    auto letter = [&](size_t p) {
        return p < src.size() &&
               (isalnum((unsigned char)src[p]) || src[p] == '_');
    };

    while (i < src.size()) {
        char c = src[i];
        if (c == '\n') { line++; i++; }
        else if (isspace((unsigned char)c)) { i++; }
        else if (c == '#') {
            while (i < src.size() && src[i] != '\n') i++;
        }
        else if (digit(i)) {
            size_t start = i;
            while (digit(i)) i++;
            if (i < src.size() && src[i] == '.' && digit(i + 1)) {
                i++;
                while (digit(i)) i++;
            }
            out.push_back({Type::NUMBER, src.substr(start, i - start), {file, line}});
        }
        else if (letter(i)) {
            size_t start = i;
            while (letter(i)) i++;
            string word = src.substr(start, i - start);
            Type t = keywords.count(word) ? Type::KEYWORD : Type::NAME;
            out.push_back({t, word, {file, line}});
        }
        else if (c == '"') {
            string text;
            i++;
            while (i < src.size() && src[i] != '"' && src[i] != '\n') {
                if (src[i] == '\\' && i + 1 < src.size()) {
                    char e = src[++i];
                    if (e == 'n') text += '\n';
                    else if (e == 't') text += '\t';
                    else if (e == '"' || e == '\\') text += e;
                    else throw at({file, line}) + "galat \\ code";
                } else {
                    text += src[i];
                }
                i++;
            }
            if (i >= src.size() || src[i] != '"')
                throw at({file, line}) + "string band nahi hui";
            out.push_back({Type::STRING, text, {file, line}});
            i++;
        }
        else {
            string two = src.substr(i, 2);
            if (two == "//")
                throw at({file, line}) + "comment ke liye '#' use karo";
            if (two == "+=" || two == "-=" || two == "*=" || two == "/=")
                throw at({file, line}) + "'" + two +
                    "' nahi, aise likho: x mein x " + two[0] + " 1 rakho";
            if (two == "==" || two == "!=" || two == ">=" || two == "<=") {
                out.push_back({Type::SYMBOL, two, {file, line}});
                i += 2;
            } else if (string("+-*/%=<>(){}[],:").find(c) != string::npos) {
                out.push_back({Type::SYMBOL, string(1, c), {file, line}});
                i++;
            } else {
                string quote = src.substr(i, 3);
                if (quote == "\xE2\x80\x9C" || quote == "\xE2\x80\x9D")
                    throw at({file, line}) +
                        "tedhe quotes nahi, seedha \" use karo";
                size_t end = i + 1;  // take the whole letter, not one byte
                while (end < src.size() && (src[end] & 0xC0) == 0x80) end++;
                throw at({file, line}) + "anjaan character " +
                    src.substr(i, end - i);
            }
        }
    }
    out.push_back({Type::END, "", {file, line}});
    return out;
}