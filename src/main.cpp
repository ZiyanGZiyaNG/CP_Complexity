#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cctype>
#include <algorithm>

using namespace std;

struct Complexity {
    int n_pow = 0;     // n 的次方
    int log_pow = 0;   // log n 的次方
    bool exp2 = false; // O(2^n)

    Complexity() = default;
    Complexity(int n_, int log_, bool e = false) : n_pow(n_), log_pow(log_), exp2(e) {}
};

string trim(const string& s) {
    int l = 0, r = (int)s.size() - 1;
    while (l <= r && isspace((unsigned char)s[l])) l++;
    while (r >= l && isspace((unsigned char)s[r])) r--;
    if (l > r) return "";
    return s.substr(l, r - l + 1);
}

string remove_line_comment(const string& s) {
    size_t pos = s.find("//");
    if (pos == string::npos) return s;
    return s.substr(0, pos);
}

bool contains_word(const string& s, const string& w) {
    for (int i = 0; i + (int)w.size() - 1 < (int)s.size(); i++) {
        if (s.substr(i, w.size()) == w) {
            bool left_ok = (i == 0 || !(isalnum((unsigned char)s[i - 1]) || s[i - 1] == '_'));
            bool right_ok = (i + (int)w.size() >= (int)s.size() ||
                             !(isalnum((unsigned char)s[i + w.size()]) || s[i + w.size()] == '_'));
            if (left_ok && right_ok) return true;
        }
    }
    return false;
}

string extract_parentheses_content_after_keyword(const string& s, const string& keyword) {
    int pos = -1;
    for (int i = 0; i + (int)keyword.size() - 1 < (int)s.size(); i++) {
        if (s.substr(i, keyword.size()) == keyword) {
            bool left_ok = (i == 0 || !(isalnum((unsigned char)s[i - 1]) || s[i - 1] == '_'));
            bool right_ok = (i + (int)keyword.size() >= (int)s.size() ||
                             !(isalnum((unsigned char)s[i + keyword.size()]) || s[i + keyword.size()] == '_'));
            if (!left_ok || !right_ok) continue;

            int j = i + (int)keyword.size();
            while (j < (int)s.size() && isspace((unsigned char)s[j])) j++;
            if (j < (int)s.size() && s[j] == '(') {
                pos = j;
                break;
            }
        }
    }

    if (pos == -1) return "";

    int dep = 0;
    int start = pos + 1;
    for (int i = pos; i < (int)s.size(); i++) {
        if (s[i] == '(') dep++;
        else if (s[i] == ')') {
            dep--;
            if (dep == 0) {
                return s.substr(start, i - start);
            }
        }
    }
    return "";
}

vector<string> split_by_semicolon(const string& s) {
    vector<string> parts;
    string cur;
    for (char c : s) {
        if (c == ';') {
            parts.push_back(trim(cur));
            cur.clear();
        } else {
            cur += c;
        }
    }
    parts.push_back(trim(cur));
    return parts;
}

Complexity better_of(const Complexity& a, const Complexity& b) {
    if (a.exp2 != b.exp2) return a.exp2 ? a : b;
    if (a.n_pow != b.n_pow) return (a.n_pow > b.n_pow ? a : b);
    if (a.log_pow != b.log_pow) return (a.log_pow > b.log_pow ? a : b);
    return a;
}

Complexity add_complexity(const Complexity& a, const Complexity& b) {
    if (a.exp2 || b.exp2) return Complexity(0, 0, true);
    return Complexity(a.n_pow + b.n_pow, a.log_pow + b.log_pow, false);
}

string complexity_to_string(const Complexity& c) {
    if (c.exp2) return "O(2^n)";
    if (c.n_pow == 0 && c.log_pow == 0) return "O(1)";
    if (c.n_pow == 0 && c.log_pow == 1) return "O(log n)";
    if (c.n_pow == 0 && c.log_pow > 1) return "O((log n)^" + to_string(c.log_pow) + ")";

    string ans = "O(";
    if (c.n_pow == 1) ans += "n";
    else ans += "n^" + to_string(c.n_pow);

    if (c.log_pow == 1) ans += " log n";
    else if (c.log_pow > 1) ans += " (log n)^" + to_string(c.log_pow);

    ans += ")";
    return ans;
}

Complexity classify_for_line(const string& line) {
    string inside = extract_parentheses_content_after_keyword(line, "for");
    if (inside.empty()) return Complexity(1, 0); // 保守當 O(n)

    int semicolon_cnt = 0;
    for (char c : inside) if (c == ';') semicolon_cnt++;

    // range-based for
    if (semicolon_cnt == 0 && inside.find(':') != string::npos) {
        return Complexity(1, 0);
    }

    vector<string> parts = split_by_semicolon(inside);
    if ((int)parts.size() != 3) return Complexity(1, 0);

    string update = parts[2];

    if (update.find("*=") != string::npos || update.find("/=") != string::npos)
        return Complexity(0, 1);

    if (update.find("++") != string::npos || update.find("--") != string::npos ||
        update.find("+=") != string::npos || update.find("-=") != string::npos)
        return Complexity(1, 0);

    if (update.find('=') != string::npos && update.find('*') != string::npos)
        return Complexity(0, 1);
    if (update.find('=') != string::npos && update.find('/') != string::npos)
        return Complexity(0, 1);
    if (update.find('=') != string::npos && update.find('+') != string::npos)
        return Complexity(1, 0);
    if (update.find('=') != string::npos && update.find('-') != string::npos)
        return Complexity(1, 0);

    return Complexity(1, 0);
}

Complexity classify_while_block(const string& header, const vector<string>& body) {
    string cond = extract_parentheses_content_after_keyword(header, "while");
    if (cond.empty()) return Complexity(1, 0);

    // 嘗試抓條件中的主要變數
    string var = "";
    for (int i = 0; i < (int)cond.size(); i++) {
        if (isalpha((unsigned char)cond[i]) || cond[i] == '_') {
            int j = i;
            while (j < (int)cond.size() && (isalnum((unsigned char)cond[j]) || cond[j] == '_')) j++;
            string token = cond.substr(i, j - i);
            if (token != "int" && token != "long" && token != "while" &&
                token != "if" && token != "return") {
                var = token;
                break;
            }
            i = j - 1;
        }
    }

    if (var.empty()) return Complexity(1, 0);

    bool linear = false;
    bool logg = false;

    for (string line : body) {
        line = remove_line_comment(line);
        if (line.find(var + "++") != string::npos ||
            line.find("++" + var) != string::npos ||
            line.find(var + "--") != string::npos ||
            line.find("--" + var) != string::npos ||
            line.find(var + "+=") != string::npos ||
            line.find(var + "-=") != string::npos ||
            line.find(var + " = " + var + " +") != string::npos ||
            line.find(var + "=" + var + "+") != string::npos ||
            line.find(var + " = " + var + " -") != string::npos ||
            line.find(var + "=" + var + "-") != string::npos) {
            linear = true;
        }

        if (line.find(var + "*=") != string::npos ||
            line.find(var + "/=") != string::npos ||
            line.find(var + " = " + var + " *") != string::npos ||
            line.find(var + "=" + var + "*") != string::npos ||
            line.find(var + " = " + var + " /") != string::npos ||
            line.find(var + "=" + var + "/") != string::npos) {
            logg = true;
        }
    }

    if (logg) return Complexity(0, 1);
    if (linear) return Complexity(1, 0);
    return Complexity(1, 0);
}

bool looks_like_function_header(const string& line) {
    string s = trim(line);
    if (s.empty()) return false;
    if (contains_word(s, "if")) return false;
    if (contains_word(s, "for")) return false;
    if (contains_word(s, "while")) return false;
    if (contains_word(s, "switch")) return false;
    if (s.find('(') == string::npos || s.find(')') == string::npos) return false;
    if (s.find('{') == string::npos) return false;
    if (s.find(';') != string::npos) return false;
    return true;
}

string extract_function_name(const string& line) {
    int p = (int)line.find('(');
    if (p == -1) return "";

    int i = p - 1;
    while (i >= 0 && isspace((unsigned char)line[i])) i--;
    int r = i;
    while (i >= 0 && (isalnum((unsigned char)line[i]) || line[i] == '_')) i--;
    int l = i + 1;

    if (l <= r) return line.substr(l, r - l + 1);
    return "";
}

Complexity analyze_recursive_function(const string& func_name, const vector<string>& body) {
    int self_calls = 0;
    bool minus_one = false;
    bool divide_two = false;

    for (string line : body) {
        line = remove_line_comment(line);
        size_t pos = line.find(func_name + "(");
        while (pos != string::npos) {
            self_calls++;
            size_t st = pos + func_name.size() + 1;
            size_t ed = line.find(')', st);
            if (ed != string::npos) {
                string arg = line.substr(st, ed - st);
                if (arg.find("-1") != string::npos || arg.find("- 1") != string::npos)
                    minus_one = true;
                if (arg.find("/2") != string::npos || arg.find("/ 2") != string::npos)
                    divide_two = true;
            }
            pos = line.find(func_name + "(", pos + 1);
        }
    }

    if (self_calls == 0) return Complexity(0, 0);
    if (self_calls >= 2) {
        if (minus_one) return Complexity(0, 0, true); // 粗略當 O(2^n)
        if (divide_two) return Complexity(1, 0);      // 粗略當 O(n)
        return Complexity(0, 0, true);
    }

    // self_calls == 1
    if (divide_two) return Complexity(0, 1); // O(log n)
    if (minus_one) return Complexity(1, 0);  // O(n)
    return Complexity(1, 0);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: repoexplain <file.cpp>\n";
        return 1;
    }

    string filename = argv[1];
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Error: Cannot open file\n";
        return 1;
    }

    vector<string> lines;
    string line;
    while (getline(file, line)) {
        lines.push_back(line);
    }

    Complexity best(0, 0, false);

    // ===== 分析 for / while 的巢狀 =====
    vector<Complexity> active;
    string pending_kind = "";
    Complexity pending_complexity(0, 0);

    for (int i = 0; i < (int)lines.size(); i++) {
        string cur = trim(remove_line_comment(lines[i]));
        if (cur.empty()) continue;

        // 如果上一個 loop 等下一行 {
        if (!pending_kind.empty()) {
            if (cur.find('{') != string::npos) {
                active.push_back(pending_complexity);
                Complexity chain(0, 0);
                for (auto c : active) chain = add_complexity(chain, c);
                best = better_of(best, chain);
                pending_kind.clear();
                pending_complexity = Complexity(0, 0);
            } else {
                pending_kind.clear();
                pending_complexity = Complexity(0, 0);
            }
        }

        // 先處理右大括號
        for (char c : cur) {
            if (c == '}') {
                if (!active.empty()) active.pop_back();
            }
        }

        // for
        if (contains_word(cur, "for")) {
            Complexity c = classify_for_line(cur);
            if (cur.find('{') != string::npos) {
                active.push_back(c);
                Complexity chain(0, 0);
                for (auto x : active) chain = add_complexity(chain, x);
                best = better_of(best, chain);
            } else {
                pending_kind = "for";
                pending_complexity = c;
            }
        }

        // while
        else if (contains_word(cur, "while")) {
            // 先抓 body
            vector<string> body;
            int brace = 0;
            int j = i;

            if (cur.find('{') != string::npos) {
                brace++;
            } else {
                int k = i + 1;
                while (k < (int)lines.size() && trim(remove_line_comment(lines[k])).empty()) k++;
                if (k < (int)lines.size() && lines[k].find('{') != string::npos) {
                    j = k;
                    brace = 1;
                } else {
                    // 單行 while，先保守當 O(n)
                    Complexity c(1, 0);
                    best = better_of(best, c);
                    continue;
                }
            }

            for (j = j + 1; j < (int)lines.size(); j++) {
                string t = remove_line_comment(lines[j]);
                for (char ch : t) {
                    if (ch == '{') brace++;
                    else if (ch == '}') brace--;
                }
                if (brace <= 0) break;
                body.push_back(lines[j]);
            }

            Complexity c = classify_while_block(cur, body);

            if (cur.find('{') != string::npos) {
                active.push_back(c);
                Complexity chain(0, 0);
                for (auto x : active) chain = add_complexity(chain, x);
                best = better_of(best, chain);
            } else {
                pending_kind = "while";
                pending_complexity = c;
            }
        }
    }

    // ===== 分析遞迴 =====
    for (int i = 0; i < (int)lines.size(); i++) {
        string cur = trim(remove_line_comment(lines[i]));
        if (!looks_like_function_header(cur)) continue;

        string func_name = extract_function_name(cur);
        if (func_name.empty()) continue;

        vector<string> body;
        int brace = 0;

        for (char c : cur) {
            if (c == '{') brace++;
            else if (c == '}') brace--;
        }

        int j = i + 1;
        for (; j < (int)lines.size(); j++) {
            string t = remove_line_comment(lines[j]);
            for (char c : t) {
                if (c == '{') brace++;
                else if (c == '}') brace--;
            }
            if (brace <= 0) break;
            body.push_back(lines[j]);
        }

        Complexity rec = analyze_recursive_function(func_name, body);
        best = better_of(best, rec);
    }

    cout << complexity_to_string(best) << '\n';
    return 0;
}
