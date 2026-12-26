#pragma once
#include <cstddef>
#include <string>
#include "data_structures/dynamic_array.h"
#include "data_structures/graph.h"

struct LoadMessage {
    int line;
    char text[120];
};

struct LoadReport {
    bool ok = false;
    std::string error;
    std::string path;
    int linesRead = 0;
    int nodesLoaded = 0;
    int edgesLoaded = 0;
    int duplicateNodes = 0;
    int malformedLines = 0;
    int missingEndpoints = 0;
    int selfLoops = 0;
    int redundantEdges = 0;
    int badWeights = 0;
    int autoPlaced = 0;
    bool geoCoords = false;
    double loadMs = 0.0;
    DynArray<LoadMessage> messages;
};

const int kMaxStoredMessages = 200;

int LoadReportWarningCount(const LoadReport& r);
void LoadReportFree(LoadReport& r);

bool LoadDatasetFile(const char* path, Graph& g, LoadReport& report);
bool ParseDatasetText(const char* text, size_t length, Graph& g, LoadReport& report);

bool WriteDatasetFile(const Graph& g, const char* path);
