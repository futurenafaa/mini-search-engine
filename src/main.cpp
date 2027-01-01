#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;
namespace fs = filesystem;

vector<string> tokenize(const string& text) {
    vector<string> tokens;
    string word;

    for (unsigned char ch : text) {
        if (isalnum(ch)) {
            word.push_back(static_cast<char>(tolower(ch)));
        } else if (!word.empty()) {
            tokens.push_back(word);
            word.clear();
        }
    }
    if (!word.empty()) {
        tokens.push_back(word);
    }
    return tokens;
}

int main() {
    string folder = "docs";

    if (!fs::exists(folder) || !fs::is_directory(folder)) {
        cerr << "Folder not found: " << folder << "\n";
        return 1;
    }

    for (const auto& entry : fs::directory_iterator(folder)) {
        if (!entry.is_regular_file()) continue;

        auto ext = entry.path().extension();
        if (ext != ".txt" && ext != ".md") continue;

        ifstream file(entry.path());
        if (!file) continue;

        ostringstream buffer;
        buffer << file.rdbuf();

        auto tokens = tokenize(buffer.str());

        cout << entry.path().filename().string()
             << " (" << tokens.size() << " tokens): ";
        for (const auto& t : tokens) {
            cout << t << " ";
        }
        cout << "\n";
    }

    return 0;
}