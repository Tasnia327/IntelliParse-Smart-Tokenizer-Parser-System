#include <iostream>
#include <fstream>
#include <regex>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <cctype>
using namespace std;

// ----------- COLOR CODES -----------
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"

// ----------- ANIMATION -----------
void slideText(const string &text) {
    for (int i = 0; i <= 20; i++) {
        cout << "\r" << string(i, ' ') << CYAN << BOLD << text << RESET;
        cout.flush();
        this_thread::sleep_for(chrono::milliseconds(15));
    }
    cout << endl;
}

// ---------------- UI HELPERS ----------------
void header(string title) {
    cout << "\n" << BLUE << "============================================================================" << RESET << endl;
    slideText("   " + title);
    cout << BLUE << "============================================================================" << RESET << endl;
}

void success(string msg) {
    cout << GREEN << BOLD << "\n[✔] " << msg << RESET << endl;
}

void error(string msg) {
    cout << RED << BOLD << "\n[✖] " << msg << RESET << endl;
}

// ---------------- PREPROCESSOR ----------------
void removeComments(const string &input, const string &output) {
    ifstream in(input);
    ofstream out(output);

    if (!in) {
        error("Cannot open input file!");
        return;
    }

    string line;
    bool block = false;

    while (getline(in, line)) {
        string res = "";
        for (int i = 0; i < (int)line.length(); i++) {
            if (!block && i + 1 < (int)line.length() && line[i] == '/' && line[i + 1] == '*') {
                block = true; i++;
            }
            else if (block && i + 1 < (int)line.length() && line[i] == '*' && line[i + 1] == '/') {
                block = false; i++;
            }
            else if (!block && i + 1 < (int)line.length() && line[i] == '/' && line[i + 1] == '/') {
                break;
            }
            else if (!block) {
                res += line[i];
            }
        }

        // Write even empty line to preserve line numbers
        out << res << endl;
    }

    in.close();
    out.close();
    success("Comments removed. Output saved to cleaned.txt");
}

// ---------------- TOKENIZER ----------------
vector<string> tokenizeLine(string line) {
    vector<string> tokens;
    string temp = "";

    for (int i = 0; i < (int)line.size(); i++) {
        char c = line[i];

        // Handle string literal "...."
        if (c == '"') {
            string str = "\"";
            i++;
            while (i < (int)line.size() && line[i] != '"') {
                str += line[i];
                i++;
            }
            str += "\"";
            tokens.push_back(str);
            continue;
        }

        // Handle char literal 'A'
        if (c == '\'') {
            string ch = "'";
            i++;
            while (i < (int)line.size() && line[i] != '\'') {
                ch += line[i];
                i++;
            }
            ch += "'";
            tokens.push_back(ch);
            continue;
        }

        // Build identifier/keyword/number
        if (isalnum(c) || c == '_' || c == '.') {
            temp += c;
        }
        else {
            if (!temp.empty()) {
                tokens.push_back(temp);
                temp = "";
            }

            // Handle 2-character operators
            if (i + 1 < (int)line.size()) {
                string two = "";
                two += c;
                two += line[i + 1];

                if (two == "==" || two == "!=" || two == "<=" || two == ">=" ||
                    two == "&&" || two == "||" || two == "<<" || two == ">>" ||
                    two == "++" || two == "--") {
                    tokens.push_back(two);
                    i++;
                    continue;
                }
            }

            // Single non-space character
            if (!isspace(c)) {
                tokens.push_back(string(1, c));
            }
        }
    }

    if (!temp.empty())
        tokens.push_back(temp);

    return tokens;
}

bool isKeyword(const string &s) {
    string k[] = {"int", "float", "double", "char", "bool", "if", "else", "while", "for", "return", "void"};
    for (string x : k)
        if (x == s) return true;
    return false;
}

// ---------------- LEXICAL ANALYSIS ----------------
void lexicalAnalysis(const string &file) {
    ifstream in(file);
    if (!in) {
        error("File not found!");
        return;
    }

    header("LEXICAL ANALYSIS");
    string line;

    while (getline(in, line)) {
        vector<string> tokens = tokenizeLine(line);

        for (string word : tokens) {

            // Preprocessor
            if (word == "#")
                cout << BLUE << word << RESET << "  -> Preprocessor Symbol\n";

            // Keyword
            else if (isKeyword(word))
                cout << YELLOW << word << RESET << "  -> Keyword\n";

            // String Literal
            else if (regex_match(word, regex("\".*\"")))
                cout << GREEN << word << RESET << "  -> String Literal\n";

            // Char Literal
            else if (regex_match(word, regex("\'.*\'")))
                cout << GREEN << word << RESET << "  -> Char Literal\n";

            // Float Constant (improved)
            else if (regex_match(word, regex("([0-9]+\\.[0-9]+|[0-9]+\\.|\\.[0-9]+)")))
                cout << GREEN << word << RESET << "  -> Float Constant\n";

            // Integer Constant
            else if (regex_match(word, regex("[0-9]+")))
                cout << GREEN << word << RESET << "  -> Integer Constant\n";

            // Identifier
            else if (regex_match(word, regex("[a-zA-Z_][a-zA-Z0-9_]*")))
                cout << CYAN << word << RESET << "  -> Identifier\n";

            // Operators
            else if (regex_match(word, regex("(\\+|\\-|\\*|/|=|<|>|==|!=|<=|>=|&&|\\|\\||<<|>>|\\+\\+|\\-\\-)")))
                cout << BLUE << word << RESET << "  -> Operator\n";

            // Symbols / Separators
            else if (regex_match(word, regex("[;,:(){}\\[\\]]")))
                cout << YELLOW << word << RESET << "  -> Symbol / Separator\n";

            // Unknown
            else
                cout << RED << word << RESET << "  -> Unknown Token\n";
        }
    }

    in.close();
    success("Lexical Analysis Completed.");
}

// ---------------- SYNTAX CHECK (Improved) ----------------
void syntaxCheck(const string &file) {
    ifstream in(file);
    if (!in) {
        error("File not found!");
        return;
    }

    header("SYNTAX ANALYSIS");

    string line;
    int ln = 1;
    bool valid = true;

    // Bracket matching stack
    stack<char> st;

    auto trim = [](string s) {
        s = regex_replace(s, regex("^\\s+"), "");
        s = regex_replace(s, regex("\\s+$"), "");
        return s;
    };

    while (getline(in, line)) {
        string t = trim(line);

        // ignore empty line
        if (t.empty()) {
            ln++;
            continue;
        }

        // ignore preprocessor
        if (t[0] == '#') {
            ln++;
            continue;
        }

        // ---------------- 1) BRACKET MATCHING ----------------
        for (char ch : line) {
            if (ch == '(' || ch == '{' || ch == '[') st.push(ch);

            else if (ch == ')' || ch == '}' || ch == ']') {
                if (st.empty()) {
                    cout << RED << "Line " << ln << ": Extra closing bracket '" << ch << "'"
                         << RESET << endl;
                    valid = false;
                } else {
                    char top = st.top();
                    st.pop();

                    if ((top == '(' && ch != ')') ||
                        (top == '{' && ch != '}') ||
                        (top == '[' && ch != ']')) {
                        cout << RED << "Line " << ln << ": Bracket mismatch (Opened '" << top
                             << "' but closed '" << ch << "')" << RESET << endl;
                        valid = false;
                    }
                }
            }
        }

        // ---------------- 2) CONTROL STATEMENT FORMAT CHECK ----------------
        // check only if line STARTS with if or while
        if (regex_search(t, regex("^if\\b"))) {
            if (!regex_search(t, regex("^if\\s*\\(.*\\)"))) {
                cout << RED << "Line " << ln << ": Invalid IF syntax (Suggestion: if(condition))"
                     << RESET << endl;
                valid = false;
            } else if (regex_search(t, regex("^if\\s*\\(\\s*\\)"))) {
                cout << RED << "Line " << ln << ": IF condition is empty"
                     << RESET << endl;
                valid = false;
            }
        }

        if (regex_search(t, regex("^while\\b"))) {
            if (!regex_search(t, regex("^while\\s*\\(.*\\)"))) {
                cout << RED << "Line " << ln << ": Invalid WHILE syntax (Suggestion: while(condition))"
                     << RESET << endl;
                valid = false;
            } else if (regex_search(t, regex("^while\\s*\\(\\s*\\)"))) {
                cout << RED << "Line " << ln << ": WHILE condition is empty"
                     << RESET << endl;
                valid = false;
            }
        }

        // ---------------- 3) SEMICOLON CHECK ----------------
        // lines that should NOT end with semicolon
        bool endsWithBrace = (!t.empty() && t.back() == '{');
        bool isJustBrace = (t == "{" || t == "}");
        bool isControl = regex_search(t, regex("^(if|while|for)\\b"));

        // return statement must end with ;
        if (regex_search(t, regex("^return\\b"))) {
            if (t.back() != ';') {
                cout << RED << "Line " << ln << ": Missing semicolon after return statement"
                     << RESET << endl;
                valid = false;
            }
            ln++;
            continue;
        }

        // assignment statement (must contain single '=' not '==', '!=', '<=', '>=')
        bool hasAssignment = false;
        if (t.find('=') != string::npos) {
            if (t.find("==") == string::npos &&
                t.find("!=") == string::npos &&
                t.find("<=") == string::npos &&
                t.find(">=") == string::npos) {
                hasAssignment = true;
            }
        }

        // declaration statement: int a; float b; char c;
        bool isDeclaration = regex_search(t, regex("^(int|float|char|double|long|short)\\b"));

        // if it's declaration or assignment, it must end with ;
        if (!isControl && !isJustBrace && !endsWithBrace) {
            if ((isDeclaration || hasAssignment) && t.back() != ';') {
                cout << RED << "Line " << ln << ": Missing semicolon ';' at end of statement"
                     << RESET << endl;
                valid = false;
            }
        }

        ln++;
    }

    // ---------------- FINAL UNMATCHED OPENING BRACKETS ----------------
    if (!st.empty()) {
        cout << RED << "\nMissing closing brackets: " << st.size()
             << " (Suggestion: add missing ')', '}', or ']')" << RESET << endl;
        valid = false;
    }

    if (valid)
        success("Syntax is VALID ✔️");
    else
        error("Syntax is INVALID ❌");

    in.close();
}



// ---------------- ERROR DETECTION (Improved) ----------------
void errorDetection(const string &file) {
    ifstream in(file);
    if (!in) {
        error("File not found!");
        return;
    }

    header("ERROR DETECTION");

    string line;
    int ln = 1;

    // For full file bracket checking
    int roundOpen = 0, roundClose = 0;
    int curlyOpen = 0, curlyClose = 0;

    while (getline(in, line)) {

        // ---------------- 1) Unknown Symbol Detection ----------------
        // Allow: letters, digits, underscore, spaces, operators, quotes, brackets, punctuation
        if (regex_search(line, regex("[^a-zA-Z0-9_ \\t;=+\\-*/(){}<>\\[\\],:\"\'\\.]"))) {
            cout << RED << "Line " << ln << ": Unknown symbol found" << RESET << endl;
        }

        // ---------------- 2) Extra Semicolon ----------------
        if (line.find(";;") != string::npos) {
            cout << YELLOW << "Line " << ln << ": Extra semicolon detected (Suggestion: remove one ';')"
                 << RESET << endl;
        }

        // ---------------- 3) Missing Semicolon (Basic Rule) ----------------
        // Check only lines that look like statements (not empty, not { }, not preprocessor, not control line)
        string trimmed = line;
        trimmed = regex_replace(trimmed, regex("^\\s+|\\s+$"), "");

        bool looksLikeStatement =
            !trimmed.empty() &&
            trimmed[0] != '#' &&
            trimmed != "{" &&
            trimmed != "}" &&
            trimmed.find("if") == string::npos &&
            trimmed.find("while") == string::npos &&
            trimmed.find("for") == string::npos;

        // If statement contains '=' or 'return' and doesn't end with ';'
        if (looksLikeStatement) {
            bool hasAssign = (trimmed.find("=") != string::npos);
            bool hasReturn = (trimmed.find("return") != string::npos);

            if ((hasAssign || hasReturn) && trimmed.back() != ';' && trimmed.back() != '{' && trimmed.back() != '}') {
                cout << RED << "Line " << ln << ": Missing semicolon (Suggestion: add ';')"
                     << RESET << endl;
            }
        }

        // ---------------- 4) Missing Parentheses in if/while ----------------
        if (trimmed.find("if") != string::npos) {
            if (trimmed.find("(") == string::npos || trimmed.find(")") == string::npos) {
                cout << RED << "Line " << ln << ": If condition missing parentheses (Suggestion: use if(condition))"
                     << RESET << endl;
            }
        }

        if (trimmed.find("while") != string::npos) {
            if (trimmed.find("(") == string::npos || trimmed.find(")") == string::npos) {
                cout << RED << "Line " << ln << ": While condition missing parentheses (Suggestion: use while(condition))"
                     << RESET << endl;
            }
        }

        // ---------------- 5) Missing Quotes Check ----------------
        // Count " in a line, if odd => missing quote
        int doubleQuotes = count(line.begin(), line.end(), '"');
        if (doubleQuotes % 2 != 0) {
            cout << RED << "Line " << ln << ": Missing closing double quote (\") in string literal"
                 << RESET << endl;
        }

        // Count ' in a line, if odd => missing quote
        int singleQuotes = count(line.begin(), line.end(), '\'');
        if (singleQuotes % 2 != 0) {
            cout << RED << "Line " << ln << ": Missing closing single quote (') in char literal"
                 << RESET << endl;
        }

        // ---------------- 6) Bracket Counting (Whole File) ----------------
        roundOpen += count(line.begin(), line.end(), '(');
        roundClose += count(line.begin(), line.end(), ')');

        curlyOpen += count(line.begin(), line.end(), '{');
        curlyClose += count(line.begin(), line.end(), '}');

        // Extra closing bracket early detection
        if (roundClose > roundOpen) {
            cout << YELLOW << "Line " << ln << ": Extra ')' found" << RESET << endl;
            roundClose = roundOpen; // prevent repeated spam
        }

        if (curlyClose > curlyOpen) {
            cout << YELLOW << "Line " << ln << ": Extra '}' found" << RESET << endl;
            curlyClose = curlyOpen;
        }

        ln++;
    }

    // ---------------- FINAL MISSING BRACKETS CHECK ----------------
    if (roundOpen > roundClose) {
        cout << RED << "\nMissing ')' : " << (roundOpen - roundClose)
             << " (Suggestion: add closing parentheses)" << RESET << endl;
    }
    if (curlyOpen > curlyClose) {
        cout << RED << "\nMissing '}' : " << (curlyOpen - curlyClose)
             << " (Suggestion: add closing curly braces)" << RESET << endl;
    }

    success("Error Detection Completed!");
    in.close();
}


// ---------------- MAIN MENU ----------------
int main() {
    string file = "input.txt";
    int choice;

    while (true) {
        header("INTELLIPARSE++");
        cout << CYAN << "Input File: " << file << RESET << "\n\n";
        cout << "1. Remove Comments\n";
        cout << "2. Lexical Analysis\n";
        cout << "3. Syntax Analysis\n";
        cout << "4. Error Detection\n";
        cout << "5. Full Analysis\n";
        cout << "6. Exit\n\n";
        cout << "Enter choice: ";
        cin >> choice;

        switch (choice) {
            case 1:
                removeComments(file, "cleaned.txt");
                break;

            case 2:
                removeComments(file, "cleaned.txt");
                lexicalAnalysis("cleaned.txt");
                break;

            case 3:
                removeComments(file, "cleaned.txt");
                syntaxCheck("cleaned.txt");
                break;

            case 4:
                removeComments(file, "cleaned.txt");
                errorDetection("cleaned.txt");
                break;

            case 5:
                removeComments(file, "cleaned.txt");
                lexicalAnalysis("cleaned.txt");
                syntaxCheck("cleaned.txt");
                errorDetection("cleaned.txt");
                break;

            case 6:
                success("Thank you for using IntelliParse++");
                return 0;

            default:
                error("Invalid choice!");
        }
    }
}
