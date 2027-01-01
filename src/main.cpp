#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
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

    // doc_id -> filename
    vector<string> docNames;
    // word -> {doc_id -> count}
    unordered_map<string, unordered_map<int, int>> invertedIndex;

    for (const auto& entry : fs::directory_iterator(folder)) {
        if (!entry.is_regular_file()) continue;

        auto ext = entry.path().extension();
        if (ext != ".txt" && ext != ".md") continue;

        ifstream file(entry.path());
        if (!file) continue;

        ostringstream buffer;
        buffer << file.rdbuf();

        int docId = static_cast<int>(docNames.size());
        docNames.push_back(entry.path().filename().string());

        for (const string& token : tokenize(buffer.str())) {
            invertedIndex[token][docId]++;
        }
    }

    cout << "Indexed " << docNames.size() << " documents ("
         << invertedIndex.size() << " unique words).\n";

    string query;
    while (true) {
        cout << "\nSearch word (or 'quit'): ";
        if (!getline(cin, query) || query == "quit") break;

        vector<string> queryTokens = tokenize(query);
        if (queryTokens.empty()) continue;

        string word = queryTokens[0];
        auto it = invertedIndex.find(word);

        if (it == invertedIndex.end()) {
            cout << "No matches for '" << word << "'.\n";
        } else {
            cout << "Matches for '" << word << "':\n";
            for (const auto& [docId, count] : it->second) {
                cout << "  - " << docNames[docId] << " (" << count << "x)\n";
            }
        }
    }

    return 0;
}