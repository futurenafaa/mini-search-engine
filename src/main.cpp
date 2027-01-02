#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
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

vector<pair<int, double>> searchRanked(
    const string& query,
    const unordered_map<string, unordered_map<int, int>>& invertedIndex,
    const vector<int>& docLengths
) {
    vector<string> queryTokens = tokenize(query);
    if (queryTokens.empty()) return {};

    double totalDocs = static_cast<double>(docLengths.size());
    unordered_map<int, double> scores;

    for (const string& term : queryTokens) {
        auto it = invertedIndex.find(term);
        if (it == invertedIndex.end()) continue;

        double docFreq = static_cast<double>(it->second.size());
        double idf = log((totalDocs + 1.0) / (docFreq + 1.0)) + 1.0;

        for (const auto& [docId, count] : it->second) {
            double tf = static_cast<double>(count) / static_cast<double>(docLengths[docId]);
            scores[docId] += tf * idf;
        }
    }

    vector<pair<int, double>> results(scores.begin(), scores.end());
    sort(results.begin(), results.end(),
         [](const pair<int, double>& a, const pair<int, double>& b) {
             return a.second > b.second;
         });

    return results;
}

int main() {
    string folder = "docs";

    if (!fs::exists(folder) || !fs::is_directory(folder)) {
        cerr << "Folder not found: " << folder << "\n";
        return 1;
    }

    // doc_id -> filename and total word count
    vector<string> docNames;
    vector<int> docLengths;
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

        vector<string> tokens = tokenize(buffer.str());
        int docId = static_cast<int>(docNames.size());
        docNames.push_back(entry.path().filename().string());
        docLengths.push_back(static_cast<int>(tokens.size()));

        for (const string& token : tokens) {
            invertedIndex[token][docId]++;
        }
    }

    cout << "Indexed " << docNames.size() << " documents ("
         << invertedIndex.size() << " unique words).\n";

    string query;
    cout << fixed << setprecision(4);
    while (true) {
        cout << "\nSearch query (or 'quit'): ";
        if (!getline(cin, query) || query == "quit") break;

        vector<pair<int, double>> results = searchRanked(query, invertedIndex, docLengths);

        if (results.empty()) {
            cout << "No matches found.\n";
        } else {
            cout << "Ranked results:\n";
            for (const auto& [docId, score] : results) {
                cout << "  - " << docNames[docId] << " (score: " << score << ")\n";
            }
        }
    }

    return 0;
}