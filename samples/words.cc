// C++ の例: ファイルの中でよく出てくる言葉を数える (map、sort、ラムダ式)
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    std::ifstream in(argc > 1 ? argv[1] : "/h0/SOURCE/shell.c");
    std::map<std::string, int> count;
    std::string word;
    for (char c; in.get(c);) {
        if (isalpha((unsigned char)c) || c == '_') word += c;
        else if (!word.empty()) { count[word]++; word.clear(); }
    }
    std::vector<std::pair<std::string, int>> v(count.begin(), count.end());
    std::sort(v.begin(), v.end(), [](auto &a, auto &b) { return a.second > b.second; });
    for (size_t i = 0; i < v.size() && i < 12; i++)
        std::cout << v[i].second << "\t" << v[i].first << "\n";
}
