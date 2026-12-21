#include "btree.h"
#include <iostream>

using namespace std;

void DisplayIndexFileContent(string filename) {
    fstream file(filename, ios::in | ios::binary);
    if (!file.is_open()) {
        cerr << "Error: Could not open file " << filename << ".\n";
        return;
    }

    int totalNodes = getNodeCount(file);
    if (totalNodes == 0) {
        cout << "Index file is empty.\n";
        file.close();
        return;
    }

    for (int i = 0; i < totalNodes; i++) {
        Node node;
        if (!readNode(file, i, node)) {
            cerr << "Error: Failed to read node " << i << ".\n";
            break;
        }

        cout << "Node " << i << ": ";
        for (int j = 0; j < NODE_INTS; j++) {
            cout << node.fields[j];
            if (j < NODE_INTS - 1)
                cout << " | ";
        }
        cout << "\n";
    }

    file.close();
}

int SearchARecord(string filename, int RecordID) {
    if (RecordID == -1)
        return -1;

    fstream file(filename, ios::in | ios::binary);
    if (!file.is_open())
        return -1;

    int totalNodes = getNodeCount(file);
    if (totalNodes <= ROOT_INDEX) {
        file.close();
        return -1;
    }

    int currentIdx = ROOT_INDEX;
    int visitedSteps = 0;

    while (visitedSteps < totalNodes) {
        Node current;
        if (!readNode(file, currentIdx, current)) {
            file.close();
            return -1;
        }

        int nodeType = current.fields[0];

        if (nodeType == EMPTY_NODE) {
            file.close();
            return -1;
        }

        if (nodeType == LEAF_NODE) {
            for (int i = 0; i < ORDER; i++) {
                int entryKey = current.fields[keyPos(i)];
                if (entryKey == -1)
                    break;

                if (entryKey == RecordID) {
                    int byteOffset = current.fields[refPos(i)];
                    file.close();
                    return byteOffset;
                }

                if (entryKey > RecordID) {
                    file.close();
                    return -1;
                }
            }

            file.close();
            return -1;
        }

        if (nodeType == NON_LEAF_NODE) {
            int nextChild = -1;

            for (int i = 0; i < ORDER; i++) {
                int entryKey = current.fields[keyPos(i)];
                if (entryKey == -1)
                    break;

                if (RecordID <= entryKey) {
                    nextChild = current.fields[refPos(i)];
                    break;
                }
            }

            if (nextChild <= HEADER_INDEX || nextChild >= totalNodes) {
                file.close();
                return -1;
            }

            currentIdx = nextChild;
            visitedSteps++;
        } else {
            file.close();
            return -1;
        }
    }

    file.close();
    return -1;
}