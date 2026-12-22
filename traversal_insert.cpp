#include "btree.h"

int getEntryCount(const Node& node) {
    if (node.fields[0] == EMPTY_NODE)
        return 0;

    int count = 0;
    while (count < ORDER && node.fields[keyPos(count)] != -1) {
        count++;
    }
    return count;
}

int getMaxKey(const Node& node) {
    int count = getEntryCount(node);
    if (count == 0)
        return -1;

    return node.fields[keyPos(count - 1)];
}

int findKeyIndex(const Node& node, int key) {
    if (key == -1)
        return -1;

    int count = getEntryCount(node);
    for (int i = 0; i < count; i++) {
        if (node.fields[keyPos(i)] == key)
            return i;
    }
    return -1;
}

int findChildSlot(const Node& parent, int childNodeIdx) {
    if (parent.fields[0] != NON_LEAF_NODE)
        return -1;

    int count = getEntryCount(parent);
    for (int i = 0; i < count; i++) {
        if (parent.fields[refPos(i)] == childNodeIdx)
            return i;
    }
    return -1;
}

bool insertEntrySorted(Node& node, int key, int ref) {
    if (key == -1)
        return false;

    if (node.fields[0] != LEAF_NODE && node.fields[0] != NON_LEAF_NODE)
        return false;

    int count = getEntryCount(node);
    if (count >= ORDER)
        return false;

    if (findKeyIndex(node, key) != -1)
        return false;

    int pos = count;
    for (int i = 0; i < count; i++) {
        if (key < node.fields[keyPos(i)]) {
            pos = i;
            break;
        }
    }

    for (int i = count; i > pos; i--) {
        node.fields[keyPos(i)] = node.fields[keyPos(i - 1)];
        node.fields[refPos(i)] = node.fields[refPos(i - 1)];
    }

    node.fields[keyPos(pos)] = key;
    node.fields[refPos(pos)] = ref;
    return true;
}

int findLeafPath(fstream& file, int key, int path[], int maxDepth) {
    if (!file.is_open() || maxDepth <= 0 || key == -1)
        return 0;

    int totalNodes = getNodeCount(file);
    if (totalNodes <= ROOT_INDEX)
        return 0;

    int currentIdx = ROOT_INDEX;
    int pathLen = 0;

    while (pathLen < maxDepth && pathLen < totalNodes) {
        Node current;
        if (!readNode(file, currentIdx, current))
            return 0;

        int nodeType = current.fields[0];

        if (nodeType == EMPTY_NODE)
            return 0;

        path[pathLen++] = currentIdx;

        if (nodeType == LEAF_NODE)
            return pathLen;

        if (nodeType == NON_LEAF_NODE) {
            int count = getEntryCount(current);
            if (count == 0)
                return 0;

            int nextChild = current.fields[refPos(count - 1)];
            for (int i = 0; i < count; i++) {
                if (key <= current.fields[keyPos(i)]) {
                    nextChild = current.fields[refPos(i)];
                    break;
                }
            }

            if (nextChild <= HEADER_INDEX || nextChild >= totalNodes)
                return 0;

            currentIdx = nextChild;
        } else {
            return 0;
        }
    }

    return 0;
}

bool propagateMaxKey(fstream& file, const int path[], int pathLen) {
    if (!file.is_open() || pathLen <= 0)
        return false;

    if (pathLen == 1)
        return true;

    for (int level = pathLen - 1; level >= 1; level--) {
        int childIdx = path[level];
        int parentIdx = path[level - 1];

        Node childNode, parentNode;
        if (!readNode(file, childIdx, childNode) || !readNode(file, parentIdx, parentNode))
            return false;

        int childMax = getMaxKey(childNode);
        if (childMax == -1)
            return false;

        int slot = findChildSlot(parentNode, childIdx);
        if (slot == -1)
            return false;

        if (parentNode.fields[keyPos(slot)] == childMax)
            break;

        parentNode.fields[keyPos(slot)] = childMax;
        if (!writeNode(file, parentIdx, parentNode))
            return false;
    }

    return true;
}

int insertFirstRecord(fstream& file, int key, int byteOffset) {
    if (!file.is_open() || key == -1)
        return -1;

    Node rootCheck;
    if (!readNode(file, ROOT_INDEX, rootCheck))
        return -1;

    if (rootCheck.fields[0] != EMPTY_NODE)
        return -1;

    int rootIdx = allocateFreeNode(file);
    if (rootIdx == -1)
        return -1;

    Node root;
    root.fields[0] = LEAF_NODE;
    if (!insertEntrySorted(root, key, byteOffset))
        return -1;

    if (!writeNode(file, rootIdx, root))
        return -1;

    return rootIdx;
}

int insertIntoNonFullLeaf(fstream& file, const int path[], int pathLen, int key, int byteOffset) {
    if (!file.is_open() || pathLen <= 0 || key == -1)
        return -1;

    int leafIdx = path[pathLen - 1];
    Node leaf;
    if (!readNode(file, leafIdx, leaf))
        return -1;

    if (leaf.fields[0] != LEAF_NODE)
        return -1;

    if (getEntryCount(leaf) >= ORDER)
        return -1;

    if (!insertEntrySorted(leaf, key, byteOffset))
        return -1;

    if (!writeNode(file, leafIdx, leaf))
        return -1;

    if (!propagateMaxKey(file, path, pathLen))
        return -1;

    return leafIdx;
}