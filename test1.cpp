#include <iostream>
#include <fstream>
#include <string>
#include "btree.h"

using namespace std;

void printRawFileForTest(string filename) {
    fstream file(filename, ios::in | ios::binary);
    if (!file.is_open()) {
        cout << "Failed to open file.\n";
        return;
    }

    int total = getNodeCount(file);
    cout << "Total nodes: " << total << " | Free nodes: " << countFreeNodes(file) << "\n";
    for (int i = 0; i < total; i++) {
        Node n;
        readNode(file, i, n);
        cout << "Node " << i << ": ";
        for (int j = 0; j < NODE_INTS; j++) {
            cout << n.fields[j];
            if (j < NODE_INTS - 1) cout << " | ";
        }
        cout << "\n";
    }
    file.close();
}

int main() {
    string fileName = "index.bin";

    CreateIndexFile(fileName, 10);
    cout << "After CreateIndexFile(10) \n";
    printRawFileForTest(fileName);

    fstream file(fileName, ios::in | ios::out | ios::binary);
    if (!file.is_open()) {
        cout << "Could not open file for read/write.\n";
        return 1;
    }

    int n1 = allocateFreeNode(file);
    cout << "\nAllocated: " << n1 << " | Remaining free: " << countFreeNodes(file) << "\n";

    Node rootSample;
    rootSample.fields[0] = LEAF_NODE;
    rootSample.fields[keyPos(0)] = 3;
    rootSample.fields[refPos(0)] = 12;
    writeNode(file, n1, rootSample);

    Node checkNode;
    readNode(file, n1, checkNode);
    cout << "Check Node 1 -> flag: " << checkNode.fields[0]
         << ", key0: " << checkNode.fields[keyPos(0)]
         << ", ref0: " << checkNode.fields[refPos(0)] << "\n";

    cout << "\nAllocating remaining nodes: ";
    while (true) {
        int idx = allocateFreeNode(file);
        if (idx == -1) {
            cout << "Returned -1 (no free nodes left!)\n";
            break;
        }
        cout << idx << " ";
    }
    file.close();

    cout << "\nAfter Allocating All Free Nodes\n";
    printRawFileForTest(fileName);

    return 0;
}