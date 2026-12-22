#include "btree.h"

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

namespace {

using Entry = pair<int, int>;

vector<Entry> entriesOf(const Node& node) {
    vector<Entry> entries;
    int count = getEntryCount(node);
    entries.reserve(count);
    for (int i = 0; i < count; ++i)
        entries.push_back({node.fields[keyPos(i)], node.fields[refPos(i)]});
    return entries;
}

Node makeNode(int type, const vector<Entry>& entries, int begin, int end) {
    Node node;
    node.fields[0] = type;
    for (int i = begin; i < end; ++i) {
        int slot = i - begin;
        node.fields[keyPos(slot)] = entries[i].first;
        node.fields[refPos(slot)] = entries[i].second;
    }
    return node;
}

bool insertChildAfter(fstream& file, const int path[], int childDepth,
                      int leftChildIndex, int rightChildIndex) {
    if (childDepth <= 0)
        return false;

    const int parentIndex = path[childDepth - 1];
    Node parent, leftChild, rightChild;
    if (!readNode(file, parentIndex, parent) ||
        !readNode(file, leftChildIndex, leftChild) ||
        !readNode(file, rightChildIndex, rightChild) ||
        parent.fields[0] != NON_LEAF_NODE)
        return false;

    vector<Entry> entries = entriesOf(parent);
    int childSlot = -1;
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        if (entries[i].second == leftChildIndex) {
            childSlot = i;
            break;
        }
    }
    if (childSlot == -1)
        return false;

    int leftMax = getMaxKey(leftChild);
    int rightMax = getMaxKey(rightChild);
    if (leftMax == -1 || rightMax == -1 || leftMax >= rightMax)
        return false;

    entries[childSlot].first = leftMax;
    entries.insert(entries.begin() + childSlot + 1, {rightMax, rightChildIndex});

    if (entries.size() <= ORDER) {
        Node updatedParent = makeNode(NON_LEAF_NODE, entries, 0, entries.size());
        if (!writeNode(file, parentIndex, updatedParent))
            return false;
        return propagateMaxKey(file, path, childDepth);
    }

    if (entries.size() != ORDER + 1)
        return false;

    if (parentIndex == ROOT_INDEX) {
        int leftIndex = allocateFreeNode(file);
        int rightIndex = allocateFreeNode(file);
        if (leftIndex == -1 || rightIndex == -1)
            return false;

        Node leftNode = makeNode(NON_LEAF_NODE, entries, 0, 3);
        Node rightNode = makeNode(NON_LEAF_NODE, entries, 3, entries.size());
        if (!writeNode(file, leftIndex, leftNode) ||
            !writeNode(file, rightIndex, rightNode))
            return false;

        Node newRoot;
        newRoot.fields[0] = NON_LEAF_NODE;
        newRoot.fields[keyPos(0)] = getMaxKey(leftNode);
        newRoot.fields[refPos(0)] = leftIndex;
        newRoot.fields[keyPos(1)] = getMaxKey(rightNode);
        newRoot.fields[refPos(1)] = rightIndex;
        return writeNode(file, ROOT_INDEX, newRoot);
    }

    int rightIndex = allocateFreeNode(file);
    if (rightIndex == -1)
        return false;

    Node leftNode = makeNode(NON_LEAF_NODE, entries, 0, 3);
    Node rightNode = makeNode(NON_LEAF_NODE, entries, 3, entries.size());
    if (!writeNode(file, parentIndex, leftNode) ||
        !writeNode(file, rightIndex, rightNode))
        return false;

    return insertChildAfter(file, path, childDepth - 1,
                            parentIndex, rightIndex);
}

int requiredSplitNodes(fstream& file, const int path[], int pathLen) {
    if (pathLen == 1)
        return 2;

    int required = 1;
    for (int depth = pathLen - 2; depth >= 0; --depth) {
        Node ancestor;
        if (!readNode(file, path[depth], ancestor))
            return -1;
        if (ancestor.fields[0] != NON_LEAF_NODE ||
            getEntryCount(ancestor) != ORDER)
            break;
        required += (path[depth] == ROOT_INDEX) ? 2 : 1;
    }
    return required;
}

} // namespace

int splitLeafNode(fstream& file, const int path[], int pathLen,
                  int key, int byteOffset) {
    if (!file.is_open() || path == nullptr || pathLen <= 0 ||
        pathLen > MAX_TREE_HEIGHT || key == -1)
        return -1;

    const int leafIndex = path[pathLen - 1];
    Node leaf;
    if (!readNode(file, leafIndex, leaf) ||
        leaf.fields[0] != LEAF_NODE || getEntryCount(leaf) != ORDER ||
        findKeyIndex(leaf, key) != -1)
        return -1;

    vector<Entry> entries = entriesOf(leaf);
    entries.push_back({key, byteOffset});
    sort(entries.begin(), entries.end());

    int required = requiredSplitNodes(file, path, pathLen);
    if (required < 0 || countFreeNodes(file) < required)
        return -1;

    if (pathLen == 1) {
        int leftIndex = allocateFreeNode(file);
        int rightIndex = allocateFreeNode(file);
        if (leftIndex == -1 || rightIndex == -1)
            return -1;

        Node leftNode = makeNode(LEAF_NODE, entries, 0, 3);
        Node rightNode = makeNode(LEAF_NODE, entries, 3, entries.size());
        if (!writeNode(file, leftIndex, leftNode) ||
            !writeNode(file, rightIndex, rightNode))
            return -1;

        Node root;
        root.fields[0] = NON_LEAF_NODE;
        root.fields[keyPos(0)] = getMaxKey(leftNode);
        root.fields[refPos(0)] = leftIndex;
        root.fields[keyPos(1)] = getMaxKey(rightNode);
        root.fields[refPos(1)] = rightIndex;
        if (!writeNode(file, ROOT_INDEX, root))
            return -1;

        return (key <= getMaxKey(leftNode)) ? leftIndex : rightIndex;
    }

    int rightIndex = allocateFreeNode(file);
    if (rightIndex == -1)
        return -1;

    Node leftNode = makeNode(LEAF_NODE, entries, 0, 3);
    Node rightNode = makeNode(LEAF_NODE, entries, 3, entries.size());
    if (!writeNode(file, leafIndex, leftNode) ||
        !writeNode(file, rightIndex, rightNode) ||
        !insertChildAfter(file, path, pathLen - 1, leafIndex, rightIndex))
        return -1;

    return (key <= getMaxKey(leftNode)) ? leafIndex : rightIndex;
}

