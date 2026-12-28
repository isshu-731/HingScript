#pragma once
#include <memory>
#include "builtins.h"
#include "lexer.h"

struct Node {
    string kind;
    string text;
    Loc loc;
    vector<unique_ptr<Node>> kids;
    int flags = 0;  // powers of a variable
};
using Ptr = unique_ptr<Node>;

enum Power { YAAD = 1, PAKKA = 2, NAZAR = 4, HAD = 8 };

struct Parser {
    vector<Token> tokens;
    string folder;          // for lao "file.hn"
    set<string>& loaded;    // files already imported
    size_t pos = 0;
    int depth = 0;

    // counts nesting; gives the levels back when it goes away
    struct Deeper {
        Parser& p;
        int added = 0;
        Deeper(Parser& parser) : p(parser) { add(); }
        ~Deeper() { p.depth -= added; }
        void add() {
            added++;
            if (++p.depth > 5000) p.fail("code bahut gehra hai");
        }
    };

    Token peek() { return tokens[pos]; }
    Token next() {
        Token t = tokens[pos];
        if (t.type != Type::END) pos++;
        return t;
    }
    void fail(const string& msg) { throw at(peek().loc) + msg; }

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
        if (match(s)) return;
        if (check("{")) fail("v2.0 mein { } nahi, 'khatam' likho");
        // blame the line that is unfinished, not the next one
        Loc loc = peek().loc;
        if (pos > 0 && tokens[pos - 1].loc.line != loc.line)
            loc = tokens[pos - 1].loc;
        throw at(loc) + "yahan '" + s + "' chahiye tha";
    }
    // an operator only joins if it is on the same line as what is before it
    bool sameLine(const string& s) {
        return pos > 0 && peek().loc.line == tokens[pos - 1].loc.line && match(s);
    }
    string name() {
        if (peek().type != Type::NAME) {
            if (peek().type == Type::KEYWORD)
                fail("'" + peek().text + "' special shabd hai, naam nahi ban sakta");
            fail("yahan ek naam chahiye");
        }
        return next().text;
    }
    Ptr make(const string& kind, const string& text = "") {
        Loc loc = tokens[pos > 0 ? pos - 1 : 0].loc;
        return Ptr(new Node{kind, text, loc, {}});
    }

    void noBraces() {
        if (check("{")) fail("v2.0 mein { } nahi, 'khatam' likho");
    }

    void program(Node& root) {
        while (peek().type != Type::END) {
            if (peek().type == Type::STRING && tokens[pos + 1].text == "lao" &&
                tokens[pos + 1].type == Type::KEYWORD) {
                import(root);
            }
            else if (match("kaam")) root.kids.push_back(function());
            else root.kids.push_back(statement());
        }
    }

    void import(Node& root) {
        string path = next().text;
        next();  // the word "lao"
        if (!path.empty() && path[0] != '/') path = folder + path;
        if (!loaded.insert(path).second) return;
        size_t slash = path.rfind('/');
        string dir = slash == string::npos ? "" : path.substr(0, slash + 1);
        string source;
        try {
            source = readFile(path);
        } catch (const string& error) {
            throw at(tokens[pos - 1].loc) + error;
        }
        Parser other{lex(source, addFile(path)), dir, loaded};
        other.program(root);
    }

    // reads statements until one of the stop words
    Ptr body(const Token& opener, const string& stop = "khatam",
             const string& stop2 = "khatam") {
        Ptr node = make("block");
        while (!check(stop) && !check(stop2)) {
            if (peek().type == Type::END)
                fail("line " + to_string(opener.loc.line) + " wala '" +
                     opener.text + "' band nahi hua, '" + stop + "' likho");
            node->kids.push_back(statement());
        }
        return node;
    }

    Ptr function() {
        Token opener = tokens[pos - 1];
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
        noBraces();
        node->kids.push_back(body(opener));
        expect("khatam");
        return node;
    }

    // agar x toh ... warna agar y toh ... warna ... khatam
    Ptr condition() {
        Deeper guard(*this);
        Token opener = tokens[pos - 1];
        Ptr node = make("agar");
        node->kids.push_back(expression());
        if (check("=")) fail("barabar check karne ke liye '==' likho");
        expect("toh");
        node->kids.push_back(body(opener, "khatam", "warna"));
        if (match("warna")) {
            if (check("agar") && peek().loc.line == tokens[pos - 1].loc.line) {
                pos++;
                Ptr inner = make("block");
                inner->kids.push_back(condition());  // it eats the khatam
                node->kids.push_back(move(inner));
                return node;
            }
            node->kids.push_back(body(opener));
        }
        expect("khatam");
        return node;
    }

    // a loop or block that ends with khatam
    void finish(Node& node, const Token& opener) {
        node.kids.push_back(body(opener));
        expect("khatam");
    }

    Ptr statement() {
        Deeper guard(*this);
        Token first = peek();
        if (match("agar")) return condition();
        if (match("jabtak")) {
            Ptr node = make("jabtak");
            node->kids.push_back(expression());
            expect("tabtak");
            expect("karo");
            finish(*node, first);
            return node;
        }
        if (match("koshish")) {  // koshish karo ... pakdo e ... khatam
            noBraces();
            expect("karo");
            Ptr node = make("koshish");
            node->kids.push_back(body(first, "pakdo"));
            expect("pakdo");
            node->text = name();
            finish(*node, first);
            return node;
        }
        if (match("roko")) return make("roko");
        if (match("aage_badho")) return make("agla");
        if (check("agla")) fail("ab 'agla' nahi, 'aage_badho' likho");
        if (check("bahar")) fail("ab 'bahar x' nahi, 'bahar_wala x' likho");
        if (check("lao")) fail("aise likho: \"file.hn\" lao");
        if (match("bahar_wala")) {
            string var = name();
            return make("bahar", var);
        }
        if (match("wapas")) {  // a wapas with no value
            if (!match("do")) fail("aise likho: x wapas do");
            return make("wapas");
        }
        if (check("wapas_lo") || check("pehle_jaisa"))
            fail("aise likho: score pehle_jaisa karo");
        if (check("phenko")) fail("aise likho: \"gadbad\" phenko");
        if (peek().text == "har" && tokens[pos + 1].type == Type::NAME)
            fail("aise likho: list mein har x ke liye");
        if (check("rakho") || check("dikhao"))
            fail("v2.0 mein kaam aakhir mein aata hai: 'x mein 5 rakho', "
                 "'x dikhao'");
        if (check("khatam") || check("warna") || check("pakdo"))
            fail("'" + peek().text + "' ka koi block khula nahi hai");
        return sentence(first);
    }

    // everything that starts with a value and ends with a verb
    Ptr sentence(const Token& first) {
        Ptr value = expression();
        if (match("mein")) {
            if (match("har")) {  // list mein har x
                Token opener = tokens[pos - 1];
                string var = name();
                Ptr node = make("har", var);
                node->kids.push_back(move(value));
                expect("ke");
                expect("liye");
                finish(*node, opener);
                return node;
            }
            return assignment(move(value));
        }
        if (check(",") || check("dikhao")) {
            Ptr node = make("dikhao");
            node->kids.push_back(move(value));
            while (match(",")) node->kids.push_back(expression());
            expect("dikhao");
            return node;
        }
        if (sameLine("wapas")) {
            expect("do");
            Ptr node = make("wapas");
            node->kids.push_back(move(value));
            return node;
        }
        if (match("phenko")) {
            Ptr node = make("phenko");
            node->kids.push_back(move(value));
            return node;
        }
        if (check("wapas_lo"))
            fail("ab 'wapas_lo' nahi, 'pehle_jaisa karo' likho");
        if (check("lao")) fail("lao sirf block ke bahar likho");
        if (match("pehle_jaisa")) {
            if (value->kind != "name")
                fail("pehle_jaisa se pehle variable likho");
            expect("karo");
            return make("undo", value->text);
        }
        if (match("baar")) {  // 3 baar karo
            Token opener = tokens[pos - 1];
            expect("karo");
            Ptr node = make("repeat");
            node->kids.push_back(move(value));
            finish(*node, opener);
            return node;
        }
        if (value->kind == "call") {
            Ptr node = make("ignore");
            node->kids.push_back(move(value));
            return node;
        }
        if (check("=")) fail("'=' nahi, aise likho: x mein 5 rakho");
        string small = first.text;
        for (char& c : small) c = tolower((unsigned char)c);
        static const set<string> openers = {"agar", "jabtak", "warna", "khatam",
                                            "kaam", "koshish", "roko"};
        if (small != first.text && openers.count(small))
            throw at(first.loc) + "'" + first.text + "' nahi, chhote akshar mein '" +
                small + "' likho";
        throw at(first.loc) + "baat adhoori hai: aakhir mein 'dikhao' ya "
                              "'mein ... rakho' jaisa kaam likho";
    }

    // target mein value [yaad] [pakka] [nazar] [had(a, b)] rakho
    Ptr assignment(Ptr target) {
        if (target->kind != "name" && target->kind != "index")
            fail("'mein' se pehle variable chahiye");
        Ptr value = expression();
        int flags = 0;
        Ptr low, high;
        while (true) {
            if (match("yaad")) flags |= YAAD;
            else if (match("pakka")) flags |= PAKKA;
            else if (match("nazar")) flags |= NAZAR;
            else if (match("had")) {
                flags |= HAD;
                expect("(");
                low = expression();
                expect(",");
                high = expression();
                expect(")");
            } else break;
        }
        expect("rakho");
        if (target->kind == "index") {
            if (flags) fail("powers sirf poore variable par lagti hain");
            Ptr node = make("set");
            node->kids = move(target->kids);
            node->kids.push_back(move(value));
            return node;
        }
        Ptr node = make(flags ? "declare" : "rakho", target->text);
        node->loc = target->loc;
        node->flags = flags;
        if (flags & HAD) {
            node->kids.push_back(move(low));
            node->kids.push_back(move(high));
        }
        node->kids.push_back(move(value));
        return node;
    }

    // items separated by commas, until the closing symbol
    void items(Node& node, const string& close) {
        if (match(close)) return;
        do node.kids.push_back(expression());
        while (match(","));
        expect(close);
    }

    // lowest priority first
    Ptr expression(int level = 0) {
        static const vector<vector<string>> ops = {
            {"ya"}, {"aur"}, {},  // level 2 is nahi
            {"==", "!=", "<", ">", "<=", ">="},
            {"+", "-"}, {"*", "/", "%"}};
        if (level == 6) return unary();
        Deeper guard(*this);
        if (level == 2 && match("nahi")) {
            Ptr node = make("nahi");
            node->kids.push_back(expression(2));
            return node;
        }
        Ptr left = expression(level + 1);
        while (true) {
            string found;
            for (const string& op : ops[level])
                if (sameLine(op)) { found = op; break; }
            if (found.empty()) return left;
            guard.add();
            Ptr node = make(found);
            node->kids.push_back(move(left));
            node->kids.push_back(expression(level + 1));
            left = move(node);
        }
    }

    Ptr unary() {
        Deeper guard(*this);
        if (match("-")) {
            Ptr node = make("negative");
            node->kids.push_back(unary());
            return node;
        }
        Ptr value = primary();
        while (sameLine("[")) {
            guard.add();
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
        if (match("sach")) return make("bool", "sach");
        if (match("jhooth")) return make("bool", "jhooth");
        if (match("khali")) return make("khali");
        if (t.type == Type::NUMBER) { next(); return make("number", t.text); }
        if (t.type == Type::STRING) { next(); return make("string", t.text); }
        if (t.type == Type::NAME) {
            next();
            if (sameLine("(")) {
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
        if (t.type == Type::KEYWORD && tokens[pos + 1].text == "mein")
            fail("'" + t.text + "' special shabd hai, naam nahi ban sakta");
        fail(t.type == Type::END ? "baat adhoori reh gayi"
                                 : "'" + t.text + "' yahan samajh nahi aaya");
        return nullptr;
    }
};
