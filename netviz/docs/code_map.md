# Where to find the code

For a first read, open [node.h](../src/data_structures/node.h) to see one vertex and its incoming and outgoing links. Then read [graph.h](../src/data_structures/graph.h) to see how the network stores vertices by index and ID. With that background you can go straight to any algorithm below.

## Algorithms

Each row links to the implementation and an example or test that calls it. The small headers in each folder describe the inputs and results.

| Algorithm | What to look for | Test |
| --- | --- | --- |
| [BFS](../src/algorithms/routing/bfs.cpp) | `BfsKHop` stops at a radius. `FewestHops` records parents to recover a route. | [Hop counts](../tests/routing.cpp) |
| [Dijkstra](../src/algorithms/routing/dijkstra.cpp) | `SearchPath` settles vertices from a heap and relaxes outgoing edges. | [Bellman Ford comparison](../tests/routing.cpp) |
| [A*](../src/algorithms/routing/a_star.cpp) | `RouteScale` builds a distance estimate. A* passes it to the same heap loop as Dijkstra. | [Route costs](../tests/routing.cpp) |
| [Yen](../src/algorithms/routing/yen.cpp) | `CommonPrefix` identifies shared starts. `Offer` keeps distinct candidates in cost order. | [Enumerated routes](../tests/exhaustive.cpp) |
| [Widest path](../src/algorithms/routing/widest_path.cpp) | The heap prioritizes the largest bottleneck capacity. | [Single route capacity](../tests/exhaustive.cpp) |
| [Kruskal](../src/algorithms/spanning_trees/kruskal.cpp) | A heap orders links. Disjoint sets reject cycles. | [Forest totals](../tests/spanning_trees_and_cuts.cpp) |
| [Prim](../src/algorithms/spanning_trees/prim.cpp) | Each vertex remembers its cheapest crossing edge. Growth restarts on each island. | [Starting vertices](../tests/spanning_trees_and_cuts.cpp) |
| [Weak components](../src/algorithms/connectivity/weak_components.cpp) | BFS follows both incoming and outgoing links. | [Disconnected graphs](../tests/routing.cpp) |
| [Tarjan](../src/algorithms/connectivity/tarjan.cpp) | Compare the low value with the parent's discovery time for bridges and articulation points. | [Critical links](../tests/spanning_trees_and_cuts.cpp) |
| [Kosaraju](../src/algorithms/connectivity/kosaraju.cpp) | The first DFS records finishing order. The second follows incoming arcs. | [Deep DFS](../tests/deep_dfs.cpp) |
| [Edmonds Karp](../src/algorithms/flow/edmonds_karp.cpp) | BFS records a parent and a residual arc slot so an augmentation can undo earlier flow. | [Reverse arcs](../tests/flow.cpp) |
| [Minimum cut](../src/algorithms/flow/minimum_cut.cpp) | `FindMinimumCut` takes the reachable set from the last BFS and sums outgoing cut capacities. | [All source partitions](../tests/exhaustive.cpp) |

## Data structures

| Implementation | Where it is used |
| --- | --- |
| [Graph](../src/data_structures/graph.cpp) and [node](../src/data_structures/node.h) | Edge updates, incoming and outgoing adjacency lists, removal by swapping the last vertex into a gap |
| [Dynamic array](../src/data_structures/dynamic_array.h) | Adjacency lists, graph indices, heap storage and result lists |
| [Queue](../src/data_structures/queue.h) | BFS, weak components and Edmonds Karp |
| [Min heap](../src/data_structures/min_heap.h) | Weighted routes and spanning forests |
| [Disjoint set](../src/data_structures/disjoint_set.h) | Kruskal's path halving and union by rank |
| [Hash table](../src/data_structures/hash_table.cpp) and [FNV1a](../src/data_structures/fnv1a.cpp) | ID lookup with separate chaining and resizing |
| [Trie](../src/data_structures/trie.cpp) | Prefix suggestions using child and sibling indices |
| [Bloom filter](../src/data_structures/bloom_filter.cpp) | Seven bit probes for exact IDs, followed by verification in the [search index](../src/data_structures/search_index.cpp) |

## Trace one feature

Press **F4**, then **E**, then click **Simulate cut**. Follow the hospital example in this order.

1. [keyboard.cpp](../src/raylib/input/keyboard.cpp) translates **E** into `Mode::Flow`.
2. [analysis.cpp](../src/app/analysis.cpp) calls Edmonds Karp and widest path for the selected endpoints.
3. [edmonds_karp.cpp](../src/algorithms/flow/edmonds_karp.cpp) finds 80 Mbps. [minimum_cut.cpp](../src/algorithms/flow/minimum_cut.cpp) identifies two links leaving North.
4. [flow_panel.cpp](../src/raylib/ui/flow_panel.cpp) shows the numbers. [links.cpp](../src/raylib/scene/links.cpp) draws the cut in red.
5. [outages.cpp](../src/app/outages.cpp) removes those links. [app_state.cpp](../src/app/app_state.cpp) refreshes the graph and the active result. Flow falls to zero.
6. [scenarios.cpp in tests](../tests/scenarios.cpp) runs the same sequence without a window and checks that restoring the dataset brings back 80 Mbps.

## App, graphics and data

| Task | Start here |
| --- | --- |
| Follow one frame | [Main loop](../src/main.cpp), [input](../src/raylib/input/input.cpp), [scene](../src/raylib/scene/renderer.cpp), [interface](../src/raylib/ui/ui.cpp) |
| Load a network | [Scenarios](../src/app/scenarios.cpp), [file I/O](../src/datasets/file_io.cpp), [parser](../src/datasets/parser.cpp), [node and edge records](../src/datasets/records.cpp) |
| Pick endpoints | [Mouse](../src/raylib/input/mouse.cpp), [search box](../src/raylib/input/search.cpp), [selection](../src/app/selection.cpp) |
| Change the 3D view | [Models](../src/raylib/scene/models.cpp), [globe](../src/raylib/scene/globe.cpp), [labels](../src/raylib/scene/labels.cpp), [camera](../src/geometry/orbit_camera.cpp) |
| Change the panels | [Left controls](../src/raylib/ui/controls.cpp), [right inspector](../src/raylib/ui/inspector.cpp), [shared widgets](../src/raylib/ui/widgets.cpp) |
| Find visual assets | [3D models](../assets/3dmodels), [textures](../assets/textures), [shaders](../assets/shaders), [fonts](../assets/fonts) |
| Run without a window | [Terminal report](../tools/report.cpp), [benchmark](../tools/benchmark.cpp), [dataset generator](../tools/gen_dataset.cpp), [test runner](../tests/main.cpp) |

The [Makefile](../Makefile) builds only the graphical app with Raylib. Run `make demo` for the three network reports or `make test` for the checks. See the [project guide](../README.md) for controls and the [viva questions](viva.md) for practice.
