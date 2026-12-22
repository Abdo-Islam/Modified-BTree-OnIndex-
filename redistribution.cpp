#include "btree.h"

bool removeFirstEntry(Node& leaf){
    int count=getEntryCount(leaf);
    if(leaf.fields[0]!=LEAF_NODE || count == 0){
        return false;
    }
    for(int i=0;i<count-1;i++){
        leaf.fields[keyPos(i)]=leaf.fields[keyPos(i+1)];
        leaf.fields[refPos(i)]=leaf.fields[refPos(i+1)];
    }
    leaf.fields[keyPos(count - 1)] = -1;
    leaf.fields[refPos(count - 1)] = -1;
    return true;
}

bool removeLastEntry(Node& leaf)
{
    int count=getEntryCount(leaf);
    if(leaf.fields[0]!=LEAF_NODE || count == 0){
        return false;
    }
    leaf.fields[keyPos(count - 1)] = -1;
    leaf.fields[refPos(count - 1)] = -1;
    return true;
}

int tryRedistribute(fstream& file,const int path[],int pathLen,int key,int byteOffset)
{
    if (!file.is_open() || path == nullptr ||pathLen < 2 || pathLen > MAX_TREE_HEIGHT || key == -1) return -1;

    int targetIndex = path[pathLen-1];
    int parentIndex = path[pathLen-2];

    Node target, parent;

    if (!readNode(file, targetIndex, target)) return -1;

    if (!readNode(file, parentIndex, parent)) return -1;
     
    if (target.fields[0] != LEAF_NODE || getEntryCount(target) != ORDER) return -1;

    if (findKeyIndex(target, key) != -1) return -1;

    int targetSlot = findChildSlot(parent, targetIndex);

    if (targetSlot == -1) return -1;

    int parentCount = getEntryCount(parent);
    int leftIndex = -1;
    int rightIndex = -1;

    if (targetSlot > 0) leftIndex = parent.fields[refPos(targetSlot - 1)];
    if (targetSlot + 1 < parentCount) rightIndex = parent.fields[refPos(targetSlot + 1)];

    if (leftIndex != -1)
    {
        Node leftSibling;
        if (!readNode(file, leftIndex, leftSibling)) return -1;

        if (leftSibling.fields[0] == LEAF_NODE && getEntryCount(leftSibling) < ORDER && findKeyIndex(leftSibling, key) == -1)
        {
            int destination = targetIndex;
            int minKey = target.fields[keyPos(0)];

            if (key < minKey)
            {
                if (!insertEntrySorted(leftSibling, key, byteOffset)) return -1;
                destination = leftIndex;
            }
            else
            {
                int minOffset = target.fields[refPos(0)];
                if (!insertEntrySorted(leftSibling, minKey, minOffset)) return -1;
                if (!removeFirstEntry(target)) return -1;
                if (!insertEntrySorted(target, key, byteOffset)) return -1;
            }

            parent.fields[keyPos(targetSlot - 1)] =getMaxKey(leftSibling);

            parent.fields[keyPos(targetSlot)] =getMaxKey(target);

            writeNode(file, leftIndex, leftSibling);
            writeNode(file, targetIndex, target);
            writeNode(file, parentIndex, parent);

            int parentPath[MAX_TREE_HEIGHT];

            for (int i = 0; i < pathLen - 1; i++)
                parentPath[i] = path[i];

            if (!propagateMaxKey(file, parentPath, pathLen - 1)) return -1;
            return destination;
        }
    }

    if (rightIndex != -1)
    {
        Node rightSibling;

        if (!readNode(file, rightIndex, rightSibling)) return -1;

        if (rightSibling.fields[0] == LEAF_NODE && getEntryCount(rightSibling) < ORDER && findKeyIndex(rightSibling, key) == -1)
        {
            int destination = targetIndex;
            int lastPosition = getEntryCount(target) - 1;
            int maxKey = target.fields[keyPos(lastPosition)];

            if (key > maxKey)
            {
                if (!insertEntrySorted(rightSibling, key, byteOffset)) return -1;
                destination = rightIndex;
            }
            else
            {
                int maxOffset = target.fields[refPos(lastPosition)];
                if (!insertEntrySorted(rightSibling, maxKey, maxOffset)) return -1;
                if (!removeLastEntry(target)) return -1;
                if (!insertEntrySorted(target, key, byteOffset)) return -1;
            }

            parent.fields[keyPos(targetSlot)] = getMaxKey(target);

            parent.fields[keyPos(targetSlot + 1)] = getMaxKey(rightSibling);

            writeNode(file, rightIndex, rightSibling);
            writeNode(file, targetIndex, target);
            writeNode(file, parentIndex, parent);

            int parentPath[MAX_TREE_HEIGHT];

            for (int i = 0; i < pathLen - 1; i++)
                parentPath[i] = path[i];

            if (!propagateMaxKey(file, parentPath, pathLen - 1)) return -1;
            return destination;
        }
    }
    return -1;
}