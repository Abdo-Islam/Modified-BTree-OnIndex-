#include <iostream>
#include <fstream>
#include <cstdio>
#include <string>
#include "btree.h"

using namespace std;

int passedTests = 0;
int totalTests = 0;

void checkEqual(const string& label, int actual, int expected) {
    totalTests++;
    if (actual == expected) {
        passedTests++;
    } else {
        cout << "[FAIL] " << label << ": got " << actual
             << ", expected " << expected << "\n";
    }
}

void checkNodeExact(const string& filename, int nodeIndex, const int expected[NODE_INTS],
                    const string& stepName) {
    fstream file(filename, ios::in | ios::binary);
    Node actual;
    bool ok = file.is_open() && readNode(file, nodeIndex, actual);
    file.close();

    totalTests++;
    if (!ok) {
        cout << "[FAIL] " << stepName << " - could not read Node " << nodeIndex << "\n";
        return;
    }

    bool match = true;
    for (int i = 0; i < NODE_INTS; i++) {
        if (actual.fields[i] != expected[i]) {
            match = false;
            break;
        }
    }

    if (match) {
        passedTests++;
    } else {
        cout << "[FAIL] " << stepName << " - Node " << nodeIndex << " mismatch!\n";
        cout << "  Actual:   ";
        for (int i = 0; i < NODE_INTS; i++) cout << actual.fields[i] << " ";
        cout << "\n  Expected: ";
        for (int i = 0; i < NODE_INTS; i++) cout << expected[i] << " ";
        cout << "\n";
    }
}

void checkAllNodes(const string& filename, const int expected[][NODE_INTS],
                   int nodeCount, const string& stepName) {
    for (int i = 0; i < nodeCount; i++) {
        checkNodeExact(filename, i, expected[i], stepName);
    }
}

void testFullPdf22Insertions() {
    cout << "\n=== Test 1: All 22 PDF Insertions (Pages 1 to 9) ===\n";
    string filename = "test_pdf_22.bin";
    CreateIndexFile(filename, 10);

    int records[22][2] = {
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72},
        {19, 84},
        {30, 196}, {15, 108}, {1, 120}, {5, 132},
        {2, 144},
        {8, 156}, {9, 168},
        {6, 180},
        {4, 192},
        {11, 204},
        {12, 216}, {13, 228}, {17, 240}, {18, 252},
        {16, 264},
        {0, 276}
    };

    int expectedNodes[22] = {
        1, 1, 1, 1, 1,
        3,
        3, 3, 2, 2,
        2,
        4, 4,
        4,
        2,
        3,
        3, 3, 5, 5,
        5,
        2
    };

    for (int i = 0; i < 22; i++) {
        int res = InsertNewRecordAtIndex(filename, records[i][0], records[i][1]);
        checkEqual("Insert(" + to_string(records[i][0]) + ")", res, expectedNodes[i]);

        if (i == 13) {
            int page5[10][NODE_INTS] = {
                {-1,  5,  -1, -1,  -1, -1,  -1, -1,  -1, -1, -1},
                { 1,  5,   2, 10,   4, 30,   3, -1,  -1, -1, -1},
                { 0,  1, 120,  2, 144,  3,  12,  5, 132, -1, -1},
                { 0, 14,  72, 15, 108, 19,  84, 24,  60, 30, 196},
                { 0,  6, 180,  7,  24,  8, 156,  9, 168, 10, 48},
                {-1,  6,  -1, -1,  -1, -1,  -1, -1,  -1, -1, -1},
                {-1,  7,  -1, -1,  -1, -1,  -1, -1,  -1, -1, -1},
                {-1,  8,  -1, -1,  -1, -1,  -1, -1,  -1, -1, -1},
                {-1,  9,  -1, -1,  -1, -1,  -1, -1,  -1, -1, -1},
                {-1, -1,  -1, -1,  -1, -1,  -1, -1,  -1, -1, -1}
            };
            checkAllNodes(filename, page5, 10, "PDF Page 5 (after redistribution of 6)");
        }
    }

    int page9[10][NODE_INTS] = {
        {-1, -1,  -1, -1,  -1, -1,  -1, -1,  -1, -1,  -1},
        { 1, 10,   8, 30,   9, -1,  -1, -1,  -1, -1,  -1},
        { 0,  0, 276,  1, 120,  2, 144, -1,  -1, -1,  -1},
        { 0, 11, 204, 12, 216, 13, 228, 14,  72, 15, 108},
        { 0,  6, 180,  7,  24,  8, 156,  9, 168, 10,  48},
        { 0, 16, 264, 17, 240, 18, 252, -1,  -1, -1,  -1},
        { 0, 19,  84, 24,  60, 30, 196, -1,  -1, -1,  -1},
        { 0,  3,  12,  4, 192,  5, 132, -1,  -1, -1,  -1},
        { 1,  2,   2,  5,   7, 10,   4, -1,  -1, -1,  -1},
        { 1, 15,   3, 18,   5, 30,   6, -1,  -1, -1,  -1}
    };
    checkAllNodes(filename, page9, 10, "PDF Page 9 (final after 0, 276 cascading root split)");

    for (int i = 0; i < 22; i++) {
        int found = SearchARecord(filename, records[i][0]);
        checkEqual("Search(" + to_string(records[i][0]) + ")", found, records[i][1]);
    }

    checkEqual("Search missing key 20", SearchARecord(filename, 20), -1);
    checkEqual("Search missing key 99", SearchARecord(filename, 99), -1);
    checkEqual("Reject duplicate key 10", InsertNewRecordAtIndex(filename, 10, 999), -1);

    remove(filename.c_str());
    cout << "Finished Test 1.\n";
}

void testFileFullReturnsMinusOneWithoutCorruption() {
    cout << "\n=== Test 2: Full File / Not Enough Free Nodes Returns -1 ===\n";

    string fSmall = "test_full_small.bin";
    CreateIndexFile(fSmall, 2);
    checkEqual("Small insert 10", InsertNewRecordAtIndex(fSmall, 10, 100), 1);
    checkEqual("Small insert 20", InsertNewRecordAtIndex(fSmall, 20, 200), 1);
    checkEqual("Small insert 30", InsertNewRecordAtIndex(fSmall, 30, 300), 1);
    checkEqual("Small insert 40", InsertNewRecordAtIndex(fSmall, 40, 400), 1);
    checkEqual("Small insert 50", InsertNewRecordAtIndex(fSmall, 50, 500), 1);

    checkEqual("Small insert 60 fails (-1)", InsertNewRecordAtIndex(fSmall, 60, 600), -1);

    int expectedSmall[2][NODE_INTS] = {
        {-1, -1,  -1, -1,  -1, -1,  -1, -1,  -1, -1,  -1},
        { 0, 10, 100, 20, 200, 30, 300, 40, 400, 50, 500}
    };
    checkAllNodes(fSmall, expectedSmall, 2, "Small file unchanged after failed root split");
    remove(fSmall.c_str());

    string fAlmostFull = "test_almost_full.bin";
    CreateIndexFile(fAlmostFull, 9);
    int records[21][2] = {
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72},
        {19, 84}, {30, 196}, {15, 108}, {1, 120}, {5, 132},
        {2, 144}, {8, 156}, {9, 168}, {6, 180}, {4, 192},
        {11, 204}, {12, 216}, {13, 228}, {17, 240}, {18, 252},
        {16, 264}
    };
    for (int i = 0; i < 21; i++) {
        int res = InsertNewRecordAtIndex(fAlmostFull, records[i][0], records[i][1]);
        checkEqual("9-node insert " + to_string(records[i][0]) + " succeeds", res != -1, 1);
    }

    Node before[9];
    {
        fstream f(fAlmostFull, ios::in | ios::binary);
        for (int i = 0; i < 9; i++) readNode(f, i, before[i]);
        f.close();
    }

    checkEqual("Cascading split with only 2 of 3 free nodes returns -1",
               InsertNewRecordAtIndex(fAlmostFull, 0, 276), -1);

    for (int i = 0; i < 9; i++) {
        checkNodeExact(fAlmostFull, i, before[i].fields,
                       "9-node file unchanged after failed cascading split");
    }
    remove(fAlmostFull.c_str());
    cout << "Finished Test 2.\n";
}

void testHeight3NonRootNonLeafSplit() {
    cout << "\n=== Test 3: Height 3 Non-Root Non-Leaf Cascading Split ===\n";
    string filename = "test_height3.bin";
    CreateIndexFile(filename, 25);

    for (int k = 1; k <= 50; k++) {
        int res = InsertNewRecordAtIndex(filename, k, k * 10);
        checkEqual("Height3 insert " + to_string(k) + " succeeds", res != -1, 1);
    }

    {
        fstream f(filename, ios::in | ios::binary);
        Node root;
        readNode(f, ROOT_INDEX, root);
        f.close();
        checkEqual("Root is non-leaf", root.fields[0], NON_LEAF_NODE);
        checkEqual("Root has >= 3 children (non-root internal split happened)",
                   getEntryCount(root) >= 3, 1);
    }

    for (int k = 1; k <= 50; k++) {
        checkEqual("Height3 search " + to_string(k), SearchARecord(filename, k), k * 10);
    }
    checkEqual("Height3 search missing 51", SearchARecord(filename, 51), -1);

    remove(filename.c_str());
    cout << "Finished Test 3.\n";
}

int main() {
    testFullPdf22Insertions();
    testFileFullReturnsMinusOneWithoutCorruption();
    testHeight3NonRootNonLeafSplit();

    cout << "\n========================================\n";
    cout << "Integration Summary: " << passedTests << " / " << totalTests << " checks passed.\n";
    cout << "========================================\n";
    return (passedTests == totalTests) ? 0 : 1;
}
