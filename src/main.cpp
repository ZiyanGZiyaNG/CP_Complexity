#include <iostream>
#include <stack>
#include <string>
#include <vector>
#include <fstream>
using namespace std;

string loop_type(string line)
{
    if (line.find("*=") != string::npos) return "log";
    if (line.find("/=") != string::npos) return "log";

    if (line.find("++") != string::npos) return "linear";
    if (line.find("--") != string::npos) return "linear";
    if (line.find("+=") != string::npos) return "linear";
    if (line.find("-=") != string::npos) return "linear";

    return "linear";
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage: repoexplain <file.cpp>\n";
        return 1;
    }

    string filename = argv[1];
    ifstream file(filename);

    if (!file.is_open())
    {
        cout << "Error: Cannot open file\n";
        return 1;
    }

    vector<string> lines;
    string line;

    while (getline(file, line)) lines.emplace_back(line);

    stack<string> st;
    int linear = 0, logv = 0;
    int best_linear = 0, best_log = 0;

    for (int i = 0; i < lines.size(); i++)
    {
        if (lines[i].find("for(") != string::npos || lines[i].find("for (") != string::npos)
        {
            string type = loop_type(lines[i]);
            st.push(type);

            if (type == "linear") linear++;
            else if (type == "log") logv++;

            
            if (linear > best_linear || (linear == best_linear && logv > best_log))
            {
                best_linear = linear;
                best_log = logv;
            }
        }

        if (lines[i].find("}") != string::npos)
        {
            if (!st.empty())
            {
                if (st.top() == "linear") linear--;
                else if (st.top() == "log") logv--;
                st.pop();
            }
        }
    }

    if (best_linear == 0 && best_log == 0) cout << "O(1)\n";
    else if (best_linear == 0 && best_log == 1) cout << "O(log n)\n";
    else if (best_linear == 1 && best_log == 0) cout << "O(n)\n";
    else if (best_linear == 1 && best_log == 1) cout << "O(n log n)\n";
    else if (best_linear >= 2 && best_log == 0) cout << "O(n^" << best_linear << ")\n";
    else if (best_linear >= 2 && best_log == 1) cout << "O(n^" << best_linear << " log n)\n";
    else if (best_linear == 0 && best_log >= 2) cout << "O((log n)^" << best_log << ")\n";
    else cout << "O(n^" << best_linear << " (log n)^" << best_log << ")\n";

    return 0;
}