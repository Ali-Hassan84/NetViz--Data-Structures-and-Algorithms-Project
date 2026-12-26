#pragma once
#include "dataset.h"

namespace dataset {
void AddMessage(LoadReport& rep, int line, const char* format, const char* first = "",
                const char* second = "");
bool SameWord(const std::string& word, const char* expected);
bool ParseNumber(const std::string& text, double* result);
int SplitWords(const std::string& line, std::string words[], int maxWords);
bool ReadNextLine(const std::string& text, size_t& position, std::string& line);
void CleanLine(std::string& line);
size_t SkipUtf8Bom(const std::string& text);

void ParseNodeLine(const std::string words[], int wordCount, int lineNumber, bool geo, Graph& g,
                   LoadReport& rep, DynArray<Node*>& autoNodes);
void ParseEdgeLine(const std::string words[], int wordCount, int lineNumber, bool defaultUndirected, Graph& g,
                   LoadReport& rep);
}
