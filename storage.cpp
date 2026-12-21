#include "btree.h"
#include <iostream>

using namespace std;

int getNodeCount(fstream& file) {
    if (!file.is_open())
        return 0;

    file.clear();
    file.seekg(0, ios::end);
    streampos fileSize = file.tellg();
    if (fileSize <= 0)
        return 0;

    return static_cast<int>(fileSize / NODE_BYTE_SIZE);
}

bool readNode(fstream& file, int nodeIndex, Node& outNode) {
    if (!file.is_open() || nodeIndex < 0)
        return false;

    int totalNodes = getNodeCount(file);
    if (nodeIndex >= totalNodes)
        return false;

    file.clear();
    streamoff offset = static_cast<streamoff>(nodeIndex) * NODE_BYTE_SIZE;
    file.seekg(offset, ios::beg);
    if (file.fail()) {
        file.clear();
        return false;
    }

    file.read(reinterpret_cast<char*>(outNode.fields), NODE_BYTE_SIZE);
    bool ok = file.good() && (file.gcount() == NODE_BYTE_SIZE);
    if (!ok)
        file.clear();
    return ok;
}

bool writeNode(fstream& file, int nodeIndex, const Node& node) {
    if (!file.is_open() || nodeIndex < 0)
        return false;

    int totalNodes = getNodeCount(file);
    if (nodeIndex >= totalNodes)
        return false;

    file.clear();
    streamoff offset = static_cast<streamoff>(nodeIndex) * NODE_BYTE_SIZE;
    file.seekp(offset, ios::beg);
    if (file.fail()) {
        file.clear();
        return false;
    }

    file.write(reinterpret_cast<const char*>(node.fields), NODE_BYTE_SIZE);
    file.flush();
    bool ok = file.good();
    if (!ok)
        file.clear();
    return ok;
}

void CreateIndexFile(string filename, int numberOfRecords) {
    if (numberOfRecords <= 0) {
        cerr << "Error: numberOfRecords must be greater than 0.\n";
        return;
    }

    ofstream outFile(filename, ios::out | ios::binary | ios::trunc);
    if (!outFile.is_open()) {
        cerr << "Error: Could not create file " << filename << ".\n";
        return;
    }

    for (int i = 0; i < numberOfRecords; i++) {
        Node node;
        node.fields[0] = EMPTY_NODE;

        if (i < numberOfRecords - 1)
            node.fields[1] = i + 1;
        else
            node.fields[1] = -1;

        if (!outFile.write(reinterpret_cast<const char*>(node.fields), NODE_BYTE_SIZE)) {
            cerr << "Error: Failed while writing node " << i << ".\n";
            outFile.close();
            return;
        }
    }

    outFile.close();
}

int countFreeNodes(fstream& file) {
    int totalNodes = getNodeCount(file);
    if (totalNodes <= 1)
        return 0;

    Node header;
    if (!readNode(file, HEADER_INDEX, header))
        return 0;

    int count = 0;
    int current = header.fields[1];

    while (current != -1) {
        if (current <= HEADER_INDEX || current >= totalNodes || count >= totalNodes - 1)
            break;

        Node freeNode;
        if (!readNode(file, current, freeNode))
            break;

        count++;
        current = freeNode.fields[1];
    }

    return count;
}

int allocateFreeNode(fstream& file) {
    int totalNodes = getNodeCount(file);
    if (totalNodes <= 1)
        return -1;

    Node header;
    if (!readNode(file, HEADER_INDEX, header))
        return -1;

    int freeIdx = header.fields[1];
    if (freeIdx == -1 || freeIdx <= HEADER_INDEX || freeIdx >= totalNodes)
        return -1;

    Node allocatedNode;
    if (!readNode(file, freeIdx, allocatedNode))
        return -1;

    int nextFree = allocatedNode.fields[1];

    Node cleanNode;
    if (!writeNode(file, freeIdx, cleanNode))
        return -1;

    header.fields[1] = nextFree;
    if (!writeNode(file, HEADER_INDEX, header))
        return -1;

    return freeIdx;
}