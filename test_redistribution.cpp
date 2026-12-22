#include "btree.h"
#include <iostream>
#include <cassert>

using namespace std;

const string TEST_FILE = "redistribution_test.dat";

Node makeLeaf(int keys[], int offsets[], int count)
{
    Node node;
    node.fields[0] = LEAF_NODE;
    for (int i = 0; i < count; i++)
    {
        node.fields[keyPos(i)] = keys[i];
        node.fields[refPos(i)] = offsets[i];
    }
    return node;
}
Node makeParent()
{
    Node parent;
    parent.fields[0] = NON_LEAF_NODE;

    parent.fields[keyPos(0)] = 3;
    parent.fields[refPos(0)] = 2;

    parent.fields[keyPos(1)] = 10;
    parent.fields[refPos(1)] = 4;

    parent.fields[keyPos(2)] = 30;
    parent.fields[refPos(2)] = 3;

    return parent;
}
void initializeFile()
{
    CreateIndexFile(TEST_FILE, 5);
    fstream file(TEST_FILE, ios::in | ios::out | ios::binary);
    assert(file.is_open());
    Node header;
    header.fields[0] = EMPTY_NODE;
    header.fields[1] = -1;
    assert(writeNode(file, 0, header));
    file.close();
}

Node saveNode0(fstream &file)
{
    Node node;
    assert(readNode(file, 0, node));
    return node;
}
void checkNode0(fstream &file, const Node &before)
{
    Node after;
    assert(readNode(file, 0, after));
    for (int i = 0; i < NODE_INTS; i++)
        assert(before.fields[i] == after.fields[i]);
    cout << "PASS: Node 0 was not changed.\n";
}
void checkLeaf(fstream &file, int index,
               int expectedKeys[], int expectedOffsets[], int count)
{
    Node node;
    assert(readNode(file, index, node));

    assert(node.fields[0] == LEAF_NODE);
    assert(getEntryCount(node) == count);

    for (int i = 0; i < count; i++)
    {
        assert(node.fields[keyPos(i)] == expectedKeys[i]);
        assert(node.fields[refPos(i)] == expectedOffsets[i]);
    }
}
void prepareLeftTest(fstream &file)
{
    int leftKeys[] = {1, 2, 3};
    int leftOffsets[] = {120, 144, 12};

    int targetKeys[] = {5, 7, 8, 9, 10};
    int targetOffsets[] = {132, 24, 156, 168, 48};

    int rightKeys[] = {14, 15, 19, 24, 30};
    int rightOffsets[] = {72, 108, 84, 60, 196};

    assert(writeNode(file, 1, makeParent()));
    assert(writeNode(file, 2, makeLeaf(leftKeys, leftOffsets, 3)));
    assert(writeNode(file, 4, makeLeaf(targetKeys, targetOffsets, 5)));
    assert(writeNode(file, 3, makeLeaf(rightKeys, rightOffsets, 5)));
}

void testLeftRedistribution()
{
    cout << "\n========== TEST 1 ==========\n";
    cout << "Insert: 6, 180\n";
    initializeFile();
    fstream file(TEST_FILE, ios::in | ios::out | ios::binary);
    assert(file.is_open());
    prepareLeftTest(file);
    Node node0Before = saveNode0(file);
    int path[MAX_TREE_HEIGHT];
    int pathLen = findLeafPath(file, 6, path);
    assert(pathLen == 2);
    assert(path[1] == 4);
    int result = tryRedistribute(file, path, pathLen, 6, 180);
    assert(result == 4);
    int leftKeys[] = {1, 2, 3, 5};
    int leftOffsets[] = {120, 144, 12, 132};
    int targetKeys[] = {6, 7, 8, 9, 10};
    int targetOffsets[] = {180, 24, 156, 168, 48};
    checkLeaf(file, 2, leftKeys, leftOffsets, 4);
    checkLeaf(file, 4, targetKeys, targetOffsets, 5);
    checkNode0(file, node0Before);
    cout << "PASS: Left redistribution.\n";
    file.close();
}

void prepareRightTest(fstream &file)
{
    int leftKeys[] = {1, 2, 3, 4, 5};
    int leftOffsets[] = {10, 20, 30, 40, 50};

    int targetKeys[] = {10, 12, 14, 16, 18};
    int targetOffsets[] = {100, 120, 140, 160, 180};

    int rightKeys[] = {20, 22, 24};
    int rightOffsets[] = {200, 220, 240};

    Node parent;
    parent.fields[0] = NON_LEAF_NODE;

    parent.fields[keyPos(0)] = 5;
    parent.fields[refPos(0)] = 2;

    parent.fields[keyPos(1)] = 18;
    parent.fields[refPos(1)] = 4;

    parent.fields[keyPos(2)] = 24;
    parent.fields[refPos(2)] = 3;

    assert(writeNode(file, 1, parent));
    assert(writeNode(file, 2, makeLeaf(leftKeys, leftOffsets, 5)));
    assert(writeNode(file, 4, makeLeaf(targetKeys, targetOffsets, 5)));
    assert(writeNode(file, 3, makeLeaf(rightKeys, rightOffsets, 3)));
}
void testRightRedistribution()
{
    cout << "\n========== TEST 2 ==========\n";
    cout << "Insert: 15, 150\n";
    initializeFile();
    fstream file(TEST_FILE, ios::in | ios::out | ios::binary);
    assert(file.is_open());
    prepareRightTest(file);
    Node node0Before = saveNode0(file);
    int path[MAX_TREE_HEIGHT];
    int pathLen = findLeafPath(file, 15, path);
    assert(pathLen == 2);
    assert(path[1] == 4);
    int result = tryRedistribute(file, path, pathLen, 15, 150);
    assert(result == 4);
    int targetKeys[] = {10, 12, 14, 15, 16};
    int targetOffsets[] = {100, 120, 140, 150, 160};
    int rightKeys[] = {18, 20, 22, 24};
    int rightOffsets[] = {180, 200, 220, 240};
    checkLeaf(file, 4, targetKeys, targetOffsets, 5);
    checkLeaf(file, 3, rightKeys, rightOffsets, 4);
    checkNode0(file, node0Before);
    cout << "PASS: Right redistribution.\n";
    file.close();
}

int main()
{
    testLeftRedistribution();
    testRightRedistribution();
    cout << "\n================================\n";
    cout << "ALL TESTS PASSED!\n";
    cout << "================================\n";
    return 0;
}
