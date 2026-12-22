#ifndef BTREE_H
#define BTREE_H

#include <fstream>
#include <string>
using namespace std;

const int ORDER = 5;
const int NODE_INTS = 1 + 2 * ORDER;
const int NODE_BYTE_SIZE = NODE_INTS * sizeof(int);

const int HEADER_INDEX = 0;
const int ROOT_INDEX = 1;

const int EMPTY_NODE = -1;
const int LEAF_NODE = 0;
const int NON_LEAF_NODE = 1;

const int MAX_TREE_HEIGHT = 64;

struct Node {
    int fields[NODE_INTS];

    Node() {
        for (int i = 0; i < NODE_INTS; i++)
            fields[i] = -1;
    }
};

inline int keyPos(int i) {
    return 1 + 2 * i;
}

inline int refPos(int i) {
    return 2 + 2 * i;
}

void CreateIndexFile(string filename, int numberOfRecords);
int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset);
void DisplayIndexFileContent(string filename);
int SearchARecord(string filename, int RecordID);

int getNodeCount(fstream& file);
bool readNode(fstream& file, int nodeIndex, Node& outNode);
bool writeNode(fstream& file, int nodeIndex, const Node& node);
int countFreeNodes(fstream& file);
int allocateFreeNode(fstream& file);

int getEntryCount(const Node& node);
int getMaxKey(const Node& node);
int findKeyIndex(const Node& node, int key);
int findChildSlot(const Node& parent, int childNodeIdx);
bool insertEntrySorted(Node& node, int key, int ref);

int findLeafPath(fstream& file, int key, int path[], int maxDepth = MAX_TREE_HEIGHT);
bool propagateMaxKey(fstream& file, const int path[], int pathLen);
int insertFirstRecord(fstream& file, int key, int byteOffset);
int insertIntoNonFullLeaf(fstream& file, const int path[], int pathLen, int key, int byteOffset);

int tryRedistribute(fstream& file,const int path[],int pathLen,int key,int byteOffset);

int splitLeafNode(fstream& file, const int path[], int pathLen, int key, int byteOffset);

#endif