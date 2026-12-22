#include <iostream>
#include <fstream>
#include <string>
#include "btree.h"

using namespace std;

Node makeNode(int flag,
              int k0 = -1, int r0 = -1,
              int k1 = -1, int r1 = -1,
              int k2 = -1, int r2 = -1,
              int k3 = -1, int r3 = -1,
              int k4 = -1, int r4 = -1) {
    Node n;
    n.fields[0] = flag;
    n.fields[1] = k0; n.fields[2] = r0;
    n.fields[3] = k1; n.fields[4] = r1;
    n.fields[5] = k2; n.fields[6] = r2;
    n.fields[7] = k3; n.fields[8] = r3;
    n.fields[9] = k4; n.fields[10] = r4;
    return n;
}

void assertEqual(const string& label, int actual, int expected, int& passed, int& total) {
    total++;
    if (actual == expected) {
        passed++;
        cout << "[PASS] " << label << " = " << actual << "\n";
    } else {
        cout << "[FAIL] " << label << " -> got " << actual
             << ", expected " << expected << "\n";
    }
}

int simpleInsert(fstream& file, int key, int offset) {
    Node root;
    if (!readNode(file, ROOT_INDEX, root))
        return -1;

    if (root.fields[0] == EMPTY_NODE)
        return insertFirstRecord(file, key, offset);

    int path[MAX_TREE_HEIGHT];
    int pathLen = findLeafPath(file, key, path);
    if (pathLen == 0)
        return -1;

    return insertIntoNonFullLeaf(file, path, pathLen, key, offset);
}

int main() {
    int passed = 0, total = 0;

    cout << "Test 1: First 5 PDF Insertions (Empty Tree -> Full Root Leaf)\n";
    string f1 = "test_s3_first5.bin";
    CreateIndexFile(f1, 10);
    {
        fstream file(f1, ios::in | ios::out | ios::binary);

        int path[MAX_TREE_HEIGHT];
        assertEqual("findLeafPath on empty tree", findLeafPath(file, 3, path), 0, passed, total);

        int first5[][2] = {{3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72}};
        for (int i = 0; i < 5; i++) {
            int res = simpleInsert(file, first5[i][0], first5[i][1]);
            assertEqual("Insert(" + to_string(first5[i][0]) + ") node", res, 1, passed, total);
        }

        Node header, root;
        readNode(file, HEADER_INDEX, header);
        readNode(file, ROOT_INDEX, root);
        assertEqual("Node 0 next free pointer", header.fields[1], 2, passed, total);
        assertEqual("Remaining free nodes", countFreeNodes(file), 8, passed, total);
        assertEqual("Root entry count", getEntryCount(root), 5, passed, total);
        assertEqual("Root max key", getMaxKey(root), 24, passed, total);

        int expectedKeys[5] = {3, 7, 10, 14, 24};
        int expectedRefs[5] = {12, 24, 48, 72, 60};
        for (int i = 0; i < 5; i++) {
            assertEqual("Root key[" + to_string(i) + "]", root.fields[keyPos(i)], expectedKeys[i], passed, total);
            assertEqual("Root ref[" + to_string(i) + "]", root.fields[refPos(i)], expectedRefs[i], passed, total);
        }

        assertEqual("Reject duplicate key (10)", simpleInsert(file, 10, 999), -1, passed, total);
        assertEqual("Reject insert on full leaf (19)", simpleInsert(file, 19, 84), -1, passed, total);

        file.close();
    }
    DisplayIndexFileContent(f1);
    assertEqual("SearchARecord(14)", SearchARecord(f1, 14), 72, passed, total);
    assertEqual("SearchARecord(24)", SearchARecord(f1, 24), 60, passed, total);

    cout << "\nTest 2: 2-Level Tree - Insert(30, 196) & propagateMaxKey (24 -> 30 in Node 1)\n";
    string f2 = "test_s3_propagate2.bin";
    CreateIndexFile(f2, 10);
    {
        fstream file(f2, ios::in | ios::out | ios::binary);
        writeNode(file, 0, makeNode(EMPTY_NODE, 4));
        writeNode(file, 1, makeNode(NON_LEAF_NODE, 10, 2, 24, 3));
        writeNode(file, 2, makeNode(LEAF_NODE, 3, 12, 7, 24, 10, 48));
        writeNode(file, 3, makeNode(LEAF_NODE, 14, 72, 19, 84, 24, 60));

        int path[MAX_TREE_HEIGHT];
        int pathLen = findLeafPath(file, 30, path);
        assertEqual("Path length for key 30", pathLen, 2, passed, total);
        assertEqual("path[0] for key 30", path[0], 1, passed, total);
        assertEqual("path[1] for key 30", path[1], 3, passed, total);

        int insertedNode = insertIntoNonFullLeaf(file, path, pathLen, 30, 196);
        assertEqual("Insert(30, 196) leaf node", insertedNode, 3, passed, total);

        Node root, leaf3;
        readNode(file, 1, root);
        readNode(file, 3, leaf3);
        assertEqual("Node 1 updated max key (24 -> 30)", root.fields[keyPos(1)], 30, passed, total);
        assertEqual("Node 3 entry count", getEntryCount(leaf3), 4, passed, total);
        assertEqual("Node 3 max key", getMaxKey(leaf3), 30, passed, total);

        int res15 = simpleInsert(file, 15, 108);
        assertEqual("Insert(15, 108) leaf node", res15, 3, passed, total);

        readNode(file, 1, root);
        readNode(file, 3, leaf3);
        assertEqual("Node 1 max key stays 30", root.fields[keyPos(1)], 30, passed, total);
        assertEqual("Node 3 key[1] is 15", leaf3.fields[keyPos(1)], 15, passed, total);
        assertEqual("Node 3 entry count is 5", getEntryCount(leaf3), 5, passed, total);

        assertEqual("Reject duplicate key (30)", simpleInsert(file, 30, 500), -1, passed, total);

        file.close();
    }
    DisplayIndexFileContent(f2);
    assertEqual("SearchARecord(30)", SearchARecord(f2, 30), 196, passed, total);
    assertEqual("SearchARecord(15)", SearchARecord(f2, 15), 108, passed, total);

    cout << "\nTest 3: 3-Level Tree - Cascading Max Key Propagation\n";
    string f3 = "test_s3_propagate3.bin";
    CreateIndexFile(f3, 10);
    {
        fstream file(f3, ios::in | ios::out | ios::binary);
        writeNode(file, 0, makeNode(EMPTY_NODE));
        writeNode(file, 1, makeNode(NON_LEAF_NODE, 10, 8, 30, 9));
        writeNode(file, 2, makeNode(LEAF_NODE, 0, 276, 1, 120, 2, 144));
        writeNode(file, 3, makeNode(LEAF_NODE, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108));
        writeNode(file, 4, makeNode(LEAF_NODE, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48));
        writeNode(file, 5, makeNode(LEAF_NODE, 16, 264, 17, 240, 18, 252));
        writeNode(file, 6, makeNode(LEAF_NODE, 19, 84, 24, 60, 30, 196));
        writeNode(file, 7, makeNode(LEAF_NODE, 3, 12, 4, 192, 5, 132));
        writeNode(file, 8, makeNode(NON_LEAF_NODE, 2, 2, 5, 7, 10, 4));
        writeNode(file, 9, makeNode(NON_LEAF_NODE, 15, 3, 18, 5, 30, 6));

        int path[MAX_TREE_HEIGHT];
        int pathLen = findLeafPath(file, 35, path);
        assertEqual("3-level path length for 35", pathLen, 3, passed, total);
        assertEqual("path[0]", path[0], 1, passed, total);
        assertEqual("path[1]", path[1], 9, passed, total);
        assertEqual("path[2]", path[2], 6, passed, total);

        int res35 = insertIntoNonFullLeaf(file, path, pathLen, 35, 300);
        assertEqual("Insert(35, 300) leaf node", res35, 6, passed, total);

        Node n1, n9, n6;
        readNode(file, 1, n1);
        readNode(file, 9, n9);
        readNode(file, 6, n6);
        assertEqual("Node 6 max key updated to 35", getMaxKey(n6), 35, passed, total);
        assertEqual("Node 9 max key updated to 35", n9.fields[keyPos(2)], 35, passed, total);
        assertEqual("Node 1 (Root) max key updated to 35", n1.fields[keyPos(1)], 35, passed, total);

        file.close();
    }
    assertEqual("SearchARecord(35)", SearchARecord(f3, 35), 300, passed, total);

    cout << "\nSummary: " << passed << " / " << total << " tests passed.\n";
    return 0;
}