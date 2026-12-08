#ifndef DETECTOR_CORE_H
#define DETECTOR_CORE_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <stdexcept>

using namespace std;

// --- UTILITY FUNCTIONS ---
string readFileContent(const string& path);
string normalizeText(const string& text);
vector<string> tokenizeText(const string& text);

// --- OOP: ENCAPSULATION ---
class Document {
private:
    string fileName;
    string content;
public:
    Document(const string& name, const string& text);
    const string& getName() const;
    const string& getContent() const;
};

// --- OOP: ABSTRACTION & POLYMORPHISM (INTERFACE) ---
class SimilarityMetric {
public:
    virtual double calculate(const string& a, const string& b) const = 0;
    virtual string name() const = 0;
    virtual ~SimilarityMetric() = default;
};

// --- OOP: INHERITANCE (JACCARD) ---
class JaccardMetric : public SimilarityMetric {
public:
    double calculate(const string& a, const string& b) const override;
    string name() const override;
};

// --- OOP: INHERITANCE (COSINE) ---
class CosineMetric : public SimilarityMetric {
public:
    double calculate(const string& a, const string& b) const override;
    string name() const override;
};

// --- OOP: INHERITANCE (N-GRAM) ---
class NGramMetric : public SimilarityMetric {
private:
    static set<string> grams(const string& text, size_t n);
public:
    double calculate(const string& a, const string& b) const override;
    string name() const override;
};

// --- OOP: MULTIPLE INHERITANCE BASE 1 ---
class Reportable {
public:
    virtual void saveReport(const string& path, const string& report) const;
    virtual ~Reportable() = default;
};

// --- OOP: MULTIPLE INHERITANCE BASE 2 ---
class History {
protected:
    vector<string> records;
public:
    void addRecord(const string& record);
    const vector<string>& getRecords() const;
    void clearHistory();
};

// Forward declaration for friend function
class PlagiarismDetector;
void showComparisonCount();

// --- OOP: MULTIPLE INHERITANCE & POLYMORPHISM CONTROLLER ---
class PlagiarismDetector : public Reportable, public History {
private:
    vector<unique_ptr<SimilarityMetric>> metrics;
    static int comparisonCount;
    friend void showComparisonCount();
    friend class DetectorInspector;

public:
    PlagiarismDetector();
    ~PlagiarismDetector() override = default;

    // Core Comparison Function
    void compare(const Document& a, const Document& b,
                 vector<pair<string, double>>& outScores, string& outReport);

    // Operator Overloading
    PlagiarismDetector& operator+=(const string& note);

    // Template Function
    template <typename T>
    string getThresholdText(const T& threshold) const {
        return "Configured Similarity Threshold: " + to_string(threshold) + "%";
    }

    static vector<string> matchingPhrases(const string& a, const string& b);
    static int getComparisonCount() { return comparisonCount; }
};

// OOP: FRIEND CLASS
class DetectorInspector {
public:
    static int getCount() { return PlagiarismDetector::comparisonCount; }
};

#endif // DETECTOR_CORE_H