#include <algorithm>
#include <cctype>
#include <chrono>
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
using Clock = chrono::steady_clock;

struct SearchIndex {
    vector<string> docNames;
    vector<int> docLengths;
    unordered_map<string, unordered_map<int, int>> invertedIndex;
    double indexTimeMs = 0.0;
};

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

bool buildIndex(const string& folder, SearchIndex& idx) {
    if (!fs::exists(folder) || !fs::is_directory(folder)) {
        cerr << "Folder not found: " << folder << "\n";
        return false;
    }

    idx = SearchIndex{};
    auto start = Clock::now();

    for (const auto& entry : fs::directory_iterator(folder)) {
        if (!entry.is_regular_file()) continue;

        auto ext = entry.path().extension();
        if (ext != ".txt" && ext != ".md") continue;

        ifstream file(entry.path());
        if (!file) continue;

        ostringstream buffer;
        buffer << file.rdbuf();

        vector<string> tokens = tokenize(buffer.str());
        int docId = static_cast<int>(idx.docNames.size());
        idx.docNames.push_back(entry.path().filename().string());
        idx.docLengths.push_back(static_cast<int>(tokens.size()));

        for (const string& token : tokens) {
            idx.invertedIndex[token][docId]++;
        }
    }

    auto end = Clock::now();
    idx.indexTimeMs = chrono::duration<double, milli>(end - start).count();
    return true;
}

vector<pair<int, double>> searchRanked(
    const string& query,
    const SearchIndex& idx,
    double& searchTimeMs
) {
    auto start = Clock::now();
    vector<string> queryTokens = tokenize(query);
    if (queryTokens.empty()) {
        searchTimeMs = 0.0;
        return {};
    }

    double totalDocs = static_cast<double>(idx.docLengths.size());
    unordered_map<int, double> scores;

    for (const string& term : queryTokens) {
        auto it = idx.invertedIndex.find(term);
        if (it == idx.invertedIndex.end()) continue;

        double docFreq = static_cast<double>(it->second.size());
        double idf = log((totalDocs + 1.0) / (docFreq + 1.0)) + 1.0;

        for (const auto& [docId, count] : it->second) {
            if (idx.docLengths[docId] == 0) continue;
            double tf = static_cast<double>(count) / static_cast<double>(idx.docLengths[docId]);
            scores[docId] += tf * idf;
        }
    }

    vector<pair<int, double>> results(scores.begin(), scores.end());
    sort(results.begin(), results.end(),
         [](const pair<int, double>& a, const pair<int, double>& b) {
             return a.second > b.second;
         });

    auto end = Clock::now();
    searchTimeMs = chrono::duration<double, milli>(end - start).count();
    return results;
}

void printStats(const string& folder, const SearchIndex& idx) {
    long long totalTokens = 0;
    for (int len : idx.docLengths) totalTokens += len;

    cout << "\n--- Index Stats ---\n"
         << "Folder:       " << folder << "\n"
         << "Documents:    " << idx.docNames.size() << "\n"
         << "Total tokens: " << totalTokens << "\n"
         << "Unique words: " << idx.invertedIndex.size() << "\n"
         << "Index time:   " << fixed << setprecision(3) << idx.indexTimeMs << " ms\n";
}

void runBenchmark(const string& folder, const SearchIndex& idx) {
    vector<string> testQueries = {
        "search engine",
        "fast ranking algorithm",
        "document index performance",
        "cpp memory map",
        "information retrieval"
    };

    double totalSearchMs = 0.0;
    cout << "\n--- Benchmark (" << idx.docNames.size() << " docs in '" << folder << "') ---\n"
         << "Indexing time: " << fixed << setprecision(3) << idx.indexTimeMs << " ms\n";

    for (const string& q : testQueries) {
        double queryMs = 0.0;
        auto results = searchRanked(q, idx, queryMs);
        totalSearchMs += queryMs;
        cout << "  Query \"" << q << "\" -> " << results.size()
             << " matches in " << fixed << setprecision(4) << queryMs << " ms\n";
    }

    double avgMs = totalSearchMs / static_cast<double>(testQueries.size());
    cout << "Average query time: " << fixed << setprecision(4) << avgMs << " ms\n";
}

int main() {
    string folder = "docs";
    SearchIndex idx;

    if (!buildIndex(folder, idx)) {
        return 1;
    }

    cout << "C++17 Mini Search Engine ready (" << idx.docNames.size()
         << " docs indexed in " << fixed << setprecision(3) << idx.indexTimeMs << " ms).\n";

    while (true) {
        cout << "\n=== Menu ===\n"
             << "1. Search documents\n"
             << "2. Show index stats\n"
             << "3. Run query benchmark\n"
             << "4. Switch / re-index folder\n"
             << "5. Quit\n"
             << "Choice: ";

        string choice;
        if (!getline(cin, choice)) break;

        if (choice == "1") {
            cout << "Enter search query: ";
            string query;
            if (!getline(cin, query)) break;

            double searchMs = 0.0;
            auto results = searchRanked(query, idx, searchMs);

            if (results.empty()) {
                cout << "No matches found (" << fixed << setprecision(4) << searchMs << " ms).\n";
            } else {
                size_t limit = min<size_t>(results.size(), 10);
                cout << "Top " << limit << " of " << results.size()
                     << " matches (" << fixed << setprecision(4) << searchMs << " ms):\n";
                for (size_t i = 0; i < limit; ++i) {
                    const auto& [docId, score] = results[i];
                    cout << "  " << (i + 1) << ". " << idx.docNames[docId]
                         << " (score: " << fixed << setprecision(4) << score << ")\n";
                }
            }
        } else if (choice == "2") {
            printStats(folder, idx);
        } else if (choice == "3") {
            runBenchmark(folder, idx);
        } else if (choice == "4") {
            cout << "Enter folder path (e.g., docs or benchmark_docs): ";
            string newFolder;
            if (!getline(cin, newFolder) || newFolder.empty()) continue;

            SearchIndex newIdx;
            if (buildIndex(newFolder, newIdx)) {
                folder = newFolder;
                idx = move(newIdx);
                printStats(folder, idx);
            }
        } else if (choice == "5" || choice == "quit") {
            cout << "Goodbye!\n";
            break;
        } else {
            cout << "Invalid choice. Enter 1-5.\n";
        }
    }

    return 0;
}