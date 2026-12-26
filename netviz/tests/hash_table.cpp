#include "check.h"
#include "suites.h"
#include "data_structures/hash_table.h"
#include "data_structures/test_hashes.h"
#include "utilities/random.h"
#include <unordered_map>

void TestHashBasics() {
    SECTION("hash table: FNV1a vectors, insert/find/remove, duplicates");
    CHECK(HashFnv1a("") == 0xcbf29ce484222325ULL);
    CHECK(HashFnv1a("a") == 0xaf63dc4c8601ec8cULL);
    CHECK(HashFnv1a("foobar") == 0x85944171f73967e8ULL);

    HashTable t;
    HashTableInit(t, 8);
    Node* a = NodeCreate("Server_London", V3(0, 0, 0));
    Node* b = NodeCreate("Server_Sydney", V3(1, 1, 1));
    Node* dup = NodeCreate("Server_London", V3(9, 9, 9));
    CHECK(HashTableInsert(t, a));
    CHECK(HashTableInsert(t, b));
    CHECK(!HashTableInsert(t, dup));
    CHECK(t.count == 2);
    CHECK(HashTableFind(t, "Server_London") == a);
    CHECK(HashTableFind(t, "Server_Sydney") == b);
    CHECK(HashTableFind(t, "Server_Paris") == nullptr);
    CHECK(HashTableFind(t, "") == nullptr);
    CHECK(HashTableRemove(t, "Server_London"));
    CHECK(!HashTableRemove(t, "Server_London"));
    CHECK(HashTableFind(t, "Server_London") == nullptr);
    CHECK(HashTableFind(t, "Server_Sydney") == b);
    CHECK(t.count == 1);
    HashTableDestroy(t);
    NodeDestroy(a);
    NodeDestroy(b);
    NodeDestroy(dup);
}

void TestHashResize() {
    SECTION("hash table: doubles + rehashes when load factor > 0.75");
    HashTable t;
    HashTableInit(t, 8);
    DynArray<Node*> nodes;
    size_t lastCap = t.capacity;
    int doublings = 0;
    for (int i = 0; i < 1000; ++i) {
        Node* n = NodeCreate("key_" + std::to_string(i), V3(0, 0, 0));
        DynArrayPush(nodes, n);
        HashTableInsert(t, n);
        CHECK(HashTableLoadFactor(t) <= 0.75 + 1e-12);
        if (t.capacity != lastCap) {
            CHECK(t.capacity == lastCap * 2);
            ++doublings;
            lastCap = t.capacity;
        }
    }
    CHECK(doublings >= 7 && t.resizeCount == static_cast<size_t>(doublings));
    bool all = true;
    for (int i = 0; i < 1000; ++i) all = all && HashTableFind(t, "key_" + std::to_string(i)) == nodes.data[i];
    CHECK(all);
    HashTableStats s = HashTableComputeStats(t);
    CHECK(s.count == 1000 && s.usedBuckets + s.emptyBuckets == s.capacity);
    CHECK(s.maxChain >= 1 && s.avgProbesHit >= 1.0);
    HashTableDestroy(t);
    for (int i = 0; i < nodes.size; ++i) NodeDestroy(nodes.data[i]);
    DynArrayFree(nodes);
}

void TestHashWeak() {
    SECTION("hash table: deliberately weak hashes stay correct");
    HashFn fns[3] = {HashWeakConstant, HashWeakFirstChar, HashWeakLength};
    for (int f = 0; f < 3; ++f) {
        HashTable t;
        HashTableInit(t, 8, fns[f]);
        DynArray<Node*> nodes;
        for (int i = 0; i < 400; ++i) {
            Node* n = NodeCreate("srv" + std::to_string(i), V3(0, 0, 0));
            DynArrayPush(nodes, n);
            CHECK(HashTableInsert(t, n));
        }
        bool all = true;
        for (int i = 0; i < 400; ++i)
            all = all && HashTableFind(t, "srv" + std::to_string(i)) == nodes.data[i];
        CHECK(all);
        HashTableStats s = HashTableComputeStats(t);
        if (f == 0) CHECK(s.maxChain == 400);
        CHECK(s.resizeCount > 0);
        for (int i = 0; i < 400; i += 2) CHECK(HashTableRemove(t, "srv" + std::to_string(i)));
        CHECK(t.count == 200 && HashTableFind(t, "srv1") == nodes.data[1] && !HashTableFind(t, "srv0"));
        HashTableDestroy(t);
        for (int i = 0; i < nodes.size; ++i) NodeDestroy(nodes.data[i]);
        DynArrayFree(nodes);
    }
}

void TestHashDifferential() {
    SECTION("hash table: 100,000 random insert/find/delete ops vs std::unordered_map");
    HashTable t;
    HashTableInit(t, 8);
    std::unordered_map<std::string, Node*> ref;
    Rng rng;
    RngSeed(rng, 2024);
    bool agree = true;
    for (int op = 0; op < 100000; ++op) {
        std::string key = "k" + std::to_string(RngInt(rng, 5000));
        uint32_t kind = RngInt(rng, 3);
        if (kind == 0) {
            auto it = ref.find(key);
            Node* n = NodeCreate(key, V3(0, 0, 0));
            bool ins = HashTableInsert(t, n);
            if (it == ref.end()) {
                agree = agree && ins;
                ref[key] = n;
            } else {
                agree = agree && !ins;
                NodeDestroy(n);
            }
        } else if (kind == 1) {
            Node* got = HashTableFind(t, key);
            auto it = ref.find(key);
            agree = agree && (got == (it == ref.end() ? nullptr : it->second));
        } else {
            auto it = ref.find(key);
            Node* victim = it == ref.end() ? nullptr : it->second;
            bool removed = HashTableRemove(t, key);
            agree = agree && (removed == (victim != nullptr));
            if (victim) {
                ref.erase(it);
                NodeDestroy(victim);
            }
        }
        if (t.count != ref.size()) {
            agree = false;
        }
        if (!agree) {
            std::printf("  diverged at op %d\n", op);
            break;
        }
    }
    CHECK(agree);
    for (auto& kv : ref) {
        CHECK(HashTableFind(t, kv.first) == kv.second);
        NodeDestroy(kv.second);
    }
    HashTableDestroy(t);
}
