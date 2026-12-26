#include "parsing.h"
#include "geometry/layout.h"
#include "utilities/timer.h"
#include <cstdio>

using namespace dataset;

const int kMaxTokens = 8;

void dataset::AddMessage(LoadReport& rep, int line, const char* format, const char* first,
                         const char* second) {
    if (rep.messages.size >= kMaxStoredMessages) return;

    LoadMessage message;
    message.line = line;
    std::snprintf(message.text, sizeof(message.text), format, first, second);
    DynArrayPush(rep.messages, message);
}

bool ParseDatasetText(const char* text, size_t length, Graph& g, LoadReport& rep) {
    double startTime = NowNs();

    std::string path = rep.path;
    LoadReportFree(rep);
    rep = LoadReport();
    rep.path = path;

    std::string input;
    if (text != nullptr && length > 0) input.assign(text, length);

    bool geo = false;
    bool defaultUndirected = true;
    bool sawNode = false;
    std::string name;
    DynArray<Node*> autoNodes;

    std::string line;
    std::string words[kMaxTokens];

    // read nodes first so links can refer to ids further down the file
    size_t position = SkipUtf8Bom(input);
    int lineNumber = 0;

    while (ReadNextLine(input, position, line)) {
        lineNumber++;
        CleanLine(line);

        int wordCount = SplitWords(line, words, kMaxTokens);
        if (wordCount == 0) continue;

        if (wordCount > kMaxTokens) {
            rep.malformedLines++;
            AddMessage(rep, lineNumber, "too many fields on this line");
            continue;
        }

        if (SameWord(words[0], "NAME")) {
            name.clear();
            for (int i = 1; i < wordCount; ++i) {
                if (i > 1) name += ' ';
                name += words[i];
            }
        } else if (SameWord(words[0], "COORDS")) {
            if (wordCount != 2 || sawNode) {
                rep.malformedLines++;
                AddMessage(rep, lineNumber,
                           sawNode ? "COORDS must come before the first NODE"
                                   : "COORDS needs CARTESIAN or GEO");
            } else if (SameWord(words[1], "GEO")) {
                geo = true;
            } else if (SameWord(words[1], "CARTESIAN")) {
                geo = false;
            } else {
                rep.malformedLines++;
                AddMessage(rep, lineNumber, "COORDS needs CARTESIAN or GEO");
            }
        } else if (SameWord(words[0], "DEFAULT_LINK")) {
            if (wordCount == 2 && SameWord(words[1], "DIRECTED")) {
                defaultUndirected = false;
            } else if (wordCount == 2 && SameWord(words[1], "UNDIRECTED")) {
                defaultUndirected = true;
            } else {
                rep.malformedLines++;
                AddMessage(rep, lineNumber, "DEFAULT_LINK needs DIRECTED or UNDIRECTED");
            }
        } else if (SameWord(words[0], "NODE") || SameWord(words[0], "ROUTER")) {
            sawNode = true;
            ParseNodeLine(words, wordCount, lineNumber, geo, g, rep, autoNodes);
        } else if (!SameWord(words[0], "EDGE")) {
            rep.malformedLines++;
            AddMessage(rep, lineNumber, "unknown keyword '%s'", words[0].c_str());
        }
    }

    rep.linesRead = lineNumber;

    PlaceAutomaticNodes(g, autoNodes, geo);

    // resolve links once the hash table has every id
    position = SkipUtf8Bom(input);
    int edgeLineNumber = 0;

    while (ReadNextLine(input, position, line)) {
        edgeLineNumber++;
        CleanLine(line);

        int wordCount = SplitWords(line, words, kMaxTokens);
        if (wordCount == 0) continue;

        if (wordCount > kMaxTokens) continue;

        if (!SameWord(words[0], "EDGE")) continue;

        ParseEdgeLine(words, wordCount, edgeLineNumber, defaultUndirected, g, rep);
    }

    DynArrayFree(autoNodes);

    if (g.nodes.size == 0) {
        rep.ok = false;
        rep.error = "no valid NODE lines found";
        rep.loadMs = (NowNs() - startTime) / 1e6;
        return false;
    }

    g.name = name;
    if (geo)
        GraphUseGeoScene(g);
    else
        GraphFitScene(g);

    rep.geoCoords = geo;
    rep.ok = true;
    rep.loadMs = (NowNs() - startTime) / 1e6;
    return true;
}
