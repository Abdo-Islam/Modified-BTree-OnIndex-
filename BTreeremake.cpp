#include<iostream>
using namespace std;


#define order 5

struct item
{
    int key; 
    long off; 
    item()
    {
        key = off = -1; 
    }
    item(int k, long o)
    {
        key = k;
        off = o; 
    }
};


class BTree 
{
    class Node 
    {
    public: 
        item value[order];
        Node* child[order];
        int size; 
        bool isLeaf;
        Node()
        {
            size = 0;
            isLeaf = true;

            for (int i = 0; i <= order; i++)
            {
                child[i] = nullptr;
            }
        }
    }; 

    Node* root; 

    long search(int key, Node* node) // returns the byte offset for the key, -1 if not found
    {
        for(int i = 0; i < node->size; i++)
        {
            if(key <= node->value[i].key)
            {
                if(!node->isLeaf)
                {
                    return search(key, node->child[i]); 
                }
                if(key == node->value[i].key)
                    return node->value[i].off;
                else 
                    return -1; 
            }
        }
        return -1; 
    }




public: 

    long Search(int key)
    {
        return search(key, root); 
    }

    void Insert(int key, long off)
    {
        item newItem = item(key, off); 

        
    }

};




int main()
{

    return 0; 
}