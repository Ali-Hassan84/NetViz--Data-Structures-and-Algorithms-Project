#include "dataset.h"
#include <cstdio>
#include <cstdlib>

int LoadReportWarningCount(const LoadReport& r) {
    return r.duplicateNodes + r.malformedLines + r.missingEndpoints + r.selfLoops + r.redundantEdges +
           r.badWeights;
}

void LoadReportFree(LoadReport& r) {
    DynArrayFree(r.messages);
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

    std::fprintf(file, "# network export\n");

    if (!g.name.empty()) {
        std::fprintf(file, "NAME %s\n", g.name.c_str());
    }

    std::fprintf(file, "COORDS CARTESIAN\nDEFAULT_LINK UNDIRECTED\n\n");

    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* node = g.nodes.data[i];
        std::fprintf(file, "%s %s %.6g %.6g %.6g\n", node->router ? "ROUTER" : "NODE", node->id.c_str(),
                     node->pos.x, node->pos.y, node->pos.z);
    }

    std::fprintf(file, "\n");

    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* node = g.nodes.data[i];

        for (int j = 0; j < node->out.size; ++j) {
            const Edge& edge = node->out.data[j];

            if (edge.undirectedLink && node->index > edge.to->index) continue;
            std::fprintf(file, "EDGE %s %s %.17g %d%s\n", node->id.c_str(), edge.to->id.c_str(), edge.weight,
                         edge.capacityMbps, edge.undirectedLink ? "" : " DIRECTED");
        }
    }

    bool ok = (std::fflush(file) == 0);
    std::fclose(file);
    return ok;
}
