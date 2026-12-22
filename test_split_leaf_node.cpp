#include "btree.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <utility>
#include <vector>

using Entry = pair<int, int>;

Node makeLeaf(const vector<Entry>& entries) {
    Node node;
    node.fields[0] = LEAF_NODE;
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        node.fields[keyPos(i)] = entries[i].first;
        node.fields[refPos(i)] = entries[i].second;
    }
    return node;
}

Node makeInternal(const vector<Entry>& entries) {
    Node node;
    node.fields[0] = NON_LEAF_NODE;
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        node.fields[keyPos(i)] = entries[i].first;
        node.fields[refPos(i)] = entries[i].second;
    }
    return node;
}

void initializeFile(const string& filename, int nodeCount,
                    const vector<int>& usedNodes) {
    CreateIndexFile(filename, nodeCount);
    fstream file(filename, ios::in | ios::out | ios::binary);
    assert(file.is_open());

    int firstFreeNode = -1;
    for (int index = nodeCount - 1; index > HEADER_INDEX; --index) {
        bool used = false;
        for (int usedIndex : usedNodes) {
            if (usedIndex == index) {
                used = true;
                break;
            }
        }

        if (!used) {
            Node freeNode;
            freeNode.fields[0] = EMPTY_NODE;
            freeNode.fields[1] = firstFreeNode;
            assert(writeNode(file, index, freeNode));
            firstFreeNode = index;
        }
    }

    Node header;
    header.fields[0] = EMPTY_NODE;
    header.fields[1] = firstFreeNode;
    assert(writeNode(file, HEADER_INDEX, header));
    file.close();
}

void checkNode(fstream& file, int index, int expectedType,
               const vector<Entry>& expectedEntries) {
    Node node;
    assert(readNode(file, index, node));
    assert(node.fields[0] == expectedType);
    assert(getEntryCount(node) == static_cast<int>(expectedEntries.size()));

    for (int i = 0; i < static_cast<int>(expectedEntries.size()); ++i) {
        assert(node.fields[keyPos(i)] == expectedEntries[i].first);
        assert(node.fields[refPos(i)] == expectedEntries[i].second);
    }

    for (int i = static_cast<int>(expectedEntries.size()); i < ORDER; ++i) {
        assert(node.fields[keyPos(i)] == -1);
        assert(node.fields[refPos(i)] == -1);
    }
}

void testRootLeafSplit() {
    const string filename = "test_split_root_leaf.bin";
    initializeFile(filename, 10, {ROOT_INDEX});

    fstream file(filename, ios::in | ios::out | ios::binary);
    assert(file.is_open());
    assert(writeNode(file, ROOT_INDEX, makeLeaf({
        {3, 12}, {7, 24}, {10, 48}, {14, 72}, {24, 60}
    })));

    const int path[] = {ROOT_INDEX};
    int result = splitLeafNode(file, path, 1, 19, 84);

    assert(result == 3);
    checkNode(file, ROOT_INDEX, NON_LEAF_NODE, {{10, 2}, {24, 3}});
    checkNode(file, 2, LEAF_NODE, {{3, 12}, {7, 24}, {10, 48}});
    checkNode(file, 3, LEAF_NODE, {{14, 72}, {19, 84}, {24, 60}});

    Node header;
    assert(readNode(file, HEADER_INDEX, header));
    assert(header.fields[1] == 4);
    file.close();
    assert(std::remove(filename.c_str()) == 0);
    cout << "PASS: full root leaf splits into two leaves.\n";
}

void testNonRootLeafSplit() {
    const string filename = "test_split_non_root_leaf.bin";
    initializeFile(filename, 10, {ROOT_INDEX, 2, 3});

    fstream file(filename, ios::in | ios::out | ios::binary);
    assert(file.is_open());
    assert(writeNode(file, ROOT_INDEX, makeInternal({{10, 2}, {24, 3}})));
    assert(writeNode(file, 2, makeLeaf({
        {1, 120}, {3, 12}, {5, 132}, {7, 24}, {10, 48}
    })));
    assert(writeNode(file, 3, makeLeaf({{14, 72}, {19, 84}, {24, 60}})));

    const int path[] = {ROOT_INDEX, 2};
    int result = splitLeafNode(file, path, 2, 2, 144);

    assert(result == 2);
    checkNode(file, 2, LEAF_NODE, {{1, 120}, {2, 144}, {3, 12}});
    checkNode(file, 4, LEAF_NODE, {{5, 132}, {7, 24}, {10, 48}});
    checkNode(file, ROOT_INDEX, NON_LEAF_NODE,
              {{3, 2}, {10, 4}, {24, 3}});

    Node header;
    assert(readNode(file, HEADER_INDEX, header));
    assert(header.fields[1] == 5);
    file.close();
    assert(std::remove(filename.c_str()) == 0);
    cout << "PASS: non-root leaf split updates its parent.\n";
}

void testSplitThatOverflowsRoot() {
    const string filename = "test_split_cascading_root.bin";
    initializeFile(filename, 10, {ROOT_INDEX, 2, 3, 4, 5, 6});

    fstream file(filename, ios::in | ios::out | ios::binary);
    assert(file.is_open());
    assert(writeNode(file, ROOT_INDEX, makeInternal({
        {10, 2}, {20, 3}, {30, 4}, {40, 5}, {50, 6}
    })));
    assert(writeNode(file, 2, makeLeaf({
        {1, 120}, {3, 12}, {5, 132}, {7, 24}, {10, 48}
    })));
    assert(writeNode(file, 3, makeLeaf({{20, 200}})));
    assert(writeNode(file, 4, makeLeaf({{30, 300}})));
    assert(writeNode(file, 5, makeLeaf({{40, 400}})));
    assert(writeNode(file, 6, makeLeaf({{50, 500}})));

    const int path[] = {ROOT_INDEX, 2};
    int result = splitLeafNode(file, path, 2, 2, 144);

    assert(result == 2);
    checkNode(file, 2, LEAF_NODE, {{1, 120}, {2, 144}, {3, 12}});
    checkNode(file, 7, LEAF_NODE, {{5, 132}, {7, 24}, {10, 48}});
    checkNode(file, 8, NON_LEAF_NODE, {{3, 2}, {10, 7}, {20, 3}});
    checkNode(file, 9, NON_LEAF_NODE, {{30, 4}, {40, 5}, {50, 6}});
    checkNode(file, ROOT_INDEX, NON_LEAF_NODE, {{20, 8}, {50, 9}});

    Node header;
    assert(readNode(file, HEADER_INDEX, header));
    assert(header.fields[1] == -1);
    file.close();
    assert(std::remove(filename.c_str()) == 0);
    cout << "PASS: leaf split propagates and splits a full root.\n";
}

void testSplitWithoutFreeNodes() {
    const string filename = "test_split_no_free_nodes.bin";
    initializeFile(filename, 2, {ROOT_INDEX});

    fstream file(filename, ios::in | ios::out | ios::binary);
    assert(file.is_open());
    Node fullRoot = makeLeaf({
        {3, 12}, {7, 24}, {10, 48}, {14, 72}, {24, 60}
    });
    assert(writeNode(file, ROOT_INDEX, fullRoot));

    const int path[] = {ROOT_INDEX};
    int result = splitLeafNode(file, path, 1, 19, 84);

    assert(result == -1);
    checkNode(file, ROOT_INDEX, LEAF_NODE,
              {{3, 12}, {7, 24}, {10, 48}, {14, 72}, {24, 60}});
    file.close();
    assert(std::remove(filename.c_str()) == 0);
    cout << "PASS: split fails without changing the full leaf when space is exhausted.\n";
}

int main() {
    testRootLeafSplit();
    testNonRootLeafSplit();
    testSplitThatOverflowsRoot();
    testSplitWithoutFreeNodes();
    cout << "All splitLeafNode tests passed.\n";
    return 0;
}
