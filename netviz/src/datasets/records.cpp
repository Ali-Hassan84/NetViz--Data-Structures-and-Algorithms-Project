#include "parsing.h"
#include "geometry/layout.h"
#include <cmath>
#include <climits>

namespace dataset {
const size_t kMaxIdLen = 128;
const float kGeoRadius = 100.0f;

void ParseNodeLine(const std::string words[], int wordCount, int lineNumber, bool geo, Graph& g,
                   LoadReport& rep, DynArray<Node*>& autoNodes) {
    int placedWordCount = geo ? 4 : 5;

    if (wordCount != 2 && wordCount != placedWordCount) {
        rep.malformedLines++;
        AddMessage(rep, lineNumber, geo ? "NODE needs id lat lon" : "NODE needs id x y z");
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
        bool numbersOk =
            ParseNumber(words[2], &a) && ParseNumber(words[3], &b) && (geo || ParseNumber(words[4], &c));

        if (numbersOk && geo && (a < -90.0 || a > 90.0 || b < -180.0 || b > 180.0)) {
            numbersOk = false;
        }

        if (!numbersOk) {
            rep.malformedLines++;
            AddMessage(rep, lineNumber,
                       geo ? "latitude or longitude out of range" : "coordinates are not numbers");
            return;
        }

        if (geo) {
            position = GeoToCartesian(a, b, kGeoRadius);
        } else {
            position = V3(static_cast<float>(a), static_cast<float>(b), static_cast<float>(c));
        }
    }

    Node* node = GraphAddNode(g, words[1], position);

    if (node == nullptr) {
        rep.duplicateNodes++;
        AddMessage(rep, lineNumber, "duplicate node '%s' ignored (first one kept)", words[1].c_str());
        return;
    }

    node->router = SameWord(words[0], "ROUTER");
    rep.nodesLoaded++;

    if (!hasCoordinates) {
        // mark missing positions until we know the bounds of the other nodes
        node->component = -2;
        DynArrayPush(autoNodes, node);
        rep.autoPlaced++;
    }
}

void ParseEdgeLine(const std::string words[], int wordCount, int lineNumber, bool defaultUndirected, Graph& g,
                   LoadReport& rep) {
    bool undirected = defaultUndirected;
    int fields = wordCount;
    if (fields >= 5 &&
        (SameWord(words[fields - 1], "DIRECTED") || SameWord(words[fields - 1], "UNDIRECTED"))) {
        undirected = SameWord(words[fields - 1], "UNDIRECTED");
        --fields;
    }
    if (fields < 4 || fields > 5) {
        rep.malformedLines++;
        AddMessage(rep, lineNumber, "EDGE needs source target latency [Mbps] [direction]");
        return;
    }
    double capacity = defaultCapacityMbps;
    if (fields == 5 && (!ParseNumber(words[4], &capacity) || capacity < 0 || capacity > INT_MAX ||
                        std::floor(capacity) != capacity)) {
        ++rep.malformedLines;
        AddMessage(rep, lineNumber, "capacity must be a nonnegative whole number of Mbps");
        return;
    }

    double weight = 0.0;
    if (!ParseNumber(words[3], &weight)) {
        rep.malformedLines++;
        AddMessage(rep, lineNumber, "weight '%s' is not a number", words[3].c_str());
        return;
    }

    EdgeStatus status = GraphAddEdge(g, words[1], words[2], weight, undirected, int(capacity));

    switch (status) {
    case EDGE_ADDED:
        rep.edgesLoaded++;
        break;
    case EDGE_MERGED:
        rep.redundantEdges++;
        AddMessage(rep, lineNumber, "merged edge from %s using the lowest latency and highest capacity",
                   words[1].c_str());
        break;
    case EDGE_SELF_LOOP:
        rep.selfLoops++;
        AddMessage(rep, lineNumber, "self loop on '%s' ignored", words[1].c_str());
        break;
    case EDGE_MISSING_SOURCE:
        rep.missingEndpoints++;
        AddMessage(rep, lineNumber, "unknown source node '%s'", words[1].c_str());
        break;
    case EDGE_MISSING_TARGET:
        rep.missingEndpoints++;
        AddMessage(rep, lineNumber, "unknown target node '%s'", words[2].c_str());
        break;
    case EDGE_BAD_CAPACITY:
        ++rep.malformedLines;
        AddMessage(rep, lineNumber, "invalid capacity");
        break;
    case EDGE_BAD_WEIGHT:
        rep.badWeights++;
        AddMessage(rep, lineNumber, "weight must be a finite number >= 0");
        break;
    }
}
}
