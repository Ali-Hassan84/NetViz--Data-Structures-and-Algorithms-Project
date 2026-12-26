#include "check.h"
#include "suites.h"

int main() {
    TestNetworkOracles();
    TestResidualAndCapacity();
    TestSearchIndex();
    TestDisjointSet();
    TestTopology();
    TestScenarios();
    TestDeepDFS();
    TestHashBasics();
    TestHashResize();
    TestHashWeak();
    TestHashDifferential();
    TestGraphEdits();
    TestAlgorithms();
    TestDijkstraRandomAgainstBellmanFord();
    TestParserHappyPath();
    TestParserEdgeCases();
    TestParserDegenerate();
    TestRoundTrip();
    TestPicking();
    TestScale();
    std::printf("\n%d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
