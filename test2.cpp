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

void checkSearch(const string& filename, int key, int expected, int& passed, int& total) {
    total++;
    int actual = SearchARecord(filename, key);
    if (actual == expected) {
        passed++;
        cout << "[PASS] Search(" << key << ") = " << actual << "\n";
    } else {
        cout << "[FAIL] Search(" << key << ") -> got " << actual
             << ", expected " << expected << "\n";
    }
}

int main() {
    int passed = 0, total = 0;

    string emptyFile = "test_empty.bin";
    CreateIndexFile(emptyFile, 10);
    cout << "Test 1: Empty Tree \n";
    DisplayIndexFileContent(emptyFile);
    checkSearch(emptyFile, 3, -1, passed, total);
    checkSearch(emptyFile, 0, -1, passed, total);

    cout << "\nTest 2: Non-existent File \n";
    checkSearch("does_not_exist.bin", 10, -1, passed, total);

    string leafFile = "test_leaf.bin";
    CreateIndexFile(leafFile, 10);
    {
        fstream f(leafFile, ios::in | ios::out | ios::binary);
        writeNode(f, 0, makeNode(EMPTY_NODE, 2));
        writeNode(f, 1, makeNode(LEAF_NODE, 3, 12, 7, 24, 10, 48, 14, 72, 24, 60));
        f.close();
    }
    cout << "\nTest 3: Single Leaf Root \n";
    DisplayIndexFileContent(leafFile);
    checkSearch(leafFile, 3, 12, passed, total);
    checkSearch(leafFile, 10, 48, passed, total);
    checkSearch(leafFile, 24, 60, passed, total);
    checkSearch(leafFile, 1, -1, passed, total);
    checkSearch(leafFile, 12, -1, passed, total);
    checkSearch(leafFile, 99, -1, passed, total);

    string fullFile = "test_full.bin";
    CreateIndexFile(fullFile, 10);
    {
        fstream f(fullFile, ios::in | ios::out | ios::binary);
        writeNode(f, 0, makeNode(EMPTY_NODE));
        writeNode(f, 1, makeNode(NON_LEAF_NODE, 10, 8, 30, 9));
        writeNode(f, 2, makeNode(LEAF_NODE, 0, 276, 1, 120, 2, 144));
        writeNode(f, 3, makeNode(LEAF_NODE, 11, 204, 12, 216, 13, 228, 14, 72, 15, 108));
        writeNode(f, 4, makeNode(LEAF_NODE, 6, 180, 7, 24, 8, 156, 9, 168, 10, 48));
        writeNode(f, 5, makeNode(LEAF_NODE, 16, 264, 17, 240, 18, 252));
        writeNode(f, 6, makeNode(LEAF_NODE, 19, 84, 24, 60, 30, 196));
        writeNode(f, 7, makeNode(LEAF_NODE, 3, 12, 4, 192, 5, 132));
        writeNode(f, 8, makeNode(NON_LEAF_NODE, 2, 2, 5, 7, 10, 4));
        writeNode(f, 9, makeNode(NON_LEAF_NODE, 15, 3, 18, 5, 30, 6));
        f.close();
    }
    cout << "\nTest 4: Full 3-Level Tree \n";
    DisplayIndexFileContent(fullFile);

    int existing[][2] = {
        {0, 276}, {1, 120}, {2, 144},
        {3, 12}, {4, 192}, {5, 132},
        {6, 180}, {7, 24}, {8, 156}, {9, 168}, {10, 48},
        {11, 204}, {12, 216}, {13, 228}, {14, 72}, {15, 108},
        {16, 264}, {17, 240}, {18, 252},
        {19, 84}, {24, 60}, {30, 196}
    };
    for (int i = 0; i < 22; i++) {
        checkSearch(fullFile, existing[i][0], existing[i][1], passed, total);
    }

    checkSearch(fullFile, -1, -1, passed, total);
    checkSearch(fullFile, -5, -1, passed, total);
    checkSearch(fullFile, 20, -1, passed, total);
    checkSearch(fullFile, 25, -1, passed, total);
    checkSearch(fullFile, 31, -1, passed, total);

    cout << "\nSummary: " << passed << " / " << total << " tests passed.\n";
    return 0;
}