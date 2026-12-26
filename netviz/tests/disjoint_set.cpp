#include "check.h"
#include "suites.h"
#include "data_structures/disjoint_set.h"

void TestDisjointSet() {
    SECTION("disjoint set joins and cycle detection");
    DisjointSet sets[] = {{0}, {1}, {2}, {3}};
    CHECK(UnionSets(sets, 0, 1));
    CHECK(UnionSets(sets, 2, 3));
    CHECK(FindRoot(sets, 0) != FindRoot(sets, 3));
    CHECK(UnionSets(sets, 1, 2));
    CHECK(FindRoot(sets, 0) == FindRoot(sets, 3));
    CHECK(!UnionSets(sets, 0, 3));
}
