# NetViz DSA viva guide

37 files · 101 viva questions with answers · C++17

If you have ten minutes, trace the three examples and answer the comparison questions aloud. If you have longer, read the 37 files in order. For each answer, name the goal, point to the state that changes, explain why it stays correct, then state the cost and one edge case.

[Complexities](#complexity-at-a-glance) · [File groups](#contents) · [Routing](#routing) · [Trees](#spanning-forests) · [Connectivity](#connectivity) · [Flow](#network-flow)

## Your opening answer

NetViz stores a weighted adjacency list with incoming and outgoing links. IDs map to node pointers through a chained hash table. Each node has a dense integer index, so the algorithms can use arrays for distances, parents and visited flags. Latency is measured in ms and capacity in Mbps. The algorithm depends on which quantity we want to optimize.

## Three examples you can defend

**London → Singapore**\
BFS finds one hop at 236 ms. Dijkstra and A* both find five hops at 188 ms, processing 17 and 9 vertices respectively. Yen returns 188, 202 and 210 ms. All three routes use Warsaw. Removing Warsaw raises the best latency to 212 ms and lowers maximum flow from 260 to 150 Mbps.

**Library → Clinic**\
The shortest latency is 13 ms. Core and East are articulation points. Their link is a bridge and an 80 Mbps minimum cut for this pair. Kruskal and Prim both select 9 links totaling 19 across all 10 nodes. That 19 is the whole forest cost.

**ICU → Archive**\
The shortest latency is 8 ms. The widest single route carries 55 Mbps. The two cut links carry 25 + 55 = 80 Mbps, matching maximum flow. The graph has 2 weak components, 5 strong components and 6 spanning trees when only explicitly undirected links qualify.

## Nine comparisons to rehearse

- **BFS and Dijkstra**\
  BFS finalizes hop count on discovery. Dijkstra finalizes latency at the first valid heap extraction. See [bfs.cpp](../src/algorithms/routing/bfs.cpp).
- **Dijkstra and A\***\
  Both call SearchPath. A* adds a consistent estimate to the priority. The distance array still stores the real cost. See [a_star.cpp](../src/algorithms/routing/a_star.cpp).
- **Prim and Dijkstra**\
  Prim compares a single crossing edge. Dijkstra adds the cost already paid to reach its tail. See [prim.cpp](../src/algorithms/spanning_trees/prim.cpp).
- **Kruskal and Prim**\
  Kruskal merges any two current trees. Prim grows from the current tree and restarts when the heap empties. See [kruskal.cpp](../src/algorithms/spanning_trees/kruskal.cpp).
- **Tarjan and Kosaraju**\
  Here Tarjan measures single failures in the weak graph. Kosaraju measures mutual reachability with directions respected. See [tarjan.cpp](../src/algorithms/connectivity/tarjan.cpp).
- **Widest path and flow**\
  A bottleneck limits a single route. Maximum flow can split traffic and reverse earlier assignments. See [widest_path.cpp](../src/algorithms/routing/widest_path.cpp).
- **Bridge and minimum cut**\
  A bridge is one physical connection whose loss increases weak components. A directed minimum cut minimizes the total capacity leaving a source side. See [minimum_cut.cpp](../src/algorithms/flow/minimum_cut.cpp).
- **Trie and Bloom filter**\
  A prefix query can succeed even when an exact query is definitely absent. A possible Bloom hit still goes to the hash table. See [search_index.cpp](../src/data_structures/search_index.cpp).
- **Yen and failover**\
  Loopless means a vertex cannot repeat within one path. Different routes may share vertices and links. See [yen.cpp](../src/algorithms/routing/yen.cpp).

## Notation

- **V, E, U**\
  Vertices, stored directed arcs and explicitly undirected links. Each undirected link contributes two arcs.
- **d, Δ, B**\
  Total incoming plus outgoing degree at one vertex, maximum such degree, and hash bucket count.
- **L, S, H**\
  Query or ID length, total stored ID bytes, and maximum stored ID length.
- **σ, P, T, R**\
  Alphabet size, trie node count, work visiting the matched subtree and emitting IDs, and requested result limit.
- **K, p, α(V)**\
  Requested route count, vertices in a particular path, and the slowly growing inverse Ackermann function.
- **Space**\
  Algorithm bounds exclude the existing graph. For a data structure, storage is shown separately from temporary work. Array growth uses amortized bounds.

## Complexity at a glance

D = V + E log(E+1) is the cost bound for the shared heap search. The heap may keep older entries. Here h is its peak size and n is the number of items in an array. Read each row as a worst case upper bound unless labelled otherwise. For data structures the space column identifies stored data when relevant.

| Operation | Time | Space |
| --- | --- | --- |
| [Dynamic array append](../src/data_structures/dynamic_array.h) | O(1) amortized, O(n) on growth | O(capacity) stored |
| [Add directed arc](../src/data_structures/graph.cpp) | O(1 + out(u)) amortized with pointers | O(1) local, plus growth |
| [Remove vertex](../src/data_structures/graph.cpp) | O(1 + dΔ) plus ID operations | O(1) local |
| [Queue push or pop](../src/data_structures/queue.h) | O(1) | O(V) queue |
| [Heap push or pop](../src/data_structures/min_heap.h) | O(log(h+1)), push amortized | O(h) at peak |
| [Disjoint set find or union](../src/data_structures/disjoint_set.h) | O(α(V)) amortized | O(V) sets |
| [FNV1a](../src/data_structures/fnv1a.cpp) | O(L + 1) | O(1) |
| [Hash lookup](../src/data_structures/hash_table.cpp) | Expected O(L + 1), up to V probes | O(B + V) table |
| [Trie prefix search](../src/data_structures/trie.cpp) | O(σL + T) | O(H) stack plus results |
| [Bloom membership](../src/data_structures/bloom_filter.cpp) | O(L + 7) | O(1) extra, O(V) bits stored |
| [Build search index](../src/data_structures/search_index.cpp) | O(S + V) for a fixed alphabet | O(P + V) stored |
| [Reconstruct path](../src/algorithms/routing/path.h) | Θ(p) | O(1) plus p indices |
| [BFS](../src/algorithms/routing/bfs.cpp) | O(V + E) | O(V) |
| [Dijkstra](../src/algorithms/routing/dijkstra.cpp) | O(D) | O(V + E) |
| [A*](../src/algorithms/routing/a_star.cpp) | O(D), plus O(V + E) scale per refresh | O(V + E) |
| [Yen](../src/algorithms/routing/yen.cpp) | O(KV(D + KV)) upper bound | O(KV + E) |
| [Widest path](../src/algorithms/routing/widest_path.cpp) | O(D) | O(V + E) |
| [Kruskal](../src/algorithms/spanning_trees/kruskal.cpp) | O(V + E + U log(U+1) + Uα(V)) | O(V + U) |
| [Prim](../src/algorithms/spanning_trees/prim.cpp) | O(V + E + U log(U+1)) | O(V + U) |
| [Weak components](../src/algorithms/connectivity/weak_components.cpp) | Θ(V + E) | O(V) |
| [Kosaraju](../src/algorithms/connectivity/kosaraju.cpp) | Θ(V + E) | O(V) |
| [Tarjan](../src/algorithms/connectivity/tarjan.cpp) | Θ(V + E) | O(V) |
| [Edmonds Karp](../src/algorithms/flow/edmonds_karp.cpp) | O(VE² + V + E) | O(V + E) |
| [Minimum cut after max flow](../src/algorithms/flow/minimum_cut.cpp) | Θ(E) | O(1) plus cut indices |

## Contents

- [Graph storage](#graph-storage)
- [ID lookup and search](#id-lookup-and-search)
- [Routing](#routing)
- [Spanning forests](#spanning-forests)
- [Connectivity](#connectivity)
- [Network flow](#network-flow)

## Graph storage

### 01 · Vertices and adjacency lists

[node.h](../src/data_structures/node.h) · Lines 8–25, 31–38

**Why we use it**\
A route needs outgoing weights and capacities. Reverse searches need to know which vertices point here. Storing both lets us answer either question locally.

**How our code works**\
`Edge` holds a destination pointer, latency in milliseconds, an undirected flag and capacity in Mbps. `Node::out` holds full edges. `Node::in` holds source pointers. `VisitNeighbors` chooses one list or both with the `Direction` enum. An omitted capacity defaults to 100 Mbps.

**Time**\
Scanning one list takes O(outdegree) or O(indegree). `DIR_BOTH` takes O(d) for total degree d, assuming constant work per visit.

**Space**\
O(d + L) per vertex including its ID and occupied adjacency entries. Traversal adds O(1) of its own.

**Q1. If A and B share an undirected link, how many times can `VisitNeighbors(A, DIR_BOTH, ...)` report B?**\
Twice. There is an A → B outgoing arc and a B → A incoming pointer. BFS checks the visited marker before enqueueing, so B enters the queue once. A plain neighbour counter would overcount.

**Q2. Why can Kosaraju run on `in` while a reverse shortest path search would need more work?**\
Kosaraju needs reachability only. An incoming pointer tells us the predecessor but carries no latency. Reverse weighted traversal would have to find the corresponding outgoing edge or store a weighted reverse reference.

### 02 · Node lifetime

[node.cpp](../src/data_structures/node.cpp) · Lines 3–20

**Why we use it**\
The graph, hash table and adjacency lists need to refer to the same vertex even when the array of pointers grows.

**How our code works**\
`NodeCreate` allocates one object, copies the ID, and initializes `index` and `component` to −1. The graph assigns a dense index after insertion. `NodeDestroy` frees the two array buffers and deletes just this node.

**Time**\
Creation costs O(L) to copy the ID. Destruction makes a constant number of buffer releases under the usual allocator model. Unlinking neighbours is separate.

**Space**\
O(L + 1) for a fresh vertex. Extra working space is O(1) beyond the new object and ID.

**Q3. Why would deleting every pointer in `node->in` during destruction be wrong?**\
Those pointers refer to vertices owned by the graph. A predecessor may also serve many other nodes. Deleting it here would leave dangling pointers and could trigger a second deletion later.

**Q4. What breaks if you call `NodeDestroy` directly on a live graph vertex?**\
Its neighbours and hash entry still point to it. `GraphRemoveNode` must disconnect it and remove its index entry first.

### 03 · Resizable arrays

[dynamic_array.h](../src/data_structures/dynamic_array.h) · Lines 12–44, 46–55

**Why we use it**\
Adjacency lists, heap items and result lists need fast indexing while their final sizes are unknown.

**How our code works**\
`DynArray<T>` tracks `data`, `size` and `capacity`. `DynArrayReserve` starts at four and doubles until the requested size fits. `realloc` can move the bytes. `DynArraySwapRemove` fills a gap with the last item. `Clear` keeps storage and `Free` releases it.

**Time**\
Indexing, clearing and removal at a known position are O(1). Append is amortized O(1). A growth that moves n elements costs O(n).

**Space**\
O(capacity) allocated. A relocating growth can temporarily need O(n) more. Removing items does not shrink the allocation.

**Q5. Prove the amortized bound without saying that resizing is rare.**\
For n appends from empty, the copies at growth sum to at most 4 + 8 + 16 + … below 2n. Add n ordinary writes and divide the linear total by n. Individual appends can still take linear time.

**Q6. Why does the code require a trivially copyable T? Why is `DynArray<Node*>` safe where `DynArray<Node>` is rejected?**\
Byte relocation skips C++ copy and move constructors. A pointer can be copied as bytes. A Node owns a string, whose invariants require normal object operations. Also, a reference to an array slot becomes unsafe after a moving growth.

**Q7. Would `DynArrayPush(a, a.data[0])` always work?**\
No. The value parameter is a reference. Reserve can move the buffer before the value is read. Copy the element to a local first if it aliases the array.

### 04 · Graph representation and operation costs

[graph.h](../src/data_structures/graph.h) · Lines 7–16, 18–26, 32–42

**Why we use it**\
Names are convenient for people. Algorithms work efficiently with integer indices. The graph supports both forms of access.

**How our code works**\
`Graph::table` maps the exact ID to a node pointer. `Graph::nodes` maps a dense index to the same object. `arcCount` counts directed records. `EdgeStatus` distinguishes insertions, merges and invalid input. The declarations expose both ID based and pointer based operations.

**Time**\
Index access and reading `arcCount` take O(1). ID lookup is expected O(L + 1) at controlled load. Iterating the graph costs O(V + E).

**Space**\
O(V + E + S + B) for live records, ID bytes and buckets. With deletions, array capacity and bucket count can reflect earlier peaks.

**Q8. Why choose adjacency lists if a matrix gives constant time edge lookup?**\
Most devices have few links. Lists cost space proportional to stored arcs and visit only actual neighbours. A matrix uses Θ(V²) cells and scans a full row per vertex, though it can win on dense graphs with frequent edge queries.

**Q9. Is `arcCount` equal to the number of physical links?**\
Only in specific inputs. One explicit undirected link normally creates two directed arcs. Two separate opposite directed edges also create two arcs, but they remain ineligible for the spanning forest.

### 05 · Adding, merging and removing links

[graph.cpp](../src/data_structures/graph.cpp) · Lines 30–41, 48–72, 75–90, 93–119, 144–168

**Why we use it**\
Simulating outages requires both directions of the adjacency representation, the ID index and the dense array to agree after every edit.

**How our code works**\
`AddArc` writes to the source's outgoing list and destination's incoming list. `GraphAddEdgeNodes` rejects missing endpoints, self loops, negative capacities and nonfinite or negative weights. Duplicate arcs keep the lower latency and higher capacity independently. `GraphRemoveNode` unlinks incidents first, removes the hash entry and fills the index gap with the final pointer.

**Time**\
With endpoints known, directed insertion scans O(1 + out(u)) amortized. An undirected insertion scans both outgoing lists. Removing u → v costs O(1 + out(u) + in(v)) for a directed link. Removing an undirected link also scans the opposite direction. Removing a vertex of total degree d can take O(1 + dΔ) plus ID operations, where Δ is the maximum total degree.

**Space**\
O(1) local working space for edits, excluding allocated records, array growth or hash resizing. The full graph uses adjacency list storage.

**Q10. Can deleting a star's centre be quadratic when the final swap is O(1)?**\
Yes. With d outgoing leaves, the loop repeatedly chooses the last outgoing entry. `FindArcIndex` scans from the front to find it. That can cost d + (d−1) + … + 1 comparisons. The final pointer swap only handles the hole.

**Q11. Two records for the same arc say 3 ms at 10 Mbps and 7 ms at 100 Mbps. What does the graph contain?**\
One arc with 3 ms and 100 Mbps. The merge keeps independent extrema. That pair may never have existed as a single physical link, and parallel capacities are not summed. This is a modeling limitation.

**Q12. If moving the last pointer leaves the actual object in place, why rebuild results?**\
The object's `index` changes. Arrays keyed by the old index and paths containing integer slots can now refer to a different vertex or beyond the end. `RefreshGraph` rebuilds affected results.

### 06 · FIFO queue for traversal

[queue.h](../src/data_structures/queue.h) · Lines 5–16, 23–36

**Why we use it**\
BFS must process earlier layers first. An array of vertex indices gives FIFO order with no per item allocation.

**How our code works**\
`IntQueuePush` writes at `tail` and advances it. `IntQueuePop` reads at `head` and advances it. Equality means empty. The queue has no wraparound, bounds checks or automatic growth. Each traversal marks a vertex before pushing it.

**Time**\
Push, pop and empty are O(1). Enqueueing and removing all visited vertices takes O(V) total.

**Space**\
O(V) for a traversal queue. Each operation adds O(1).

**Q13. Why is capacity V safe even if the graph contains cycles and both incoming and outgoing neighbours are scanned?**\
The limit is on total pushes between resets. Each vertex receives a visited mark on discovery, so it contributes at most one push. Edmonds Karp resets both indices for every new BFS.

**Q14. Would replacing the queue with a circular queue preserve `BfsKHop` unchanged?**\
No. `BfsKHop` copies the discovery history from `queue.data[0..tail)` after popping everything. Wrapping or overwriting old slots would destroy that extra guarantee, even with correct FIFO behaviour.

### 07 · Binary min heap

[min_heap.h](../src/data_structures/min_heap.h) · Lines 4–12, 28–45, 49–78

**Why we use it**\
Several algorithms repeatedly need the smallest current candidate. A heap avoids scanning every pending candidate after each update.

**How our code works**\
`HeapItem` stores a double priority and an integer payload. Push appends and swims towards parent `(i−1)/2`. Pop replaces the root with the last entry and sinks it towards the smaller child at `2i+1` or `2i+2`. A payload may identify a vertex or an edge.

**Time**\
For h items, pop is O(log(h+1)) and push is amortized O(log(h+1)). A particular push can cost O(h) if the array moves. The minimum is available at the root in O(1).

**Space**\
O(h) storage at peak, O(1) local space for sifting, plus possible array reallocation.

**Q15. Why must pop choose the smaller child? Trace a root of 9 with children 4 and 2.**\
If 9 swaps with 4, the new parent 4 still exceeds 2. Swapping with 2 fixes the parent relation with both children. Only the subtree containing 9 may still need repair.

**Q16. Why doesn't the heap need to know a vertex's current position?**\
The algorithms push a fresh pair on improvement and ignore obsolete entries later. This removes the need for an index map and decrease key. The tradeoff is up to O(E) pending entries.

**Q17. Will two equal cost routes always be returned in alphabetical order?**\
No. The heap compares only `key` and uses no stable secondary order. The chosen route can depend on adjacency order, especially after a swap removal.

### 08 · Union find with path halving

[disjoint_set.h](../src/data_structures/disjoint_set.h) · Lines 4–27

**Why we use it**\
Kruskal needs to know whether adding an edge would close a cycle in the forest built so far.

**How our code works**\
Each element holds a parent and rank. Kruskal sets each parent to itself. `FindRoot` redirects a node to its grandparent, then moves there. `UnionSets` attaches the lower rank root to the higher rank root and increases rank only on a tie. Equal roots return false.

**Time**\
Initialization costs O(V). A sequence of find and union operations costs O(α(V)) amortized per operation after initialization. Rank alone bounds one find by O(log V).

**Space**\
O(V) for the sets. Iterative find uses O(1) working space.

**Q18. Is this full path compression? Does rank always equal the current height?**\
It is path halving. Each iteration skips a level rather than explicitly assigning every visited node to the final root. A rank can equal the current height, but in general it is only an upper bound. Shortening paths can lower the actual height without updating ranks.

**Q19. Why does union by rank give a logarithmic height bound before path halving?**\
A rank increases only when two equal rank roots merge. A rank r root represents at least 2ʳ original vertices by induction. Therefore r cannot exceed log₂ V.

**Q20. Can a link outage be handled just by undoing one union?**\
The structure stores component representatives and loses the graph's alternative paths. Removing a link may leave another path connecting the same sets. The project recomputes the forest for the edited graph.

## ID lookup and search

### 09 · The hash function interface

[hash_functions.h](../src/data_structures/hash_functions.h) · Lines 5–7

**Why we use it**\
The table can be tested with different hash distributions without changing insertion or lookup.

**How our code works**\
`HashFn` is a pointer to a function taking a constant string reference and returning a 64 bit unsigned value. The default implementation is `HashFnv1a`. Each table stores its chosen function.

**Time**\
The declaration performs no computation. Calling through the pointer has O(1) dispatch cost plus the chosen hash's cost.

**Space**\
O(1) per stored function pointer. The reference avoids copying the ID.

**Q21. Can we replace `t.hashFn` at runtime and immediately look up old keys?**\
The entries cache hashes produced by the original function and sit in the corresponding buckets. Changing only the pointer can cause misses. A rebuild must recompute the hashes. Normal resizing only reuses them.

### 10 · FNV1a string hashing

[fnv1a.cpp](../src/data_structures/fnv1a.cpp) · Lines 3–9

**Why we use it**\
We need a repeatable numeric value for a variable length ID. The hash table uses it to pick a bucket and the Bloom filter uses it to choose positions.

**How our code works**\
`HashFnv1a` starts at 14695981039346656037. For every byte it XORs the byte into the accumulator and then multiplies by 1099511628211. The unsigned accumulator wraps modulo 2⁶⁴. Case is preserved.

**Time**\
Θ(L) per ID. Hashing every stored ID once takes Θ(S + V) including call overhead.

**Space**\
O(1) working space.

**Q22. Why cast each byte to `unsigned char` first?**\
On a platform where plain char is signed, a high byte can be promoted as a negative value. Casting makes the XOR use a value from 0 through 255 consistently.

**Q23. If two IDs produce the same 64 bit value, does the second overwrite the first?**\
No. The table compares the full ID after a hash match. Distinct strings can live in separate chain entries with identical hashes.

### 11 · Controlled collision tests

[test_hashes.h](../src/data_structures/test_hashes.h) · Lines 4–16

**Why we use it**\
Deliberately poor distributions let the benchmark and tests separate correctness from typical performance.

**How our code works**\
One function always returns 42. One uses the first byte, with a guard for empty strings. One returns the stored length. These alternatives exercise long collision chains with predictable keys.

**Time**\
Each test hash is O(1) because string length and the first byte are directly accessible. Inserting V distinct colliding keys can still take Θ(V²) inspected entries.

**Space**\
O(1) per hash invocation. The chain for V colliding IDs needs O(V) entries.

**Q24. How can a hash that runs in constant time make the table slower?**\
A constant output sends every key to the same chain. Duplicate checking during insert inspects all earlier entries. Repeatedly doubling the bucket array cannot separate equal full hashes.

**Q25. For 10,000 distinct keys in one bucket, what average successful probe count should the report show?**\
Assuming each key is queried once, positions 1 through 10,000 average to 5,000.5. A miss in that bucket examines all 10,000 entries.

### 12 · Chained buckets and ownership

[hash_table.h](../src/data_structures/hash_table.h) · Lines 8–31, 33–40

**Why we use it**\
Separate chaining handles collisions while keeping graph vertices at stable addresses.

**How our code works**\
`HashEntry` stores a borrowed `Node*`, its cached hash and a pointer to the next entry. `HashTable` owns a bucket array and the entries. `HashTableStats` records load, chain lengths, an eight bin histogram and estimated successful probes.

**Time**\
Reading count, capacity or the load factor costs O(1). A full statistics pass costs Θ(B + V).

**Space**\
O(B + V) for buckets and entries plus O(1) for the fixed statistics record. Node contents belong to the graph.

**Q26. Why is destroying the graph's nodes before destroying the hash table safe here?**\
`HashTableDestroy` follows only `next` and deletes the entry objects. It never dereferences the borrowed node pointers. Performing a lookup between those two steps would be unsafe.

**Q27. Does a load factor of 0.5 mean half the buckets are occupied?**\
No. Load is entries divided by buckets. Eight entries in sixteen buckets have load 0.5 whether they occupy one bucket or eight.

### 13 · Lookup, insertion, removal and resizing

[hash_table.cpp](../src/data_structures/hash_table.cpp) · Lines 5–15, 58–82, 85–124, 127–154, 161–196

**Why we use it**\
The graph resolves IDs repeatedly during loading and edits. Hashing avoids a full vertex scan on ordinary lookups.

**How our code works**\
The bucket index folds upper bits with XOR, then masks with `capacity − 1`. Capacity is a power of two. Insert checks duplicates, prepends an entry and doubles capacity above 75% load. Resize saves each next pointer before relinking with the cached hash. Removal handles the head separately.

**Time**\
With well distributed hashes and controlled load, find and remove are expected O(L + 1), as is amortized insertion. A collision chain can cost O(V) probes and O(VL) byte comparisons for length L ≥ 1. Doubling and statistics cost O(B + V).

**Space**\
O(B + V) stored. Lookup and unlink use O(1) working space. Doubling temporarily allocates O(B) new bucket pointers.

**Q28. Starting with 16 buckets, exactly when does it grow? Why must capacity be a power of two?**\
Insert 12 stays at 16 because the test is strictly greater than three quarters. Insert 13 grows to 32. For 2ᵖ buckets the mask keeps exactly p low bits. With 10 buckets a mask of 9 reaches only 0, 1, 8 and 9.

**Q29. Why save `entry->next` before changing it during resize?**\
The new next points into a different chain. Without saving the old next we would lose the unprocessed suffix of the original chain. Cached full hashes also avoid rehashing all ID bytes.

**Q30. Why is `avgProbesHit` different from `avgChainUsed`?**\
For length r a chain contributes r(r+1)/2 successful probes across its keys. The code divides the sum by total keys. Mean occupied chain length divides entries by occupied buckets and gives every occupied bucket equal weight.

### 14 · Compact prefix tree

[trie.h](../src/data_structures/trie.h) · Lines 4–16

**Why we use it**\
Prefix suggestions should share common characters without allocating a full alphabet table for every character.

**How our code works**\
A `TrieNode` holds one byte plus integer indices `child`, `sibling` and `terminal`. A value of −1 marks absence. `Trie::nodes` stores all records together. `sameName` links original vertex indices sharing the same folded terminal.

**Time**\
Following a known index takes O(1). Finding a particular child may inspect up to σ siblings, where σ is the byte alphabet size.

**Space**\
O(P + V) for P trie nodes including the root and V same name links. P is at most S + 1.

**Q31. Why store child indices instead of pointers directly into `nodes.data`?**\
Appending a trie node can move the backing allocation. Integer positions remain valid after a move because existing trie entries retain their order. A cached pointer into the old buffer could dangle.

### 15 · Building and querying prefixes

[trie.cpp](../src/data_structures/trie.cpp) · Lines 5–17, 26–51, 54–63

**Why we use it**\
A person can enter a partial ID or use a different case. We want a small list of relevant devices before the exact ID is known.

**How our code works**\
`BuildTrie` visits graph indices backwards, folds each byte with `tolower`, follows siblings and prepends missing children. `PrefixMatches` walks the prefix. `Collect` emits terminal IDs and recursively visits children until the output limit. For `laB` the test finds Lab, LAB, LabWest and LabEast.

**Time**\
Build takes O(σS + V) amortized. A query of length L takes O(σL + T) where T counts visited subtree records and emitted IDs. With fixed byte alphabet these become O(S + V) and O(L + T).

**Space**\
O(P + V) persistent. Collection needs O(H) stack for maximum ID length H and up to O(R) caller supplied results.

**Q32. Does inserting backwards guarantee alphabetical order or even the original file order for all suggestions?**\
No. It offsets prepending, especially for case variants at one terminal. DFS still groups subtrees and emits terminal IDs before descendants. Inserting LabWest before Lab cannot make the descendant precede its terminal prefix.

**Q33. Why can the prefix query cost much more than O(L) even after following only L characters?**\
Finding the prefix just locates a subtree. Listing results still takes work. A long shared continuation can require many recursive visits even before the first result. The result limit stops further collection.

**Q34. Why is recursion acceptable here when Kosaraju uses an explicit stack?**\
The dataset loader caps IDs at 128 bytes, bounding trie depth for loaded data. A graph chain can be 100,000 vertices deep. The trie implementation itself does not impose that loader limit on directly supplied IDs.

### 16 · Packed membership bits

[bloom_filter.h](../src/data_structures/bloom_filter.h) · Lines 6–14

**Why we use it**\
An exact lookup can sometimes be rejected before searching the hash table. A small bit array is enough for that preliminary check.

**How our code works**\
`BloomFilter` stores a pointer to 64 bit words and a bit count. `BloomInit`, `BloomAdd`, `BloomMayContain` and `BloomFree` expose a membership filter with no per key record or removal operation.

**Time**\
Allocation and zeroing cost O(m/64) word operations for m bits. Add and query each take O(L + 7) with the chosen hash and seven probes.

**Space**\
m bits rounded to whole words. The descriptor and individual probes need O(1) extra space.

**Q35. Why is there no ordinary `BloomRemove` operation?**\
Multiple IDs can depend on the same bit. Clearing all positions of one ID could create a false negative for another. Rebuilding is simple here. Counters would support carefully tracked removals at higher space cost.

### 17 · Seven membership probes

[bloom_filter.cpp](../src/data_structures/bloom_filter.cpp) · Lines 9–25, 28–37

**Why we use it**\
The filter screens exact IDs with a small fixed number of memory probes, and the hash table can confirm any positive.

**How our code works**\
`BloomInit` rounds 12 bits per ID up to a whole number of 64 bit words. `Probe` hashes once, derives an odd stride and visits seven positions by addition and modulo. `BloomAdd` sets bits with OR. `BloomMayContain` returns false as soon as one bit is missing.

**Time**\
For a nonempty filter, add and check are O(L + 7), hence O(L + 1). Even an early rejection first hashes the full key. Rebuilding from V IDs takes O(S + V).

**Space**\
64 × ceil(12V/64) bits. Temporary state per probe is O(1).

**Q36. With 11 hospital vertices how much bit storage is allocated? Which word contains bit 130?**\
132 requested bits round up to three 64 bit words, so the array uses 192 bits or 24 bytes. Position 130 uses word 2 and bit 2 with zero based indices.

**Q37. Does setting the stride's low bit guarantee seven independent hashes?**\
No. An odd step avoids an even step's simple parity restriction and cycles through all positions for a power of two modulus. Here the size is a multiple of 64 and may have odd factors. The seven positions come from one hash and can be correlated.

**Q38. How do the tests force a false positive without waiting for a random one?**\
They set every bit to one and query an absent ID. The filter says possible. `IndexedFind` checks the hash table and returns null, proving that the filter alone never decides presence.

### 18 · A combined search index

[search_index.h](../src/data_structures/search_index.h) · Lines 5–12

**Why we use it**\
The graph needs two different answers to a search string. It can be an exact ID, a useful prefix, both or neither.

**How our code works**\
`SearchIndex` contains one `Trie` and one `BloomFilter`. The graph still owns the exact hash table. Both operations take the graph separately so they can resolve current vertices without copying them.

**Time**\
The header adds no traversal. The build contract costs O(S + V) for a fixed byte alphabet. Indexed exact lookup is expected O(L + 1).

**Space**\
O(P + V) trie records and links, plus O(V) bits for the filter. The hash table is already part of the graph.

**Q39. Can a definite Bloom rejection be used to skip prefix search?**\
No. The hash uses the exact bytes of complete IDs. A query such as `Lon` can be absent as an ID but lead to `London` in the case folded trie. These operations answer different questions.

### 19 · Verifying exact matches and rebuilding

[search_index.cpp](../src/data_structures/search_index.cpp) · Lines 3–20

**Why we use it**\
A possibly present key must be verified, and edits can change the meaning of vertex indices stored in the trie.

**How our code works**\
`BuildIndex` rebuilds the trie, allocates a fresh filter and adds every current ID. `IndexedFind` stops at a definite miss or asks `GraphFindNode` for a full ID comparison. `IndexFree` releases both underlying structures.

**Time**\
Build costs O(S + V) amortized with the fixed alphabet. Exact lookup is expected O(L + 1), with up to O(VL) comparison work for a long collision chain of positive length keys.

**Space**\
O(P + V) records and O(V) bits across the index. Exact lookup uses O(1) temporary space.

**Q40. If Liverpool moves into Lab's old array slot after deletion, what can go wrong with the old trie?**\
A terminal for Lab may now identify Liverpool. A terminal holding Liverpool's previous slot could be out of range. The graph edits the dense index, so this index must be rebuilt before further use.

**Q41. Is checking the filter always a performance improvement?**\
No. A positive computes FNV1a in the filter and usually computes it again in the table. A small table with short chains may be faster alone. Compare hit rates, miss costs and rebuild time before claiming a speedup.

## Routing

### 20 · Reconstructing and owning a path

[path.h](../src/algorithms/routing/path.h) · Lines 4–31

**Why we use it**\
Keeping one predecessor per vertex avoids copying entire routes every time a vertex is improved.

**How our code works**\
`PathResult` stores a flag, an owned array of indices, length, total weight and a processed count. `CopyPathFromPrevious` walks backwards to −1 to count vertices, allocates once, then walks backwards again filling from the end. `PathFree` releases the array and resets the fields.

**Time**\
Θ(p) to reconstruct a route of p vertices. Two passes still take linear time.

**Space**\
Θ(p) for the result and O(1) additional working space. The caller's predecessor array costs O(V).

**Q42. Trace `previous = [−1, 0, 1]` for target 2. Why is the hop count different from length?**\
The backward chain is 2, 1, 0. Filling from the last index yields [0, 1, 2]. It contains three vertices connected by two edges, so hops equals length minus one for a found route.

**Q43. Is assigning one `PathResult` to another a deep copy?**\
No. The pointer value is copied. Two owners calling `PathFree` on shallow copies would free the same buffer twice. Yen transfers logical ownership into its arrays and frees rejected or unused candidates separately.

### 21 · Routing results and contracts

[routing.h](../src/algorithms/routing/routing.h) · Lines 5–21, 23–32

**Why we use it**\
These declarations let callers choose a routing objective and interpret the answer correctly.

**How our code works**\
`KHopResult` stores parallel arrays of vertices and distances in hops. `Alternatives` stores a dynamic array of routes and a `limited` flag. The same `PathResult` can hold latency for ordinary routes or bottleneck Mbps for `WidestPath`.

**Time**\
The declarations do no searching. Reading a stored count, weight or indexed result is O(1). Enumerating K complete paths takes time proportional to their combined lengths.

**Space**\
A neighbourhood result can hold O(V) items. One path uses O(p) indices. K simple routes can use O(KV).

**Q44. If `totalWeight` is zero, does that prove no path exists?**\
No. A valid route may consist entirely of zero latency edges, or the endpoints may coincide. Inspect `found`. Widest path uses a different convention and requires positive usable capacity.

**Q45. If the requested K is five and only three ranks are returned, do exactly three routes exist?**\
Check `limited`. A true value says the work budget interrupted the search. With a complete search and fewer than K returned, no additional simple routes were found because the candidates were exhausted.

### 22 · The shared weighted search interface

[weighted_search.h](../src/algorithms/routing/weighted_search.h) · Lines 4–7

**Why we use it**\
Ordinary Dijkstra, A* and the spur searches in Yen all need the same relaxation operation. This interface keeps the differences explicit.

**How our code works**\
`SearchPath` takes a scale and two optional masks. Zero scale yields Dijkstra priorities. A positive valid scale adds the distance estimate. `blocked` excludes prefix vertices. `blockedExit` excludes particular departures only from this search's source.

**Time**\
Passing the scale and pointers takes O(1). The shared heap search costs O(V + E log(E+1)) including initialization.

**Space**\
O(1) to pass the options. The search needs O(V + E) and Yen supplies two O(V) masks.

**Q46. Why is the second mask only a vertex indexed array when it represents forbidden edges?**\
Every excluded departure has the same tail, the spur vertex. Its head alone identifies that arc because the graph merges duplicates. To exclude arbitrary edges throughout the path we would need to represent both endpoints.

**Q47. Why can't the caller pass any positive scale to A*?**\
This implementation never reopens settled vertices. Its correctness argument requires a consistent heuristic. An overly large scale can finalize a vertex or the destination before a cheaper path is processed.

### 23 · Hop neighbourhoods and fewest hop routes

[bfs.cpp](../src/algorithms/routing/bfs.cpp) · Lines 5–50, 59–91

**Why we use it**\
We need to answer both “Who is within k links?” and “Which route uses the fewest links?” Equal cost per hop makes FIFO traversal appropriate.

**How our code works**\
`BfsKHop` marks the source at zero, stores −1 for unseen vertices, and visits neighbours in the requested direction. Vertices at exactly k remain in the result but are never expanded. `FewestHops` follows outgoing arcs, records a parent on discovery and adds the selected route's latencies afterwards.

**Time**\
O(V + E) worst case. A smaller radius still initializes V hop entries. The later edge lookups on a simple route scan lists of distinct source vertices, so they add at most O(E).

**Space**\
O(V) for the queue, hop or predecessor array and returned indices.

**Q48. Why set `previous[src] = src` and later change it to −1?**\
At first −1 means undiscovered. The self marker stops a cycle from requeuing the source. Before following parents backwards the code restores −1 so reconstruction terminates. Leaving the self marker would loop.

**Q49. What are the results for radius 0 and radius −1?**\
At zero, the source is included and no neighbour is expanded from it. A negative radius disables the depth check, so all reachable vertices in the requested direction are returned.

**Q50. Why does BFS report 236 ms when Dijkstra reports 188 ms on the backbone?**\
BFS discovers the direct London → Singapore edge in one hop. Dijkstra chooses five edges with lower total latency. Computing the BFS route's latency after selection cannot change the hop based choice.

### 24 · Shortest latency and lazy heap entries

[dijkstra.cpp](../src/algorithms/routing/dijkstra.cpp) · Lines 5–12, 17–41, 45–66

**Why we use it**\
Latencies vary and the graph rejects negative weights. Dijkstra can finalize the closest unfinished vertex and stop once the destination is finalized.

**How our code works**\
`DijkstraShortestPath` calls `SearchPath` with scale zero. Initialize `dist` to infinity except the source. Pop the cheapest key, skip a settled vertex and otherwise settle it. If `dist[u] + weight < dist[v]`, replace the distance and parent and push a fresh heap item. Reconstruct only if the target was settled.

**Time**\
O(V + E log(E+1)) worst case. Initialization costs O(V), each settled vertex scans its outgoing list once and at most E relaxations succeed. For this simple graph O((V+E) log V) is also a familiar upper bound for V ≥ 2.

**Space**\
O(V + E) auxiliary space. Three arrays use O(V) and the heap can retain O(E) entries. The returned path uses O(V) at most.

**Q51. Why would stopping on first discovery of the destination fail?**\
Use S → T of cost 10, S → A of cost 1 and A → T of cost 1. Discovering T first offers 10. Popping A improves T to 2. The correct early exit is at a valid pop of T.

**Q52. Why does the code check `settled[u]` rather than testing whether the popped key equals `dist[u]`?**\
An improved entry for the same vertex has a smaller key and is processed first. Once settled, later copies can be skipped. For A*, the key includes a heuristic and need not equal the stored distance.

**Q53. Can a heap contain Θ(E) entries when there are only V vertices?**\
Yes. Let many early vertices offer successively cheaper routes to the same many late vertices before any late vertex is popped. Each successful improvement adds a record and leaves its predecessor in the heap. An indexed heap with decrease key could bound live entries by V.

**Q54. Why do zero weight edges cause no predecessor cycle here?**\
The code improves only on a strict decrease, skips settled neighbours and assigns parents from finalized vertices to unfinished ones. Following the parent relation goes backwards in settlement order.

### 25 · A consistent geometric heuristic

[a_star.cpp](../src/algorithms/routing/a_star.cpp) · Lines 6–35

**Why we use it**\
Geographic or Cartesian positions can guide a search toward its target while preserving the best latency. On London to Singapore, A* processes 9 vertices and Dijkstra 17. Both give 188 ms.

**How our code works**\
`SurfaceKm` computes a central angle with `atan2(length of cross product, dot product)` and multiplies by 6371. Cartesian positions use Euclidean distance. `RouteScale` takes the minimum latency divided by nonzero geometric length. `SearchPath` stores the real cost g and prioritizes g + scale × distance to target.

**Time**\
Computing the scale takes O(V + E) per graph refresh. Each search has the same O(V + E log(E+1)) worst case as Dijkstra. Settling fewer nodes does not guarantee lower elapsed time.

**Space**\
O(1) extra space for computing and storing the scale. The shared search uses O(V + E).

**Q55. Prove consistency using the actual scale formula.**\
Let s be the minimum ratio and d the geometric metric. For each arc u → v, s·d(u,v) ≤ w(u,v). The triangle inequality gives h(u) = s·d(u,t) ≤ s·d(u,v) + h(v) ≤ w(u,v) + h(v). Also h(t)=0. This justifies the closed set and early exit.

**Q56. What happens with a zero latency link, or two vertices at identical coordinates?**\
A zero cost link with positive length forces s to zero and the heap follows Dijkstra's order. Zero length is skipped to avoid division by zero, and its consistency inequality still holds. If no positive length exists the function returns zero.

**Q57. Why is the initial heap key zero rather than h(source)?**\
The source is the only available entry. Its priority cannot change the first choice. Later entries use the full g + h key while the returned weight remains g.

**Q58. Why recompute the scale after editing the graph?**\
Adding a cheaper link can make the old estimate too high. Removing a link alone preserves a previous valid lower bound, but recomputing may produce a tighter one.

### 26 · K shortest loopless routes

[yen.cpp](../src/algorithms/routing/yen.cpp) · Lines 5–26, 29–52, 61–90, 92–103

**Why we use it**\
One fastest route may be unavailable during a failure. Yen gives alternatives ranked by total latency, and permits them to overlap.

**How our code works**\
Start with Dijkstra. For every spur on the most recently accepted path, keep the prefix, block its earlier vertices, and exclude departures used by any accepted path sharing that prefix. Search for the cheapest tail. Concatenate the prefix without its spur and the tail including it. `Offer` deduplicates complete node sequences, keeps a sorted bounded list across rounds and accepts the cheapest candidate after the round.

**Time**\
Let D = V + E log(E+1). A conservative upper bound without the budget is O(KV(D + KV)). Up to O(KV) spur searches each cost O(D). Each candidate can also require O(KV) work comparing up to K paths of length V. This implementation uses a sorted array.

**Space**\
O(KV + E) including accepted and pending paths, masks and one active Dijkstra workspace. The code trims pending candidates to the number of ranks still needed.

**Q59. Walk through the second London route. Which departure is forbidden at Istanbul?**\
The first route starts London → Warsaw → Istanbul → Dubai. At Istanbul, London and Warsaw are blocked and Istanbul → Dubai is excluded. A tail through Cairo can rejoin at Dubai. Its full route costs 202 ms. Banning Dubai everywhere would miss it.

**Q60. Why retain candidates from the previous round? Why is trimming still safe?**\
If two deviations cost 12 and 15, accepting 12 must leave 15 available even if all new candidates cost 19. With r ranks left, a discarded candidate already has r distinct pending paths no more expensive than it. It cannot improve the required costs, though ties may change route identity.

**Q61. Why compare full vertex sequences rather than only total weights?**\
Different simple paths may tie. On campus, two distinct 14 ms routes follow the 13 ms best route. Deduplicating by weight would discard a valid rank.

**Q62. Why is `candidate.length = i + tail.length` instead of adding i + 1?**\
The spur is at index i and is already the first vertex of the tail. Exactly i vertices precede it. Copying i + 1 from the prefix would repeat the spur.

**Q63. Does `workBudget` count real heap operations? What does a partial result mean?**\
It adds V + E for each viable spur search before running it. The app passes 50,000,000 and the core default of zero disables the cap. A stopped round may still have an unseen cheaper candidate, so only fully confirmed ranks are returned.

### 27 · Largest bottleneck on a single route

[widest_path.cpp](../src/algorithms/routing/widest_path.cpp) · Lines 6–36

**Why we use it**\
Some transfers must use one route. The objective is to maximize the minimum link capacity along that route.

**How our code works**\
Initialize source width to `INT_MAX` and others to zero. Extending a path gives `min(width[u], capacity)`. Update v only when that value improves its best width. Push the negative width so the same min heap processes the largest width first. `-item.key != width[u]` detects stale entries.

**Time**\
O(V + E log(E+1)) worst case. A valid highest width extraction finalizes a vertex because extension can never increase a bottleneck.

**Space**\
O(V + E) for widths, parents and lazy heap records. Path storage is O(V).

**Q64. Why is a greedy extraction safe for a maximum rather than a minimum objective?**\
If a better route to the extracted vertex existed, some frontier vertex on that route would already have an offered width at least that good. Extending with min cannot increase it. The heap would have selected that wider offer first.

**Q65. Why does the hospital example give 55 Mbps here and 80 Mbps under maximum flow?**\
North → Gateway can carry 55. A single route leaving North through South is limited to 25. Splitting traffic uses both exits. The downstream network can deliver the full 80.

**Q66. Can BFS or Dijkstra find a path that this function declares unavailable?**\
Yes. A zero capacity arc remains usable in hop and latency searches. Here a candidate width of zero never improves the initial zero. This function also returns an empty result for identical endpoints.

## Spanning forests

### 28 · One result for a tree or a forest

[forest.h](../src/algorithms/spanning_trees/forest.h) · Lines 4–28

**Why we use it**\
The network may be disconnected. A forest can describe every connected island, including isolated vertices, in a single result.

**How our code works**\
`Link` stores endpoints and weight. `Forest` stores chosen links, total weight and remaining tree count. Both algorithms begin with V singleton trees. Every valid `AddLink` appends an edge, adds its weight and decrements the tree count.

**Time**\
`AddLink` takes amortized O(1), with O(V) worst case during growth. Reading total cost or tree count is O(1).

**Space**\
O(V) output because a forest with c trees contains V − c links.

**Q67. Why does `AddLink` need no cycle test of its own?**\
It trusts its callers. Kruskal calls it after a successful union and Prim calls it when a previously unused vertex joins through a selected edge. Calling it on a cycle would decrease the count incorrectly.

**Q68. The hospital has 11 nodes and 2 weak components. Why do the MST routines report 6 trees and 5 links?**\
Only explicitly undirected links qualify. The eligible graph has six components including isolated vertices. Starting from 11 singleton trees, five accepted links leave six. Weak connectivity uses more links.

### 29 · Cheapest safe edge across all trees

[kruskal.cpp](../src/algorithms/spanning_trees/kruskal.cpp) · Lines 5–30

**Why we use it**\
Kruskal constructs a minimum total weight backbone from available two way links. It gives a second way to check Prim's result.

**How our code works**\
Set every DSU parent to itself. Scan the outgoing lists and keep an explicit undirected link only when u is below v. Store that link in `edges` and push its index with its weight. Repeatedly pop the cheapest link. `UnionSets` accepts exactly the edges connecting different trees.

**Time**\
O(V + E + U log(U+1) + Uα(V)) for U eligible undirected links. Every arc is inspected, each eligible link is pushed individually and at most U are popped. A usual upper bound is O(V + E log(E+1)).

**Space**\
O(V + U) for disjoint sets, the edge array, the heap and the forest.

**Q69. Why use `u >= e.to->index` as a rejection condition? What if the data names the larger endpoint first?**\
An undirected record is stored both ways, regardless of input order. Exactly one of the two directed copies has the smaller source index. Testing the flag first prevents opposite directed links from being mistaken for one eligible link.

**Q70. Why is the cheapest edge joining two current components safe?**\
Consider the cut around one of its current trees. A cheaper crossing edge would already have been processed and merged the sides. A minimum crossing edge can replace an edge across that cut in an optimal forest without increasing cost. This is the cut property.

**Q71. Why put `edges.size` in the heap before appending the edge?**\
The current size is the next free index. Storing this integer survives reallocations of the edge array. A pointer to an element could become invalid when the array grows.

**Q72. What happens if the heap empties before the tree count reaches one?**\
No eligible crossing edges remain, so the graph cannot be connected with the allowed links. The result is a minimum spanning forest. For an empty graph the count stays zero.

### 30 · Growing one tree at a time

[prim.cpp](../src/algorithms/spanning_trees/prim.cpp) · Lines 5–41

**Why we use it**\
Prim grows a minimum spanning forest from a chosen starting vertex, letting us inspect which link would be added next from the current network.

**How our code works**\
`Candidate` stores each vertex's cheapest crossing edge, parent and used flag. Push the seed with key zero. On the first valid pop, add its recorded link unless it is a seed. For each unused neighbour, push only a strictly cheaper eligible edge. Once a component ends, the outer loop finds another unused seed.

**Time**\
O(V + E + U log(U+1)). Resetting for a new island uses the same candidate array. Older offers are skipped, so each vertex's outgoing list is scanned once.

**Space**\
O(V + U) for candidates, selected links and possibly stale heap items.

**Q73. Give a graph where Prim and Dijkstra choose different trees from the same source.**\
Use undirected A–B of 2, A–C of 3 and B–C of 2. Starting at A, Prim takes A–B and B–C for total 4. Dijkstra keeps the direct cost 3 to C because the path through B costs 4. Prim compares a single link. Dijkstra compares a complete path.

**Q74. Why can Prim ignore the popped priority and use the latest `best[u]`?**\
Each improvement also pushes a smaller key. It must come out before an older, more expensive offer for that vertex. The first valid extraction uses the improved parent. Later extractions see `used` and are skipped.

**Q75. Does choosing a different seed change the minimum weight?**\
The order can change, and tied weights may yield different edges. The minimum total for a fixed graph remains the same. The campus example gives nine selected links totaling 19 for both construction methods.

## Connectivity

### 31 · Three different connectivity results

[connectivity.h](../src/algorithms/connectivity/connectivity.h) · Lines 4–31

**Why we use it**\
The same network can be connected physically, fail to support return traffic, and depend on a single router. Each property needs its own result.

**How our code works**\
`ComponentInfo` stores weak group statistics while `LabelComponents` writes the labels into the nodes. `StrongGroups` owns a separate label array and group sizes. `Cuts` stores hub indices and bridge endpoint pairs.

**Time**\
Reading a stored count, group, or largest size is O(1). Computing any of the three results takes O(V + E).

**Space**\
Each result uses at most O(V) stored labels, sizes or cuts. Bridges belong to a DFS forest.

**Q76. Why does `LabelComponents` accept a mutable graph while `Kosaraju` accepts a constant graph?**\
Weak labels are saved in `Node::component`. Kosaraju uses a separate result array so both classifications coexist. The component numbers from different algorithms have no shared meaning.

**Q77. Can the number of strong components be smaller than the number of weak components?**\
No. Every mutually reachable pair stays connected when directions are ignored. Each weak component contains at least one strong component and may contain many.

### 32 · Weak connectivity by BFS

[weak_components.cpp](../src/algorithms/connectivity/weak_components.cpp) · Lines 4–47

**Why we use it**\
We need to count physical islands after outages, including when telemetry travels in only one direction.

**How our code works**\
Clear all labels to −1. Every still unlabelled vertex starts a new BFS. `VisitNeighbors` scans incoming and outgoing lists. Assign the component label before enqueueing. Reuse the same queue for each island and record its size.

**Time**\
Θ(V + E). Each vertex joins the queue once. Each stored arc contributes one outgoing and one incoming visit, a constant factor.

**Space**\
O(V) for the queue and component sizes. Labels reside in existing nodes.

**Q78. Why can the hospital remain weakly connected between ICU and Archive even if Archive cannot send anything back?**\
Ignoring arrow directions gives a connecting chain. It does not create legal outgoing arcs for a reverse route. The whole hospital has two weak groups and five strong groups.

**Q79. Does a zero capacity arc connect two weak components?**\
Yes. This traversal examines adjacency alone. The latency and capacity fields do not participate, so an island count cannot by itself prove that traffic can flow.

### 33 · Strongly connected components

[kosaraju.cpp](../src/algorithms/connectivity/kosaraju.cpp) · Lines 4–30, 32–56

**Why we use it**\
A strong component identifies a group in which every vertex can reach every other vertex following directed arcs. This answers the return trip question.

**How our code works**\
The first iterative DFS follows `out`. An explicit stack holds active vertices, `next[u]` records where to resume, and a vertex enters `order` only after its children finish. The second pass pops that order backwards and follows `in` to label one strong component per unassigned seed. Labels move from −1 to −2 to a nonnegative group.

**Time**\
Θ(V + E) for two complete passes. No comparison sort is needed because the array already stores finishing order.

**Space**\
O(V) additional for labels, next positions, stack, order and sizes. The graph already stores the transpose via incoming lists.

**Q80. Give a two vertex counterexample to replacing finishing order with discovery order.**\
Start at A with only A → B. Reverse discovery order starts the transpose search at B, reaches A and merges them wrongly. Reverse finishing order starts at A, which cannot reach B in the transpose, so they remain separate.

**Q81. What property of the component graph makes the second pass safe?**\
Contract each SCC to a vertex. The resulting graph is acyclic. For a crossing edge C → D, C has the later maximum finish time. Processing decreasing finish times starts with a source among remaining components. In the transpose it cannot escape to another unassigned component.

**Q82. Why do we need `next[u]` on the first pass but not the second?**\
The first DFS must suspend a vertex and resume after each child to record its finish accurately. The second only needs to collect reachable unassigned vertices, so it can pop and expand each immediately.

**Q83. What would the extra memory cost be if the graph stored only outgoing arcs?**\
A conventional explicit transpose would require O(V + E) additional storage. The current graph pays for incoming pointers during ordinary storage, letting Kosaraju use O(V) additional workspace.

### 34 · Articulation points and bridges

[tarjan.cpp](../src/algorithms/connectivity/tarjan.cpp) · Lines 4–13, 14–34, 36–51

**Why we use it**\
This version finds single vertices or links whose removal increases the number of weak components. The campus graph has two articulation points, Core and East, and one bridge joining them.

**How our code works**\
Each DFS record stores discovery time, low value, parent, next neighbour and DFS child count. Incoming and outgoing adjacency form a weak graph. On descent, save the parent. At a visited nonparent neighbour use its discovery time. When returning from a child, propagate its low value. The parent chain replaces recursive calls.

**Time**\
Θ(V + E). The saved cursor advances across both lists without restarting the scan after a child returns.

**Space**\
O(V) for visit records, hubs and bridges. Parent links provide the traversal stack without recursive call depth.

**Q84. What exactly does `low[u]` mean?**\
It is the earliest discovery time reachable from u's DFS subtree by descending zero or more tree edges and then using at most one back edge. Include u itself as a candidate. It records whether the subtree has an escape towards an ancestor.

**Q85. Why is the bridge condition strict while the nonroot articulation condition allows equality?**\
If low[child] equals time[parent], a back route returns to the parent. That saves the tree edge. Removing the parent also removes that return point, so the child subtree is still separated. Reaching a strict ancestor would let it bypass the parent.

**Q86. Trace the equality case on A–B, B–C, C–D, D–B.**\
Visit A, B, C, D at times 1, 2, 3, 4. The edge D–B lowers D to 2, which propagates to C. Thus low[C] = time[B] = 2. B is an articulation point separating A from the cycle, yet B–C is on a cycle and is no bridge.

**Q87. Why use a separate root rule? Can a root have degree 10 and only one DFS child?**\
Yes. The first child may discover all remaining neighbours through other edges. Only distinct DFS child subtrees matter. The root disconnects its component exactly when it has at least two such children.

**Q88. Why use `visits[v].time` on a visited neighbour and `here.low` on return from a child?**\
A direct nonparent edge reaches v itself, so its discovery time is the evidence. A completed DFS child summarizes its entire subtree, so the parent inherits the child's low value. Using the neighbour's low would mix in evidence from another traversal branch.

**Q89. Would the parent check still work if the graph supported parallel physical cables?**\
It skips every connection to the parent vertex. This fits the merged weak graph, including reciprocal arcs. In a multigraph the second parallel cable could save the first from being a bridge. Track a parent edge ID and skip only that edge.

## Network flow

### 35 · Flow capacities, totals and the cut

[flow.h](../src/algorithms/flow/flow.h) · Lines 4–19

**Why we use it**\
We need the total throughput, a per arc explanation of that total and the cut partition after the residual graph has been released.

**How our code works**\
`FlowArc` stores endpoints, capacity, used amount and a cut flag. `FlowResult` owns the original arc records, the source side bit per vertex, and indices into the arc array for the cut. Total flow and cut capacity use `long long`. Individual capacities are `int`.

**Time**\
Reading a precomputed total or an indexed arc costs O(1). Listing c cut entries takes O(c).

**Space**\
O(V + E) for the result. The cut array has at most E entries and stores indices instead of copying arcs.

**Q90. Why can individual residual capacities fit in an int while the maximum flow needs a larger type?**\
Each independent residual pair preserves its original capacity as the sum of its two remaining values. The sum across many different routes can exceed one int. Two routes of INT_MAX give 4,294,967,294 on a 32 bit int platform. The flow tests cover this.

**Q91. Does an empty result mean the same thing for identical endpoints and for disconnected endpoints?**\
Both totals can be zero. Identical or null endpoints trigger an early return with a null `sourceSide`. Distinct disconnected endpoints still run BFS, leaving a valid reachable set.

### 36 · Maximum flow by shortest augmenting paths

[edmonds_karp.cpp](../src/algorithms/flow/edmonds_karp.cpp) · Lines 6–14, 16–34, 36–55, 57–79

**Why we use it**\
A network can divide traffic across several routes. We want the largest feasible total while respecting every capacity and conserving flow at intermediate vertices.

**How our code works**\
For every original arc create a private forward and reverse residual pair. BFS follows positive residual capacity and saves `Step{from, slot}`. Walk parents once for the bottleneck and again to subtract it forward and add it backward. Repeat until the sink is unreachable. Recover each original flow using `forwardSlots` and keep the last visited set for the cut.

**Time**\
With A successful augmentations, O((A+1)(V+E)) including the final BFS. The standard worst case is O(VE²) plus O(V+E) setup. BFS chooses fewest residual hops, giving O(VE) augmentations and O(E) scans per pass on the active graph. If there are many isolated vertices, clearing the visited array still costs O(V) per pass. Only O(min(V,E+1)) vertices can participate in augmentations, so the stated overall bound still holds.

**Space**\
O(V + E) including two residual entries per original arc, the BFS arrays, queue, slot map and returned flow.

**Q92. Why can an ordinary BFS find the right augmenting path even though capacities differ?**\
BFS minimizes residual hop count. Positive capacity determines eligibility. The minimum capacity along the chosen path then determines how much to send. Edge latency is irrelevant to maximum flow. The shortest augmenting path rule gives Edmonds Karp its polynomial bound.

**Q93. Show an actual case where an earlier decision must be undone.**\
In the unit capacity test, the first path is A → B → D → F. The second is A → C → D → B → E → F. Residual D → B cancels the earlier B → D. The final flow uses A → B → E → F and A → C → D → F. Total 2, with zero final flow on B → D.

**Q94. If the input already has B → A, why create a second residual B → A for A → B?**\
One arc sends new traffic from B to A. The other cancels traffic previously sent from A to B. Their capacities and original flow records have different meanings. Saving the exact slot and paired reverse index prevents the update from touching the wrong arc.

**Q95. Where does the O(VE) augmentation limit come from?**\
Shortest residual distances from the source never decrease after a shortest path augmentation. At least one residual arc becomes saturated. Before that oriented arc can become critical again, some flow must go back over its reverse, forcing the distance to its tail to grow by at least two. Each orientation can be critical O(V) times across O(E) arcs.

**Q96. Trace the three augmentations in the hospital graph in adjacency order.**\
ICU → North → Gateway → Records → Archive carries 55. Going via South and then Gateway → Records → Archive adds 10 because Records has only 10 left. Going via South and Gateway → Alerts → Archive adds 15. North's two exits now carry 55 and 25, totaling 80 Mbps.

**Q97. Why does an edge with capacity zero still occur in the result?**\
The code preserves every original arc for reporting. BFS skips zero remaining capacity, so it cannot carry traffic. It can still cross the final partition and contribute zero to the cut capacity.

### 37 · Extracting a minimum source to sink cut

[minimum_cut.cpp](../src/algorithms/flow/minimum_cut.cpp) · Lines 3–15

**Why we use it**\
The cut explains which capacity boundary limits the selected source and sink. The hospital cut is North → South at 25 and North → Gateway at 55, totaling 80 Mbps.

**How our code works**\
The final unsuccessful BFS has already recorded the residual source side S. `FindMinimumCut` resets the list and sum, scans original arcs and selects those with their tail in S and head outside. It marks each such arc and stores its index. Only this scan happens in this file.

**Time**\
Θ(E) for extraction from a completed flow result. Starting from the original graph also incurs maximum flow computation. Repeating extraction resets its counters and scans again.

**Space**\
O(1) local workspace plus O(c) output for c crossing indices. The O(V) source side is retained from BFS. Existing array capacity may be reused.

**Q98. Prove why the capacity of this cut equals the maximum flow.**\
No positive residual arc can leave S, or BFS would have reached its head. Thus every original arc leaving S is saturated. Every original arc entering S has zero flow, or its residual reverse would leave S. Flow conservation makes the net crossing flow equal the source's flow, so it equals this cut's capacity. Every feasible flow is bounded above by every source to sink cut.

**Q99. Why would collecting all saturated arcs be wrong?**\
An internal arc can be saturated away from the partition. In the hospital, Gateway → Records carries 65 of 65 but both endpoints are outside S. It is excluded. The condition checks which side owns each endpoint.

**Q100. Is a minimum cut necessarily a bridge or the fewest links to remove?**\
No. It minimizes summed capacity for an ordered pair. In a network with one 100 Mbps entrance followed by two branches of 3 and 4 Mbps, the two branch links give a cheaper cut of 7 than the single entrance. A bridge asks whether removing one physical edge increases weak components.

**Q101. If maximum flow and the reported cut agree, have we independently verified correctness?**\
They use the same residual graph and can share a bug. The exhaustive test separately enumerates all source sides containing s and excluding t, sums capacities in the original graph, and checks the minimum against both results. It also checks conservation and arc bounds.

## How to defend the tests

The current test suite passes 14,892 checks. On 80 directed graphs of six vertices, the exhaustive tests enumerate simple routes, compare strong groups against mutual reachability, and examine every source side containing the source and excluding the sink. With six vertices that gives 2⁴ = 16 cuts per graph. They also check per arc capacity and conservation at each intermediate vertex.

[Exhaustive comparisons](../tests/exhaustive.cpp) · [Reverse flow and overflow](../tests/flow.cpp) · [Forced Bloom positives](../tests/search.cpp) · [Ties and outages](../tests/scenarios.cpp) · [DFS at depth 100,000](../tests/deep_dfs.cpp) · [Index rebuild](../src/app/app_state.cpp) · [Yen budget](../src/app/analysis.cpp)

To repeat the examples and checks, run these commands from the project directory.

```sh
make demo
make test
```
