#include "btree.h"

bool hasEnoughFreeNodesForSplit(fstream& file, const int path[], int pathLen) {
    int needed = 0;

    if (pathLen == 1) {
        needed = 2;
    } else {
        needed = 1;

        for (int i = pathLen - 2; i >= 0; i--) {
            Node parent;
            if (!readNode(file, path[i], parent))
                return false;

            if (getEntryCount(parent) < ORDER)
                break;

            if (path[i] == ROOT_INDEX)
                needed += 2;
            else
                needed += 1;
        }
    }

    return countFreeNodes(file) >= needed;
}

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset) {
    if (Key == -1)
        return -1;

    fstream file(filename, ios::in | ios::out | ios::binary);
    if (!file.is_open())
        return -1;

    Node root;
    if (!readNode(file, ROOT_INDEX, root)) {
        file.close();
        return -1;
    }

    if (root.fields[0] == EMPTY_NODE) {
        int insertedNode = insertFirstRecord(file, Key, ByteOffset);
        file.close();
        return insertedNode;
    }

    int path[MAX_TREE_HEIGHT];
    int pathLen = findLeafPath(file, Key, path);
    if (pathLen == 0) {
        file.close();
        return -1;
    }

    int leafIndex = path[pathLen - 1];
    Node leaf;
    if (!readNode(file, leafIndex, leaf)) {
        file.close();
        return -1;
    }

    if (findKeyIndex(leaf, Key) != -1) {
        file.close();
        return -1;
    }

    if (getEntryCount(leaf) < ORDER) {
        int insertedNode = insertIntoNonFullLeaf(file, path, pathLen, Key, ByteOffset);
        file.close();
        return insertedNode;
    }

    int redistributedNode = tryRedistribute(file, path, pathLen, Key, ByteOffset);
    if (redistributedNode != -1) {
        file.close();
        return redistributedNode;
    }

    if (!hasEnoughFreeNodesForSplit(file, path, pathLen)) {
        file.close();
        return -1;
    }

    int splitNode = splitLeafNode(file, path, pathLen, Key, ByteOffset);
    file.close();
    return splitNode;
}
