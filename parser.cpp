//
// Created by Abhiyan Shakya (shak0102) on 6/3/2026.
//

/**
 *I acknowledge the use of
 *[Anthropic Claude opus 4.8 and OpenAI CHATGPT] to assist in the
 *[Understanding the assignment specification requirements and idea generation].
 *I take full responsibility for the integrity, accuracy, and originality of the final submitted code and written content.
 */

// A table-driven SLR(1) parser (pushdown automaton) for the extended OO C-subset.
// The SLR(1) ACTION/GOTO tables are GENERATED AT RUNTIME from the grammar:
//   Grammar  : holds the production rules, computes FIRST/FOLLOW, builds the
//              canonical LR(0) item sets and the SLR ACTION/GOTO tables.
//   Parser   : the pushdown automaton — an explicit state stack driven by those
//              tables, building a parse tree and recovering from syntax errors.
//   Token    : token management (reads the lexer's tokenized output).

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <memory>
#include <algorithm>
#include <cctype>

using namespace std;

static const string EPS = "@eps";   // empty-string marker used inside FIRST sets

// A token from the lexer, mapped to its grammar terminal (id, num, or literal).
struct Token {
    string term; // grammar terminal
    string lexeme; // original text
    int line = 0;
    int col = 0;
};

// A parse-tree node, built bottom-up as the parser reduces.
struct Node {
    string symbol; // grammar symbol
    string lexeme; // set for terminal leaves
    vector<shared_ptr<Node>> children;
};
using NodePtr = shared_ptr<Node>;

// One grammar rule: lhs -> rhs.  An empty rhs denotes an epsilon production.
struct Production {
    string lhs;
    vector<string> rhs;
};

// Grammar: rules + FIRST/FOLLOW + SLR(1) table generation.
class Grammar {
public:
    vector<Production> prods; // prods[0] = augmenting S' -> start
    string start, aug;
    set<string> terminals, nonterminals;
    map<string, set<string>> FIRST, FOLLOW;

    // Generated tables (public so the Parser can read them).
    vector<map<string, string>> action; // ACTION[state][term] -> sN/rN/acc
    vector<map<string, int>> go; // GOTO[state][nonterm] -> state
    vector<string> conflicts;
    int numStates = 0;

    Grammar(const string& startSym, const vector<Production>& rules) {
        start = startSym;
        aug = startSym + "'";
        prods.push_back({aug, {start}});
        for (const auto& r : rules) prods.push_back(r);
        classify();
        computeFirst();
        computeFollow();
        buildTables();
    }

    const string& lhsOf(int rule) const { return prods[rule].lhs; }
    int rhsLen(int rule) const { return (int)prods[rule].rhs.size(); }

private:
    bool isTerm(const string& s) const { return terminals.count(s) > 0; }
    bool isNon(const string& s) const { return nonterminals.count(s) > 0; }

    //classify() --> figures out which symbols are terminal and non-terminals.
    void classify() {
        for (const auto& p : prods) nonterminals.insert(p.lhs);
        for (const auto& p : prods)
            for (const auto& s : p.rhs)
                if (!nonterminals.count(s)) terminals.insert(s);
        terminals.insert("$");
    }

    set<string> firstSeq(const vector<string>& seq, size_t from) const {
        set<string> r;
        bool allEps = true;
        for (size_t i = from; i < seq.size(); ++i) {
            auto it = FIRST.find(seq[i]);
            if (it == FIRST.end()) { allEps = false; break; }
            for (const auto& f : it->second) if (f != EPS) r.insert(f);
            if (!it->second.count(EPS)) { allEps = false; break; }
        }
        if (allEps) r.insert(EPS);
        return r;
    }

    //computeFirst() --> The FIRST sets (which terminals can start each nonterminals).
    void computeFirst() {
        for (const auto& t : terminals) FIRST[t] = {t};
        for (const auto& nt : nonterminals) FIRST[nt];
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& p : prods) {
                auto& dst = FIRST[p.lhs];
                size_t before = dst.size();
                if (p.rhs.empty()) dst.insert(EPS);
                else {
                    bool allEps = true;
                    for (const auto& s : p.rhs) {
                        for (const auto& f : FIRST[s]) if (f != EPS) dst.insert(f);
                        if (!FIRST[s].count(EPS)) { allEps = false; break; }
                    }
                    if (allEps) dst.insert(EPS);
                }
                if (dst.size() != before) changed = true;
            }
        }
    }

    //computeFollow() --> The FOLLOW sets (which terminals can follow each non-terminal).
    void computeFollow() {
        FOLLOW[aug].insert("$");
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& p : prods) {
                for (size_t i = 0; i < p.rhs.size(); ++i) {
                    const auto& B = p.rhs[i];
                    if (!isNon(B)) continue;
                    auto& dst = FOLLOW[B];
                    size_t before = dst.size();
                    auto fb = firstSeq(p.rhs, i + 1);
                    for (const auto& f : fb) if (f != EPS) dst.insert(f);
                    if (fb.count(EPS))
                        for (const auto& f : FOLLOW[p.lhs]) dst.insert(f);
                    if (dst.size() != before) changed = true;
                }
            }
        }
    }

    // LR(0) item = (production index, dot position).
    using Item = pair<int, int>;
    using ItemSet = set<Item>;
    ItemSet closure(ItemSet I) const {
        bool changed = true;
        while (changed) {
            changed = false;
            ItemSet add;
            for (const auto& it : I) {
                const auto& p = prods[it.first];
                if (it.second >= (int)p.rhs.size()) continue;
                const string& X = p.rhs[it.second];
                if (!isNon(X)) continue;
                for (int k = 0; k < (int)prods.size(); ++k)
                    if (prods[k].lhs == X && !I.count({k, 0})) add.insert({k, 0});
            }
            for (const auto& a : add) if (I.insert(a).second) changed = true;
        }
        return I;
    }

    ItemSet gotoSet(const ItemSet& I, const string& X) const {
        ItemSet J;
        for (const auto& it : I) {
            const auto& p = prods[it.first];
            if (it.second < (int)p.rhs.size() && p.rhs[it.second] == X)
                J.insert({it.first, it.second + 1});
        }
        return closure(J);
    }

    void setAction(int st, const string& sym, const string& a) {
        auto it = action[st].find(sym);
        if (it == action[st].end()) { action[st][sym] = a; return; }
        const string& cur = it->second;
        if (cur == a) return;
        bool curS = cur[0] == 's', aS = a[0] == 's';
        bool curR = cur[0] == 'r', aR = a[0] == 'r';
        if ((curS && aR) || (curR && aS)) {                 // shift/reduce -> shift
            conflicts.push_back("state " + to_string(st) + " on '" + sym +
                                "': shift/reduce -> shift");
            action[st][sym] = curS ? cur : a;
        } else if (curR && aR) {                            // reduce/reduce -> lower
            int k = min(stoi(cur.substr(1)), stoi(a.substr(1)));
            conflicts.push_back("state " + to_string(st) + " on '" + sym +
                                "': reduce/reduce -> r" + to_string(k));
            action[st][sym] = "r" + to_string(k);
        } else {
            conflicts.push_back("state " + to_string(st) + " on '" + sym +
                                "': conflict " + cur + "/" + a);
        }
    }

    //buildTables() --> Builds the states of the automaton.
    void buildTables() {
        vector<ItemSet> C;
        map<ItemSet, int> index;
        map<pair<int, string>, int> trans;
        ItemSet I0 = closure({{0, 0}});
        C.push_back(I0);
        index[I0] = 0;
        for (size_t i = 0; i < C.size(); ++i) {
            set<string> syms;
            for (const auto& it : C[i]) {
                const auto& p = prods[it.first];
                if (it.second < (int)p.rhs.size()) syms.insert(p.rhs[it.second]);
            }
            for (const auto& X : syms) {
                ItemSet J = gotoSet(C[i], X);
                if (J.empty()) continue;
                auto f = index.find(J);
                int j;
                if (f == index.end()) { j = (int)C.size(); C.push_back(J); index[J] = j; }
                else j = f->second;
                trans[{(int)i, X}] = j;
            }
        }
        numStates = (int)C.size();
        action.assign(numStates, {});
        go.assign(numStates, {});
        for (int i = 0; i < numStates; ++i) {
            for (const auto& nt : nonterminals) {
                auto t = trans.find({i, nt});
                if (t != trans.end()) go[i][nt] = t->second;
            }
            for (const auto& it : C[i]) {
                const auto& p = prods[it.first];
                if (it.second < (int)p.rhs.size()) {
                    const string& X = p.rhs[it.second];
                    if (isTerm(X)) {
                        auto t = trans.find({i, X});
                        if (t != trans.end())
                            setAction(i, X, "s" + to_string(t->second));
                    }
                } else if (p.lhs == aug) {
                    setAction(i, "$", "acc");
                } else {
                    for (const auto& t : FOLLOW[p.lhs])
                        setAction(i, t, "r" + to_string(it.first));
                }
            }
        }
    }
};

// Parser: the pushdown automaton, token management and error recovery.
class Parser {
public:
    const Grammar& g;
    int errors = 0;

    explicit Parser(const Grammar& grammar) : g(grammar) {}

    // loadTokens() --> reads the lexer's <CATEGORY, lexeme, line, col> lines and maps each to a grammar terminal (token management).
    vector<Token> loadTokens(const string& path) {
        ifstream in(path);
        vector<Token> toks;
        if (!in) return toks;
        string line;
        while (getline(in, line)) {
            string t = trim(line);
            if (t.empty()) continue;
            if (t.front() == '<' && t.back() == '>') t = t.substr(1, t.size() - 2);
            Token tok = parseToken(t);
            if (!tok.term.empty()) toks.push_back(tok);
        }
        toks.push_back({"$", "$", 0, 0});
        return toks;
    }

    // the pushdown automaton
    //Keeps a state stack and a parallel node stack and repeatedly looks up ACTION[top state][current token]:
    NodePtr parse(const vector<Token>& toks) {
        vector<int> states{0};
        vector<NodePtr> nodes;
        size_t i = 0;
        while (true) {
            int s = states.back();
            const Token& t = toks[i];
            string a = act(s, t.term);
            if (a.empty()) {
                if (!recover(states, nodes, toks, i)) break;
                continue;
            }
            if (a == "acc") return nodes.empty() ? nullptr : nodes.back();
            if (a[0] == 's') {                               // shift
                auto leaf = make_shared<Node>();
                leaf->symbol = t.term;
                leaf->lexeme = t.lexeme;
                nodes.push_back(leaf);
                states.push_back(stoi(a.substr(1)));
                ++i;
            } else {                                         // reduce
                int rule = stoi(a.substr(1));
                int len = g.rhsLen(rule);
                auto parent = make_shared<Node>();
                parent->symbol = g.lhsOf(rule);
                vector<NodePtr> kids;

                for (int k = 0; k < len; ++k) {
                    kids.push_back(nodes.back());
                    nodes.pop_back();
                    states.pop_back();
                }
                reverse(kids.begin(), kids.end());
                parent->children = kids;
                nodes.push_back(parent);
                states.push_back(g.go[states.back()].at(parent->symbol));
            }
        }
        return nodes.empty() ? nullptr : nodes.back();
    }

private:
    string act(int state, const string& term) const {
        auto it = g.action[state].find(term);
        return it == g.action[state].end() ? "" : it->second;
    }

    /**
     *Panic-mode recovery: report the bad token, discard input to a synchronizing
     *terminal (';' or '}'), then pop states until one can act on it.
     */
    bool recover(vector<int>& states, vector<NodePtr>& nodes,
                 const vector<Token>& toks, size_t& i) {
        const Token& bad = toks[i];

        // End-of-input reached in a non-accepting state. If no error was reported
        // yet this is genuine incomplete input; otherwise it is just the tail of an
        // earlier error, so do not emit a bogus "line 0, column 0" or double-count.
        if (bad.term == "$") {
            if (errors == 0) {
                ++errors;
                cout << "Syntax error: unexpected end of input (incomplete program)\n";
            }
            return false;
        }

        ++errors;
        cout << "Syntax error at line " << bad.line << ", column " << bad.col
             << ": unexpected '" << bad.lexeme << "' (" << bad.term << ")\n";

        while (i < toks.size() && toks[i].term != ";" &&
               toks[i].term != "}" && toks[i].term != "$") ++i;
        if (toks[i].term == "$") return false;

        while (states.size() > 1 && act(states.back(), toks[i].term).empty()) {
            states.pop_back();
            if (!nodes.empty()) nodes.pop_back();
        }
        if (act(states.back(), toks[i].term).empty()) ++i;   // drop the sync token
        return true;
    }

    // token parsing helpers
    static string trim(const string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    static bool isInt(const string& s) {
        if (s.empty()) return false;
        for (char c : s) if (!isdigit((unsigned char)c)) return false;
        return true;
    }

    static string mapTerm(const string& cat, const string& lex) {
        if (cat == "IDENTIFIER") return "id";
        if (cat == "INTEGER")    return "num";
        if (cat == "KEYWORD" || cat == "OPERATOR" || cat == "DELIMITER") return lex;
        if (cat == "ERROR")      return "@error";
        return cat;
    }

    static Token parseToken(const string& body) {
        vector<size_t> commas;
        for (size_t i = 0; i < body.size(); ++i)
            if (body[i] == ',') commas.push_back(i);

        Token tok;
        if (commas.empty()) { tok.term = mapTerm(trim(body), ""); return tok; }

        string category = trim(body.substr(0, commas[0]));
        string rest;
        if (commas.size() >= 3) {
            string lineStr = trim(body.substr(commas[commas.size() - 2] + 1,
                                  commas.back() - commas[commas.size() - 2] - 1));
            string colStr = trim(body.substr(commas.back() + 1));
            if (isInt(lineStr) && isInt(colStr)) {
                tok.line = stoi(lineStr);
                tok.col = stoi(colStr);
                rest = trim(body.substr(commas[0] + 1,
                            commas[commas.size() - 2] - commas[0] - 1));
            } else rest = trim(body.substr(commas[0] + 1));
        } else rest = trim(body.substr(commas[0] + 1));

        tok.lexeme = rest;
        tok.term = mapTerm(category, rest);
        return tok;
    }
};

// Print the parse tree as an indented outline (two spaces per level).
void printTree(const NodePtr& n, int depth = 0) {
    for (int i = 0; i < depth; ++i) cout << "  ";
    cout << n->symbol;
    if (!n->lexeme.empty() && n->children.empty()) cout << "  (" << n->lexeme << ")";
    cout << "\n";
    for (const auto& child : n->children) printTree(child, depth + 1);
}

// The full extended OO grammar (Program of class / variable / function decls).
static Grammar buildGrammar() {
    vector<Production> rules = {
        {"Program",       {"DeclList"}},
        {"DeclList",      {"DeclList", "Decl"}},
        {"DeclList",      {"Decl"}},
        {"Decl",          {"ClassDecl"}},
        {"Decl",          {"VarDecl"}},
        {"Decl",          {"FuncDecl"}},

        {"ClassDecl",     {"class", "id", "{", "AccessList", "}", ";"}},
        {"AccessList",    {"AccessList", "AccessSection"}},
        {"AccessList",    {"AccessSection"}},
        {"AccessSection", {"AccessSpec", ":", "MemberList"}},
        {"AccessSpec",    {"public"}},
        {"AccessSpec",    {"private"}},
        {"AccessSpec",    {"protected"}},
        {"MemberList",    {"MemberList", "Member"}},
        {"MemberList",    {"Member"}},
        {"Member",        {"VarDecl"}},
        {"Member",        {"FuncDecl"}},

        {"VarDecl",       {"Type", "id", ";"}},
        {"FuncDecl",      {"Type", "id", "(", "Params", ")", "Block"}},
        {"Type",          {"int"}},
        {"Type",          {"char"}},
        {"Type",          {"id"}},
        {"Params",        {}},                       // epsilon
        {"Params",        {"ParamList"}},
        {"ParamList",     {"ParamList", ",", "Param"}},
        {"ParamList",     {"Param"}},
        {"Param",         {"Type", "id"}},

        {"Block",         {"{", "StmtList", "}"}},
        {"StmtList",      {"StmtList", "Stmt"}},
        {"StmtList",      {}},                        // epsilon
        {"Stmt",          {"VarDecl"}},
        {"Stmt",          {"Assign", ";"}},
        {"Stmt",          {"return", "Expr", ";"}},
        {"Stmt",          {"delete", "id", ";"}},
        {"Stmt",          {"IfStmt"}},
        {"Stmt",          {"WhileStmt"}},
        {"Stmt",          {"ForStmt"}},
        {"Stmt",          {"Block"}},

        {"Assign",        {"id", "=", "Expr"}},
        {"IfStmt",        {"if", "(", "Expr", ")", "Stmt"}},
        {"IfStmt",        {"if", "(", "Expr", ")", "Stmt", "else", "Stmt"}},
        {"WhileStmt",     {"while", "(", "Expr", ")", "Stmt"}},
        {"ForStmt",       {"for", "(", "Assign", ";", "Expr", ";", "Assign", ")", "Stmt"}},

        {"Expr",          {"Expr", "==", "AddExpr"}},
        {"Expr",          {"Expr", "<", "AddExpr"}},
        {"Expr",          {"Expr", ">", "AddExpr"}},
        {"Expr",          {"AddExpr"}},
        {"AddExpr",       {"AddExpr", "+", "Term"}},
        {"AddExpr",       {"AddExpr", "-", "Term"}},
        {"AddExpr",       {"Term"}},
        {"Term",          {"Term", "*", "Factor"}},
        {"Term",          {"Term", "/", "Factor"}},
        {"Term",          {"Factor"}},
        {"Factor",        {"(", "Expr", ")"}},
        {"Factor",        {"id"}},
        {"Factor",        {"num"}},
        {"Factor",        {"new", "id"}},
    };
    return Grammar("Program", rules);
}

int main(int argc, char** argv) {
    string file = "output.txt";
    bool dump = false;
    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if (a == "--dump") dump = true; else file = a;
    }

    Grammar g = buildGrammar();
    cout << "SLR(1) tables built: " << g.numStates << " states, "
         << g.conflicts.size() << " conflict(s).\n";
    if (dump || !g.conflicts.empty()) {
        for (const auto& c : g.conflicts) cout << "  [conflict] " << c << "\n";
    }

    Parser parser(g);
    vector<Token> toks = parser.loadTokens(file);
    if (toks.empty()) {
        cerr << "error: cannot open token file '" << file << "'\n";
        return 1;
    }

    cout << "Parsing '" << file << "' (" << toks.size() - 1 << " tokens)\n";
    NodePtr root = parser.parse(toks);

    if (parser.errors == 0 && root) {
        cout << "\nInput ACCEPTED. Parse tree:\n\n";
        printTree(root);
    } else {
        cout << "\nParse finished with " << parser.errors << " syntax error(s).\n";
    }
    return parser.errors == 0 ? 0 : 1;
}