#pragma once
#include <fstream>
#include <memory>
#include <sstream>
#include "lexer.h"

struct Node {
    string kind;
    string text;
    int line;
    vector<unique_ptr<Node>> kids;
};
using Ptr = unique_ptr<Node>;

string readFile(const string& path) {
    ifstream file(path);
    if (!file) throw "File nahi mili: " + path;
    stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

struct Parser {
    vector<Token> tokens;
    string folder;          // for lao "file.hn"
    set<string>& loaded;    // files already imported
    size_t pos = 0;

    Token peek() { return tokens[pos]; }
    Token next() {
        Token t = tokens[pos];
        if (t.type != Type::END) pos++;
        return t;
    }
    void fail(const string& msg) { throw at(peek().line) + msg; }

    // is the next token this keyword or symbol?
    bool check(const string& s) {
        Type t = peek().type;
        return (t == Type::KEYWORD || t == Type::SYMBOL) && peek().text == s;
    }
    bool match(const string& s) {
        if (!check(s)) return false;
        pos++;
        return true;
    }
    void expect(const string& s) {
        if (!match(s)) fail("'" + s + "' chahiye tha");
    }
    string name() {
        if (peek().type != Type::NAME) fail("naam chahiye");
        return next().text;
    }
    Ptr make(const string& kind, const string& text = "") {
        int line = tokens[pos > 0 ? pos - 1 : 0].line;
        return Ptr(new Node{kind, text, line, {}});
    }

    void program(Node& root) {
        while (peek().type != Type::END) {
            if (match("lao")) import(root);
            else if (match("kaam")) root.kids.push_back(function());
            else root.kids.push_back(statement());
        }
    }

    void import(Node& root) {
        if (peek().type != Type::STRING) fail("file ka naam chahiye");
        string path = next().text;
        if (!path.empty() && path[0] != '/') path = folder + path;
        if (!loaded.insert(path).second) return;  // already there
        size_t slash = path.rfind('/');
        string dir = slash == string::npos ? "" : path.substr(0, slash + 1);
        Parser other{lex(readFile(path)), dir, loaded};
        other.program(root);
    }

    Ptr function() {
        string fn = name();
        Ptr node = make("kaam", fn);
        Ptr params = make("params");
        expect("(");
        if (!match(")")) {
            do {
                string p = name();
                params->kids.push_back(make("name", p));
            } while (match(","));
            expect(")");
        }
        node->kids.push_back(move(params));
        node->kids.push_back(block());
        return node;
    }

    Ptr block() {
        expect("{");
        Ptr node = make("block");
        while (!match("}")) {
            if (peek().type == Type::END) fail("'}' chahiye tha");
            node->kids.push_back(statement());
        }
        return node;
    }

    // items separated by commas, until the closing symbol
    void items(Node& node, const string& close) {
        if (match(close)) return;
        do node.kids.push_back(expression());
        while (match(","));
        expect(close);
    }

    Ptr statement() {
        if (match("rakho")) return assignment();
        if (match("dikhao")) {
            Ptr node = make("dikhao");
            do node->kids.push_back(expression());
            while (match(","));
            return node;
        }
        if (match("agar")) return condition();
        if (match("jabtak")) {
            Ptr node = make("jabtak");
            node->kids.push_back(expression());
            node->kids.push_back(block());
            return node;
        }
        if (match("har")) {  // har x mein list { }
            string var = name();
            Ptr node = make("har", var);
            expect("mein");
            node->kids.push_back(expression());
            node->kids.push_back(block());
            return node;
        }
        if (match("koshish")) {  // koshish { } pakdo e { }
            Ptr node = make("koshish");
            node->kids.push_back(block());
            expect("pakdo");
            node->text = name();
            node->kids.push_back(block());
            return node;
        }
        if (match("phenko")) {
            Ptr node = make("phenko");
            node->kids.push_back(expression());
            return node;
        }
        if (match("bahar")) {  // bahar x
            string var = name();
            return make("bahar", var);
              }
        if (match("roko")) return make("roko");
        if (match("agla")) return make("agla");
        if (match("wapas")) {
            Ptr node = make("wapas");
            if (!check("}")) node->kids.push_back(expression());
            return node;
        }
        if (peek().type == Type::NAME) {  // a kaam called on its own
            Ptr value = expression();
            if (value->kind != "call") fail("'rakho' lagana bhool gaye?");
            Ptr node = make("ignore");
            node->kids.push_back(move(value));
            return node;
        }
        fail("samajh nahi aaya: " + peek().text);
        return nullptr;
    }

    Ptr assignment() {
        string var = name();
        Ptr target = make("name", var);
        while (match("[")) {
            Ptr index = make("index");
            index->kids.push_back(move(target));
            index->kids.push_back(expression());
            expect("]");
            target = move(index);
        }
        expect("=");
        if (target->kind == "name") {
            Ptr node = make("rakho", var);
            node->kids.push_back(expression());
            return node;
        }
        Ptr node = make("set");
        node->kids = move(target->kids);
        node->kids.push_back(expression());
        return node;
    }

    Ptr condition() {
        Ptr node = make("agar");
        node->kids.push_back(expression());
        node->kids.push_back(block());
        if (match("warna")) {
            if (match("agar")) {
                Ptr inner = make("block");
                inner->kids.push_back(condition());
                node->kids.push_back(move(inner));
            } else {
                node->kids.push_back(block());
            }
        }
        return node;
    }

    // lowest priority first
    Ptr expression(int level = 0) {
        static const vector<vector<string>> ops = {
            {"ya"}, {"aur"}, {},  // level 2 is nahi
            {"==", "!=", "<", ">", "<=", ">="},
            {"+", "-"}, {"*", "/", "%"}};
        if (level == 6) return unary();
        if (level == 2 && match("nahi")) {
            Ptr node = make("nahi");
            node->kids.push_back(expression(2));
            return node;
        }
        Ptr left = expression(level + 1);
        while (true) {
            string found;
            for (const string& op : ops[level])
                if (match(op)) { found = op; break; }
            if (found.empty()) return left;
            Ptr node = make(found);
            node->kids.push_back(move(left));
            node->kids.push_back(expression(level + 1));
            left = move(node);
        }
    }

    Ptr unary() {
        if (match("-")) {
            Ptr node = make("negative");
            node->kids.push_back(unary());
            return node;
        }
        Ptr value = primary();
        while (match("[")) {
            Ptr node = make("index");
            node->kids.push_back(move(value));
            node->kids.push_back(expression());
            expect("]");
            value = move(node);
        }
        return value;
    }

    Ptr primary() {
        Token t = peek();
        if (match("sach")) return make("number", "1");
        if (match("jhooth")) return make("number", "0");
        if (t.type == Type::NUMBER) { next(); return make("number", t.text); }
        if (t.type == Type::STRING) { next(); return make("string", t.text); }
        if (t.type == Type::NAME) {
            next();
            if (match("(")) {
                Ptr node = make("call", t.text);
                items(*node, ")");
                return node;
            }
            return make("name", t.text);
        }
        if (match("[")) {
            Ptr node = make("list");
            items(*node, "]");
            return node;
        }
        if (match("{")) {  // dictionary: {"naam": "Ravi"}
            Ptr node = make("dict");
            if (match("}")) return node;
            do {
                node->kids.push_back(expression());
                expect(":");
                node->kids.push_back(expression());
            } while (match(","));
            expect("}");
            return node;
        }
        if (match("(")) {
            Ptr inside = expression();
            expect(")");
            return inside;
        }
        fail("value chahiye thi");
        return nullptr;
    }
};