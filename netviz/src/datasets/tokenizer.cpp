#include "parsing.h"
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace dataset {
bool SameWord(const std::string& word, const char* expected) {
    const char* actual = word.c_str();
    while (*actual != '\0' && *expected != '\0') {
        unsigned char a = static_cast<unsigned char>(*actual);
        unsigned char b = static_cast<unsigned char>(*expected);
        if (std::toupper(a) != std::toupper(b)) return false;
        actual++;
        expected++;
    }
    return *actual == *expected;
}

bool ParseNumber(const std::string& text, double* result) {
    const char* start = text.c_str();
    char* end = nullptr;
    double value = std::strtod(start, &end);

    // reject trailing junk as well as missing numbers
    if (end == start || *end != '\0') return false;
    if (!std::isfinite(value)) return false;

    *result = value;
    return true;
}

int SplitWords(const std::string& line, std::string words[], int maxWords) {
    int count = 0;
    size_t position = 0;

    while (position < line.size()) {
        while (position < line.size() && (line[position] == ' ' || line[position] == '\t')) {
            position++;
        }
        if (position >= line.size()) break;

        if (count == maxWords) return maxWords + 1;

        size_t start = position;
        while (position < line.size() && line[position] != ' ' && line[position] != '\t') {
            position++;
        }
        words[count] = line.substr(start, position - start);
        count++;
    }

    return count;
}

bool ReadNextLine(const std::string& text, size_t& position, std::string& line) {
    if (position >= text.size()) return false;

    size_t start = position;
    while (position < text.size() && text[position] != '\n') {
        position++;
    }

    line = text.substr(start, position - start);
    if (position < text.size() && text[position] == '\n') {
        position++;
    }
    return true;
}

void CleanLine(std::string& line) {
    size_t comment = line.find('#');
    if (comment != std::string::npos) {
        line.erase(comment);
    }

    while (!line.empty()) {
        char last = line[line.size() - 1];
        if (last != ' ' && last != '\t' && last != '\r') break;
        line.resize(line.size() - 1);
    }
}

size_t SkipUtf8Bom(const std::string& text) {
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        return 3;
    }
    return 0;
}
}
