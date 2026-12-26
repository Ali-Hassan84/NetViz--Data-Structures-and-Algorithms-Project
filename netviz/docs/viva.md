# NetViz viva practice

Use the [code map](code_map.md) to jump to a topic. Start with the [hospital network](../data/hospital.txt). Try answering each question aloud, then check the code in the linked file.

## [Yen](../src/algorithms/routing/yen.cpp) and [Dijkstra](../src/algorithms/routing/dijkstra.cpp)

**1. Why would deleting every link of the first shortest path give the wrong second path?**

That would require the next path to be edge disjoint. Yen allows overlap. The first two London to Singapore routes cost 188 and 202 ms and both start with London, Warsaw, Istanbul. The second detours through Cairo. Deleting the first route's links would discard this valid answer.

**2. Why does `SearchPath` need both `blocked` and `blockedExit`?**

For a chosen branch point, `blocked` excludes all earlier vertices on the retained prefix. Reentering one would form a loop. `blockedExit` excludes next hops already used by accepted paths with this exact prefix. It applies only when leaving the branch point, since reaching that same neighbour later through a different vertex can be valid.

**3. Why keep `pending` between rounds? Can `Offer` safely throw candidates away?**

Suppose two deviations from route one cost 12 and 15 ms. After accepting 12, the best new deviation costs 19. The next answer is still 15. If only two more answers are needed, retaining the two cheapest distinct pending routes suffices. Any discarded candidate already has two alternatives at least as good. Ties can change which equal cost routes appear.

## [Edmonds Karp](../src/algorithms/flow/edmonds_karp.cpp), [minimum cut](../src/algorithms/flow/minimum_cut.cpp) and [widest path](../src/algorithms/routing/widest_path.cpp)

**4. Trace a case where a reverse residual arc changes the answer.**

In [`TestResidualAndCapacity`](../tests/flow.cpp) every forward link in this example carries one unit. First send one unit along A → B → D → F. The next BFS can use A → C → D → B → E → F. The D → B step cancels the earlier B → D flow. The final paths are A → B → E → F and A → C → D → F. The total is two and B → D carries zero.

**5. Why does `Step` store a slot as well as a parent vertex?**

A real D → B arc can coexist with the reverse residual arc for B → D. Both have the same endpoints, but one sends new traffic and the other cancels old traffic. The slot identifies the exact entry, and its `reverse` field identifies the paired entry to update.

**6. How can the last unsuccessful BFS prove the maximum flow is optimal?**

Let S be the vertices still reachable from the source using positive residual capacity. The sink lies outside S. Every original arc leaving S must be saturated, or BFS could cross it. Any positive flow entering S would create a reverse residual arc leaving S, so entering flow is zero. Net flow therefore equals the capacity of this cut. No feasible flow can exceed that capacity.

**7. Why does the hospital show 55 Mbps on the widest path and 80 Mbps as maximum flow?**

The best single route can use North → Gateway at 55 Mbps. Another 25 Mbps can go through North → South → Gateway. These two exits from North also form a cut of capacity 80 Mbps. `WidestPath` uses the update `max(oldWidth, min(width[u], capacity))`. The heap stores negative widths so its smallest key represents the largest width.

**8. Why is `total` a `long long` when each capacity is an `int`?**

Two independent routes carrying 2,147,483,647 Mbps each give 4,294,967,294 Mbps in total. Each residual pair splits one original capacity, so each entry still fits in an integer. The sum over multiple routes can overflow a signed 32 bit integer.

## [Kosaraju](../src/algorithms/connectivity/kosaraju.cpp) and [Tarjan](../src/algorithms/connectivity/tarjan.cpp)

**9. What breaks if you record discovery order instead of finishing order in Kosaraju?**

Start at A with just A → B. Discovery order is A, B. Processing it backwards on the transpose starts at B, reaches A and incorrectly merges them. Finishing order is B, A. Processing that backwards starts at A, which cannot reach B on the transpose. The two vertices remain separate. The `next` array lets the iterative DFS resume a vertex after its children finish.

**10. Why can a minimum cut contain two links even though neither is a Tarjan bridge?**

In the hospital, North, South and Gateway form a triangle. Removing either exit from North leaves another route around the triangle. Removing both blocks delivery from ICU to Archive. Tarjan examines individual failures in the weak graph. The minimum cut minimizes total capacity separating a particular ordered pair.

## [Trie](../src/data_structures/trie.cpp) and [Bloom filter](../src/data_structures/bloom_filter.cpp)

**11. If the Bloom filter rejects `lab`, why can the trie still suggest `Lab` and `LAB`?**

The filter hashes the exact bytes. The trie folds case and stores multiple original IDs at one terminal through `sameName`. An exact negative says nothing about prefix matches. For a possible exact match, `IndexedFind` still asks the hash table, which checks the original ID.

**12. Why rebuild the index when one node goes offline? Is the Bloom filter always faster?**

Clearing one ID's bits can erase evidence for another ID. Also, `GraphRemoveNode` moves the final node into the vacant slot, so old trie indices can point to the wrong node. Rebuilding fixes both issues. A Bloom check adds hashing and bit probes on successful lookups. With a small table in memory, its main benefit here is demonstrating a cheap rejection step for missing IDs. A speed claim would require measurements.

## [How to defend the tests](../tests/exhaustive.cpp)

**13. If maximum flow and cut capacity agree, could the implementation still be wrong?**

Yes. Both results come from the same residual graph. A shared bug could corrupt both. `TestNetworkOracles` enumerates every valid source side of a cut on 80 small directed graphs and sums capacities directly from the original graph. It also checks flow conservation and per arc bounds, enumerates simple routes for Yen and widest path, and compares strong groups with mutual reachability.
