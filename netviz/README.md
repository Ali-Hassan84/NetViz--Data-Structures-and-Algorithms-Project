# NetViz Network Lab

Compare routes, measure bandwidth, plan a backbone and test outages on a weighted network. The three scenarios use illustrative latencies in milliseconds and capacities in Mbps. An outage only changes the graph in memory. Press **R** to reload the original network.

![London to Singapore on the global backbone](docs/backbone.png)

[Find an algorithm or data structure](docs/code_map.md) · [Practice 13 viva questions](docs/viva.md)

## Run it

From the project folder, use a C++17 compiler and Make. The graphical app also needs raylib with OpenGL 3.3 and GLB support. The terminal reports and tests work without a display or raylib.

```sh
make run
```

On macOS you can also open **Run NetViz.command**. The Makefile looks for Homebrew's raylib in `/opt/homebrew` or `/usr/local`. On Windows use `mingw32-make run` from MSYS2 UCRT64 with raylib installed. Rebuild before using any old Windows executables. To use a custom installation, pass `RAYLIB_INC` and `RAYLIB_LIB` to Make.

Run `make demo` to build the terminal reporter and compare the three scenarios before and after an outage. Each report includes the top three loopless routes when available, the widest route, maximum flow, cut links and strong components. To try a different case, supply a file, source, destination and optional node to disable.

```sh
make demo
./netviz_report data/backbone.txt London Singapore Warsaw
./netviz_report data/campus.txt Library Clinic Core
./netviz_report data/hospital.txt Archive ICU
```

## Project layout

Start at [main.cpp](src/main.cpp) for the window loop or [graph.h](src/data_structures/graph.h) for the network representation. The [code map](docs/code_map.md) links each algorithm to its implementation and tests.

```text
src/
    algorithms/       routing, connectivity, flow and spanning trees
    data_structures/  graph, trie, Bloom filter, heap, queue and other containers
    app/              scenarios, selections, analysis and outages
    raylib/           input, scene drawing and interface panels
    geometry/         layout, camera and picking math
    datasets/         file parsing, writing and generation
    utilities/        timing and random numbers
assets/
    3dmodels/         router and server
    textures/         Earth map
    shaders/          devices and globe
    fonts/            interface typefaces and licences
data/                 example networks
tests/                checks grouped by topic
tools/                console reports, benchmarks and dataset generation
docs/                 code map, viva practice and screenshots
```

## Three experiments

### Global backbone

Open **Global backbone** and choose **Compare routes**. The selected path runs from London to Singapore. Click a method in the right panel to switch the highlighted path.

| Search | Latency | Hops | Nodes processed |
| --- | ---: | ---: | ---: |
| Dijkstra | 188 ms | 5 | 17 |
| A* | 188 ms | 5 | 9 |
| BFS | 236 ms | 1 | 2 |

Press **Y** to see [Yen's three fastest routes](docs/yen.png) at **188, 202 and 210 ms**. Click a rank or press **Space** to follow each path. Click the **K** button to cycle between one and five routes. All three pass through Warsaw, so one failure can take them all offline.

Press **E** to see a maximum flow of **260 Mbps**. Hold Alt or Option and click Warsaw. Flow drops to **150 Mbps**. Press **Y** again. The best remaining route passes through Lisbon and Cairo and takes **212 ms**. Press **R** to restore Warsaw. The displayed kilometres sum the great circle distances between consecutive cities.

For a search example, press **/** and type `Lon`. The Bloom filter can rule out an exact ID while the trie still suggests `London`. Finish typing `London` and press **Enter** to select it. Exact IDs are case sensitive. Prefix suggestions ignore case. If no prefix matches, the app looks for the text anywhere in an ID.

### Campus fibre

Open **Campus fibre** and press **J**. Core and East pulse in red because removing either disconnects the campus. Their shared link is the only bridge. Press **B** with Core and East selected to cut it. The component count rises from one to two. Press **R**, then **K** and **P** to compare the two construction orders. Both forests contain nine links with a total weight of 19 ms. Click a different seed in Prim to change where growth begins.

To compare a bridge with a minimum cut, select Library and Clinic, then press **E**. The single link from Core to East limits total flow to **80 Mbps**. The hospital example below has a cut with two links.

![Critical campus routers and their shared fibre](docs/campus.png)

### Hospital telemetry

Open **Hospital telemetry** and press **E** with ICU and Archive selected. The red cut links carry 25 Mbps from North to South and 55 Mbps from North to Gateway. Together they account for the full **80 Mbps** maximum flow. Arrows show the flow direction and the labels show used capacity over available capacity.

![Hospital flow and minimum cut](docs/flow.png)

Press **Space** to see the widest single route. It carries **55 Mbps**, so reaching 80 Mbps requires splitting traffic. Press **Space** again and click **Simulate cut**. The app takes every cut link offline and recomputes the flow, which falls to zero. Press **R** to restore the network.

Press **S** to see [Kosaraju's groups](docs/strong.png). The 11 devices form **five strong components** and **two weak components**. ICU can reach Archive in 8 ms, but Archive cannot reach ICU. The separate backup pair can communicate both ways.

## Controls

| Action | Input |
| --- | --- |
| Choose an example | F2, F3, F4, F6 (100K synthetic) or the left panel |
| Select source A and target B | Click A, then Shift + click B |
| Search node IDs | / or Ctrl + F, Tab to switch A and B, Enter to choose |
| Clear selection or close a panel | Esc |
| Compare routes and cycle methods | V and Space |
| Rank alternatives with Yen | Y, click K to change the count, Space to cycle |
| Show maximum flow and minimum cut | E, W for labels, Space for the widest path |
| Take all cut links offline | Click Simulate cut in the flow panel |
| Find strongly connected components | S |
| Replay Kruskal or Prim | K or P |
| Find critical hubs and bridges | J, then click a result to select it |
| Disable a node | X or Delete for A, Alt + click for any node |
| Cut the direct connection in both directions | B with A and B selected |
| Restore the dataset | R or F5 |
| Inspect neighbours and weights | N and W |
| Change BFS radius and direction | Up, Down, digits 1 to 9 and D |
| Toggle models, labels and component colours | M, T and C |
| Toggle Earth for geographic data | G |
| Orbit, pan and zoom | Drag, right drag and scroll |
| Focus A or reset view | F or Home |
| Inspect the load report, hash table, trie and Bloom filter | L |
| Help | H |

## Bring your own network

Drop a text file onto the app or run `./netviz data/sample_network.txt`. Use one record per line. A hash sign begins a comment. IDs are case sensitive and may contain up to 128 bytes without whitespace or a hash sign. Choose the coordinate system before the first node.

```text
NAME Branch office
COORDS CARTESIAN
DEFAULT_LINK UNDIRECTED
NODE Office 0 0 0
ROUTER Gateway 50 20 0
NODE Backup 100 0 0
EDGE Office Gateway 2 80
EDGE Gateway Backup 4 55
EDGE Office Backup 12 20 DIRECTED
```

Use `NODE` for a server and `ROUTER` for a router. Both accept Cartesian x, y, z coordinates or latitude and longitude in degrees under `COORDS GEO`. Omit coordinates for automatic placement. Edges can appear before nodes.

Use `EDGE source target latency [capacity] [direction]`. Latency is a finite, nonnegative number in ms. Capacity is a whole number from 0 to 2,147,483,647 Mbps. Older files that omit capacity get **100 Mbps** per arc. A zero capacity link still counts for latency and connectivity but carries no flow. Use `DIRECTED` or `UNDIRECTED` to override the file default. An undirected link has its own full capacity in each direction. Taking it offline removes both directions.

The loader skips missing endpoints, invalid costs or capacities and self loops. Duplicate arcs keep the lowest latency and highest capacity independently. Once a pair is undirected, subsequent merges apply those values to both directions.

## What the algorithms measure

* **Routing** follows outgoing arcs. BFS minimizes hop count. Dijkstra and A* minimize total latency. A* scales great circle or Cartesian distance by the lowest observed latency per unit distance. This makes the estimate consistent by the triangle inequality. A zero scale gives Dijkstra's ordering. The scale is recalculated after graph edits, outside the search timer.
* **Yen** starts with Dijkstra. At each possible branch it blocks earlier vertices in the prefix and the next steps already taken by routes sharing that prefix. It keeps the cheapest distinct candidates across rounds. A route never revisits a vertex, but two routes can share links. The app and terminal report flag a partial list if the estimated work for repeated searches exceeds their budget. The core `Yen` function accepts any positive K and defaults to an unlimited budget.
* **Edmonds Karp** finds paths with BFS in a residual network. Each augmentation sends the path's remaining bottleneck capacity. Reverse arcs let later searches cancel earlier choices. The final BFS marks the source side of a **minimum cut**. Summing the original capacities leaving this set gives the maximum flow. An original arc and its residual reverse each have their own slot even when the graph has links in both directions.
* **Widest path** maximizes the minimum capacity on one route. A heap prioritizes the biggest bottleneck seen so far. Extending a route takes the smaller of its current bottleneck and the next link's capacity.
* **Kosaraju** records finishing order with an explicit DFS stack, then follows incoming links in reverse finishing order. Each traversal of the reversed graph finds one group whose members can reach one another.
* **Kruskal** extracts links in weight order from the custom min heap. Disjoint sets use path halving and union by rank to reject cycles. **Prim** grows from the selected node using the cheapest crossing link and restarts on disconnected islands. Both use explicitly undirected links only. The sum of selected weights measures the cost of the backbone.
* **Tarjan DFS** tests weak connectivity. Opposite arcs between the same endpoints form one physical connection. The DFS stores a parent and next neighbour per vertex to avoid recursion. A child whose low value exceeds its parent's discovery time identifies a bridge. Equality also counts for a nonroot articulation point. A DFS root needs at least two children.
* **Trie and Bloom filter** support ID search. The trie stores shared prefixes using child and sibling indices. The Bloom filter probes seven bit positions per exact ID. One clear bit rules out that ID. A positive result still needs a hash table lookup because unrelated IDs can set the same bits. Rebuilding after an outage avoids clearing bits that other IDs need.
* **Storage** uses a custom chained hash table for IDs, a dense pointer array for indices and outgoing and incoming adjacency lists. Node removal swaps the last entry into the gap. The app rebuilds all results that depend on indices.
* **Scale** uses lightweight geometry above 60 nodes and a point cloud above 3,000 nodes or 30,000 arcs. Weight labels are limited to 200 arcs. Forests above 100 links appear immediately. Seeded graphs remain available for stress testing with `./netviz --synthetic 100000 42`.

| Algorithm | Time | Extra space |
| --- | --- | --- |
| BFS, weak components, Tarjan, Kosaraju | O(V + E) | O(V) |
| Dijkstra, A*, Prim, Kruskal, widest path | O(V + E log(E + 1)) | O(V + E) |
| Yen with a sorted candidate list | O(KV (V + E log(E + 1) + KV)) | O(KV + E) |
| Edmonds Karp, including cut extraction | O(VE² + V + E) | O(V + E) |
| Bloom membership check | O(L) | O(1) |
| Trie prefix suggestions | O(L + T) | O(H) |

V counts vertices, E counts stored arcs, K is the requested number of routes and L is the query length in bytes. T counts trie entries and IDs visited while collecting suggestions. H is the longest stored ID. The trie uses a fixed byte alphabet. The optional substring fallback scans IDs when the trie has no match.

See the [code map](docs/code_map.md) for each implementation and its tests.

## Checks and assets

`make test` runs the graph, parser, hash, scenario and scale tests. On 80 small directed graphs, it compares the results with enumerated simple paths, all possible source cuts and a reachability matrix. Other cases exercise reverse flow, Bloom false positives, cut simulation and restoration. `make asan` runs the suite under AddressSanitizer and UndefinedBehaviorSanitizer on supported compilers. `make bench` compares lookup methods and tests collisions. `make gen` builds the synthetic dataset generator.

The [Earth texture](assets/textures/earth.png) uses [Natural Earth land polygons](https://www.naturalearthdata.com/downloads/50m-physical-vectors/50m-land/) under the [public domain terms](https://www.naturalearthdata.com/about/terms-of-use/). It works offline. The GLB files were exported from the supplied router.blend and server.blend scenes. The router uses simplified materials and the server uses the supplied stylized texture. The original model licences still apply. Font licences are in assets/fonts.
