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
}
