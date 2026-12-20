#include "dataset_loader.h"
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "timer.h"

namespace {

const int    kMaxTokens = 8;       // most words accepted on one line
const size_t kMaxIdLen  = 128;
const float  kGeoRadius = 100.0f;

// -----------------------------------------------------------------------------
// Text helpers
// -----------------------------------------------------------------------------

void AddMessage(LoadReport& rep, int line, const char* format,
                const char* first = "", const char* second = "") {
    if (rep.messages.size >= kMaxStoredMessages) return;

    LoadMessage message;
    message.line = line;
    std::snprintf(message.text, sizeof(message.text), format, first, second);
    DynArrayPush(rep.messages, message);
}

// Case-insensitive comparison, e.g. "Node" == "NODE".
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

// Parse text such as "12.5" or "-3". Returns false if the whole word is not a
// finite number. In particular, this rejects "abc", "12abc", "nan" and "inf".
bool ParseNumber(const std::string& text, double* result) {
    const char* start = text.c_str();
    char* end = nullptr;
    double value = std::strtod(start, &end);

    if (end == start || *end != '\0') return false;
    if (!std::isfinite(value)) return false;

    *result = value;
    return true;
}

// Split a line on spaces and tabs. Words are returned in fixed std::string
// slots so the caller does not need to manage character pointers.
// Returns the number of words, or kMaxTokens + 1 if the line has too many.
int SplitWords(const std::string& line, std::string words[], int maxWords) {
    int count = 0;
    size_t position = 0;

    while (position < line.size()) {
        // Skip spaces and tabs before the next word.
        while (position < line.size() &&
               (line[position] == ' ' || line[position] == '\t')) {
            position++;
        }
        if (position >= line.size()) break;

        if (count == maxWords) return maxWords + 1;

        // Copy characters until the next space, tab, or end of line.
        size_t start = position;
        while (position < line.size() &&
               line[position] != ' ' && line[position] != '\t') {
            position++;
        }
        words[count] = line.substr(start, position - start);
        count++;
    }

    return count;
}

// Read the next line from text, starting at "position".
// Unlike getline, this does not create an extra empty line after a final '\n'.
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

// Remove a "# comment" and trailing spaces/tabs/Windows '\r' characters.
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
    if (text.size() >= 3 &&
        static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        return 3;
    }
    return 0;
}

// -----------------------------------------------------------------------------
// Coordinate helpers
// -----------------------------------------------------------------------------

// Convert latitude/longitude in degrees to a point on a sphere.
// Y is up. Longitude 0, latitude 0 sits on +Z, and east (+longitude) is +X.
Vec3 GeoToCartesian(double latitudeDeg, double longitudeDeg, float radius) {
    const double degreesToRadians = 3.14159265358979323846 / 180.0;
    double latitude = latitudeDeg * degreesToRadians;
    double longitude = longitudeDeg * degreesToRadians;

    return V3(static_cast<float>(radius * std::cos(latitude) * std::sin(longitude)),
              static_cast<float>(radius * std::sin(latitude)),
              static_cast<float>(radius * std::cos(latitude) * std::cos(longitude)));
}

// Spread m points evenly over a sphere using the golden-angle spiral.
// This gives deterministic automatic positions for NODE lines without x/y/z.
Vec3 FibonacciSpherePoint(int i, int m, Vec3 center, float radius) {
    double y = 1.0 - 2.0 * (i + 0.5) / m;
    double ringRadius = std::sqrt(1.0 - y * y);
    double angle = i * 2.39996322972865332;

    return V3(center.x + radius * static_cast<float>(std::cos(angle) * ringRadius),
              center.y + radius * static_cast<float>(y),
              center.z + radius * static_cast<float>(std::sin(angle) * ringRadius));
}

// -----------------------------------------------------------------------------
// Line parsers
// -----------------------------------------------------------------------------

// Parse a NODE line and add the node to the graph.
void ParseNodeLine(const std::string words[], int wordCount, int lineNumber,
                   bool geo, Graph& g, LoadReport& rep, DynArray<Node*>& autoNodes) {
    // NODE id                 -> 2 words
    // NODE id x y z          -> 5 words, or 4 words for GEO: NODE id lat lon
    int placedWordCount = geo ? 4 : 5;

    if (wordCount != 2 && wordCount != placedWordCount) {
        rep.malformedLines++;
        AddMessage(rep, lineNumber,
                   geo ? "NODE needs: id lat lon" : "NODE needs: id x y z");
        return;
    }

    if (words[1].size() > kMaxIdLen) {
        rep.malformedLines++;
        AddMessage(rep, lineNumber, "node id longer than 128 characters");
        return;
    }

    Vec3 position;
    bool hasCoordinates = (wordCount == placedWordCount);

    if (hasCoordinates) {
        double a = 0.0, b = 0.0, c = 0.0;
        bool numbersOk = ParseNumber(words[2], &a) && ParseNumber(words[3], &b) &&
                         (geo || ParseNumber(words[4], &c));

        if (numbersOk && geo &&
            (a < -90.0 || a > 90.0 || b < -180.0 || b > 180.0)) {
            numbersOk = false;
        }

        if (!numbersOk) {
            rep.malformedLines++;
            AddMessage(rep, lineNumber,
                       geo ? "bad coordinates (lat -90..90, lon -180..180)"
                           : "coordinates are not numbers");
            return;
        }

        if (geo) {
            position = GeoToCartesian(a, b, kGeoRadius);
        } else {
            position = V3(static_cast<float>(a), static_cast<float>(b),
                          static_cast<float>(c));
        }
    }

    Node* node = GraphAddNode(g, words[1], position);

    if (node == nullptr) {
        rep.duplicateNodes++;
        AddMessage(rep, lineNumber, "duplicate node '%s' ignored (first one kept)",
                   words[1].c_str());
        return;
    }

    rep.nodesLoaded++;

    if (!hasCoordinates) {
        // Remember this node so it can be placed after all NODE lines are read.
        // -2 is a temporary marker; it is changed back to -1 during placement.
        node->component = -2;
        DynArrayPush(autoNodes, node);
        rep.autoPlaced++;
    }
}

// Parse an EDGE line. At this point every node has already been added.
void ParseEdgeLine(const std::string words[], int wordCount, int lineNumber,
                   bool defaultUndirected, Graph& g, LoadReport& rep) {
    if (wordCount != 4 && wordCount != 5) {
        rep.malformedLines++;
        AddMessage(rep, lineNumber,
                   "EDGE needs: source target weight [DIRECTED|UNDIRECTED]");
        return;
    }

    bool undirected = defaultUndirected;

    if (wordCount == 5) {
        if (SameWord(words[4], "DIRECTED")) {
            undirected = false;
        } else if (SameWord(words[4], "UNDIRECTED")) {
            undirected = true;
        } else {
            rep.malformedLines++;
            AddMessage(rep, lineNumber,
                       "last EDGE field must be DIRECTED or UNDIRECTED");
            return;
        }
    }

    double weight = 0.0;
    if (!ParseNumber(words[3], &weight)) {
        rep.malformedLines++;
        AddMessage(rep, lineNumber, "weight '%s' is not a number",
                   words[3].c_str());
        return;
    }

    EdgeStatus status = GraphAddEdge(g, words[1], words[2], weight, undirected);

    switch (status) {
        case EDGE_ADDED:
            rep.edgesLoaded++;
            break;
        case EDGE_MERGED:
            rep.redundantEdges++;
            AddMessage(rep, lineNumber,
                       "redundant edge %s: kept the smaller weight",
                       words[1].c_str());
            break;
        case EDGE_SELF_LOOP:
            rep.selfLoops++;
            AddMessage(rep, lineNumber, "self-loop on '%s' ignored",
                       words[1].c_str());
            break;
        case EDGE_MISSING_SOURCE:
            rep.missingEndpoints++;
            AddMessage(rep, lineNumber, "unknown source node '%s'",
                       words[1].c_str());
            break;
        case EDGE_MISSING_TARGET:
            rep.missingEndpoints++;
            AddMessage(rep, lineNumber, "unknown target node '%s'",
                       words[2].c_str());
            break;
        case EDGE_BAD_WEIGHT:
            rep.badWeights++;
            AddMessage(rep, lineNumber, "weight must be a finite number >= 0");
            break;
    }
}

// Give positions to nodes that had no coordinates. Explicit Cartesian nodes
// define the centre and radius if there are at least two of them; otherwise
// the automatic nodes use the origin and radius 100.
void PlaceAutomaticNodes(Graph& g, DynArray<Node*>& autoNodes, bool geo) {
    if (autoNodes.size == 0) return;

    Vec3 center = V3(0, 0, 0);
    float radius = 100.0f;

    int explicitCount = g.nodes.size - autoNodes.size;

    if (!geo && explicitCount >= 2) {
        // Find the centre (average position) of the explicitly placed nodes.
        for (int i = 0; i < g.nodes.size; ++i) {
            if (g.nodes.data[i]->component != -2) {
                center = V3Add(center, g.nodes.data[i]->pos);
            }
        }
        center = V3Scale(center, 1.0f / explicitCount);

        // Use the farthest explicit node as the radius.
        float maxDistance = 0.0f;
        for (int i = 0; i < g.nodes.size; ++i) {
            if (g.nodes.data[i]->component != -2) {
                maxDistance = std::fmax(maxDistance,
                                        V3Dist(g.nodes.data[i]->pos, center));
            }
        }
        if (maxDistance > 0.0f) radius = maxDistance;
    }

    for (int i = 0; i < autoNodes.size; ++i) {
        autoNodes.data[i]->pos = FibonacciSpherePoint(i, autoNodes.size, center, radius);
        autoNodes.data[i]->component = -1;       // remove the temporary marker
    }
}

}  // namespace

// -----------------------------------------------------------------------------
// Public API
// -----------------------------------------------------------------------------

int LoadReportWarningCount(const LoadReport& r) {
    return r.duplicateNodes + r.malformedLines + r.missingEndpoints + r.selfLoops +
           r.redundantEdges + r.badWeights;
}

void LoadReportFree(LoadReport& r) {
    DynArrayFree(r.messages);
}

bool ParseDatasetText(const char* text, size_t length, Graph& g, LoadReport& rep) {
    double startTime = NowNs();

    // Keep the path the caller put in the report; clear everything else.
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

    // -------------------------------------------------------------------------
    // Pass 1: settings and NODE lines.
    //
    // EDGE lines are ignored here because an edge may be listed before the
    // nodes it connects. Edges are handled in pass 2, when every node exists.
    // -------------------------------------------------------------------------
    size_t position = SkipUtf8Bom(input);
    int lineNumber = 0;

    while (ReadNextLine(input, position, line)) {
        lineNumber++;
        CleanLine(line);

        int wordCount = SplitWords(line, words, kMaxTokens);
        if (wordCount == 0) continue;                       // blank line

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
                AddMessage(rep, lineNumber,
                           "DEFAULT_LINK needs DIRECTED or UNDIRECTED");
            }
        } else if (SameWord(words[0], "NODE")) {
            sawNode = true;
            ParseNodeLine(words, wordCount, lineNumber, geo, g, rep, autoNodes);
        } else if (SameWord(words[0], "EDGE")) {
            // Handled in pass 2.
        } else {
            rep.malformedLines++;
            AddMessage(rep, lineNumber, "unknown keyword '%s'",
                       words[0].c_str());
        }
    }

    rep.linesRead = lineNumber;

    // Nodes without coordinates are positioned only after all NODE lines are
    // known, so their layout can use the coordinates of the other nodes.
    PlaceAutomaticNodes(g, autoNodes, geo);

    // -------------------------------------------------------------------------
    // Pass 2: EDGE lines.
    // -------------------------------------------------------------------------
    position = SkipUtf8Bom(input);
    int edgeLineNumber = 0;

    while (ReadNextLine(input, position, line)) {
        edgeLineNumber++;
        CleanLine(line);

        int wordCount = SplitWords(line, words, kMaxTokens);
        if (wordCount == 0) continue;

        // A line with too many words was already reported in pass 1.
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
    if (geo) GraphUseGeoScene(g);
    else     GraphFitScene(g);

    rep.geoCoords = geo;
    rep.ok = true;
    rep.loadMs = (NowNs() - startTime) / 1e6;
    return true;
}

bool LoadDatasetFile(const char* path, Graph& g, LoadReport& rep) {
    LoadReportFree(rep);
    rep = LoadReport();
    rep.path = (path != nullptr) ? path : "";

    FILE* file = (path != nullptr) ? std::fopen(path, "rb") : nullptr;
    if (file == nullptr) {
        rep.error = std::string("cannot open file: ") + (path ? path : "(null)");
        return false;
    }

    // Read the whole file into memory so the parser can work on one buffer.
    std::fseek(file, 0, SEEK_END);
    long fileSize = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);

    if (fileSize < 0) {
        std::fclose(file);
        rep.error = "cannot read file size";
        return false;
    }

    char* data = static_cast<char*>(std::malloc(static_cast<size_t>(fileSize) + 1));
    size_t bytesRead = 0;
    if (data != nullptr) {
        bytesRead = std::fread(data, 1, static_cast<size_t>(fileSize), file);
    }
    std::fclose(file);

    if (data == nullptr) {
        rep.error = "out of memory";
        return false;
    }

    bool ok = ParseDatasetText(data, bytesRead, g, rep);
    std::free(data);
    return ok;
}

bool WriteDatasetFile(const Graph& g, const char* path) {
    FILE* file = std::fopen(path, "wb");
    if (file == nullptr) return false;

    std::fprintf(file, "# NetViz 3D dataset (written by WriteDatasetFile)\n");

    if (!g.name.empty()) {
        std::fprintf(file, "NAME %s\n", g.name.c_str());
    }

    std::fprintf(file, "COORDS CARTESIAN\nDEFAULT_LINK UNDIRECTED\n\n");

    // One NODE line for every node.
    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* node = g.nodes.data[i];
        std::fprintf(file, "NODE %s %.6g %.6g %.6g\n",
                     node->id.c_str(), node->pos.x, node->pos.y, node->pos.z);
    }

    std::fprintf(file, "\n");

    // Write each connection once. An undirected link is stored as two arcs;
    // only the arc from the lower-index node writes the line.
    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* node = g.nodes.data[i];

        for (int j = 0; j < node->out.size; ++j) {
            const Edge& edge = node->out.data[j];

            if (edge.undirectedLink) {
                if (node->index < edge.to->index) {
                    std::fprintf(file, "EDGE %s %s %.6g\n",
                                 node->id.c_str(), edge.to->id.c_str(), edge.weight);
                }
            } else {
                std::fprintf(file, "EDGE %s %s %.6g DIRECTED\n",
                             node->id.c_str(), edge.to->id.c_str(), edge.weight);
            }
        }
    }

    bool ok = (std::fflush(file) == 0);
    std::fclose(file);
    return ok;
}
