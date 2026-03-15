#include <iostream>
#include <string>
#include <vector>
#include <fstream>
using namespace std;
int main(int argc, char* argv[])
{
	if (argc < 2)
	{
		cout << "Usage: repoexlain <file.cpp>\n"; // 層數
		return 1;
	}
	string filename = argv[1];
	ifstream file(filename);
	if (!file.is_open())
	{
		cout << "Error: Cannot open file\n"; // 不能打開檔案
		return 1;
	}
	
	vector<string> lines;
	string line;
	
	while (getline(file, line)) lines.emplace_back(line);
	cout << "Analyzing file: " << filename << endl;
	cout << "Total lines: " << lines.size() << endl; 

	int mx_loop = 0, cur_loop = 0;
	for (int i = 0; i < lines.size(); i++)
	{
		if (lines[i].find("for(") != string::npos or lines[i].find("for (") != string::npos or lines[i].find("while(") != string::npos or lines[i].find("while (") != string::npos)
		{
			cur_loop++;
			mx_loop = max(mx_loop, cur_loop);
		}

		if (lines[i].find("}") != string::npos) cur_loop--;
	}


	cout << "Analysis: " << endl;
	if (mx_loop == 0) cout << "O(1)\n";
	else if (mx_loop == 1) cout << "O(n)\n";
	else cout << "O(n^" << mx_loop << ")\n";
}