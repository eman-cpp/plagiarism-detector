#include "detector_core.h"

// Static member initialization
int PlagiarismDetector::comparisonCount = 0;

// --- UTILITY FUNCTIONS ---
string readFileContent(const string& path) {
    ifstream in(path);
    if (!in) throw runtime_error("Cannot open file: " + path);
    stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

string normalizeText(const string& text) {
    string result;
    for (unsigned char ch : text) {
        if (isalnum(ch) || isspace(ch)) result += static_cast<char>(tolower(ch));
        else result += ' ';
    }
    return result;
}

vector<string> tokenizeText(const string& text) {
    stringstream ss(normalizeText(text));
    vector<string> words;
    string word;
    while (ss >> word) words.push_back(word);
    return words;
}

// --- DOCUMENT ---
Document::Document(const string& name, const string& text)
    : fileName(name), content(text) {}

const string& Document::getName() const { return fileName; }
const string& Document::getContent() const { return content; }

// --- JACCARD METRIC ---
double JaccardMetric::calculate(const string& a, const string& b) const {
    set<string> A, B;
    for (const auto& w : tokenizeText(a)) A.insert(w);
    for (const auto& w : tokenizeText(b)) B.insert(w);

    if (A.empty() && B.empty()) return 100.0;
    if (A.empty() || B.empty()) return 0.0;

    size_t intersection = 0;
    for (const auto& w : A) if (B.count(w)) ++intersection;
    size_t unionSize = A.size() + B.size() - intersection;
    return unionSize ? (100.0 * intersection / unionSize) : 0.0;
}
string JaccardMetric::name() const { return "Jaccard Index"; }

// --- COSINE METRIC ---
double CosineMetric::calculate(const string& a, const string& b) const {
    map<string, int> A, B;
    for (const auto& w : tokenizeText(a)) ++A[w];
    for (const auto& w : tokenizeText(b)) ++B[w];

    double dot = 0, normA = 0, normB = 0;
    for (const auto& p : A) {
        normA += p.second * p.second;
        auto it = B.find(p.first);
        if (it != B.end()) dot += p.second * it->second;
    }
    for (const auto& p : B) normB += p.second * p.second;

    if (normA == 0 && normB == 0) return 100.0;
    if (normA == 0 || normB == 0) return 0.0;
    return 100.0 * dot / (sqrt(normA) * sqrt(normB));
}
string CosineMetric::name() const { return "Cosine Similarity"; }

// --- N-GRAM METRIC ---
set<string> NGramMetric::grams(const string& text, size_t n) {
    vector<string> words = tokenizeText(text);
    set<string> result;
    if (words.size() < n) {
        if (!words.empty()) {
            string joined;
            for (const auto& w : words) joined += w + " ";
            result.insert(joined);
        }
        return result;
    }
    for (size_t i = 0; i + n <= words.size(); ++i) {
        string g;
        for (size_t j = 0; j < n; ++j) g += words[i + j] + " ";
        result.insert(g);
    }
    return result;
}

double NGramMetric::calculate(const string& a, const string& b) const {
    auto A = grams(a, 3), B = grams(b, 3);
    if (A.empty() && B.empty()) return 100.0;
    if (A.empty() || B.empty()) return 0.0;

    size_t common = 0;
    for (const auto& g : A) if (B.count(g)) ++common;
    size_t total = A.size() + B.size() - common;
    return total ? (100.0 * common / total) : 0.0;
}
string NGramMetric::name() const { return "3-Word N-Gram"; }

// --- REPORTABLE & HISTORY ---
void Reportable::saveReport(const string& path, const string& report) const {
    ofstream out(path);
    if (!out) throw runtime_error("Cannot write report to file: " + path);
    out << report;
}

void History::addRecord(const string& record) { records.push_back(record); }
const vector<string>& History::getRecords() const { return records; }
void History::clearHistory() { records.clear(); }

// --- PLAGIARISM DETECTOR ---
PlagiarismDetector::PlagiarismDetector() {
    metrics.push_back(make_unique<JaccardMetric>());
    metrics.push_back(make_unique<CosineMetric>());
    metrics.push_back(make_unique<NGramMetric>());
}

void PlagiarismDetector::compare(const Document& a, const Document& b,
                                 vector<pair<string, double>>& outScores, string& outReport) {
    ++comparisonCount;
    outScores.clear();

    for (const auto& metric : metrics) {
        double score = metric->calculate(a.getContent(), b.getContent());
        outScores.push_back({metric->name(), score});
    }

    ostringstream out;
    out << "========================================================\n"
        << "             PLAGIARISM EVALUATION REPORT               \n"
        << "========================================================\n\n"
        << "Document 1: " << a.getName() << "\n"
        << "Document 2: " << b.getName() << "\n\n"
        << "SIMILARITY METRICS RESULTS:\n"
        << "--------------------------------------------------------\n";
    for (const auto& s : outScores) {
        out << left << setw(25) << s.first << ": " << fixed << setprecision(2) << s.second << "%\n";
    }
    out << "--------------------------------------------------------\n";

    double avg = (outScores[0].second + outScores[1].second + outScores[2].second) / 3.0;
    out << "OVERALL AVERAGE SIMILARITY: " << fixed << setprecision(2) << avg << "%\n\n";

    if (avg >= 70.0) out << "VERDICT: [HIGH RISK] Significant Plagiarism Detected!\n";
    else if (avg >= 30.0) out << "VERDICT: [MODERATE] Partial Overlap / Common References.\n";
    else out << "VERDICT: [SAFE] Content is largely original.\n";

    outReport = out.str();
    addRecord(a.getName() + " vs " + b.getName() + " (Avg: " + to_string((int)avg) + "%)");
}

PlagiarismDetector& PlagiarismDetector::operator+=(const string& note) {
    addRecord(note);
    return *this;
}

vector<string> PlagiarismDetector::matchingPhrases(const string& a, const string& b) {
    vector<string> A = tokenizeText(a), B = tokenizeText(b);
    set<string> wordsB(B.begin(), B.end());
    set<string> common;
    for (const auto& w : A) if (wordsB.count(w)) common.insert(w);
    return vector<string>(common.begin(), common.end());
}