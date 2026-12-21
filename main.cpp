#include <iostream>
#include <string>
#include "btree.h"

using namespace std;

void runPdfDemo(const string& filename) {
    CreateIndexFile(filename, 10);

    int records[][2] = {
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72},
        {19, 84}, {30, 196}, {15, 108}, {1, 120}, {5, 132},
        {2, 144},
        {8, 156}, {9, 168}, {6, 180},
        {4, 192},
        {11, 204},
        {12, 216}, {13, 228}, {17, 240}, {18, 252},
        {16, 264},
        {0, 276}
    };

    cout << "\nRunning 22 PDF Insertions \n";
    for (int i = 0; i < 22; i++) {
        int key = records[i][0];
        int offset = records[i][1];
        int insertedNode = InsertNewRecordAtIndex(filename, key, offset);
        cout << "Insert(" << key << ", " << offset << ") -> returned node: " << insertedNode << "\n";
    }

    cout << "\nFinal Index File Content \n";
    DisplayIndexFileContent(filename);
}

int main() {
    string filename = "index.bin";
    int choice = -1;

    do {
        cout << "\nModified B-Tree Index Menu\n";
        cout << "Current file: " << filename << "\n";
        cout << "1. Create new index file\n";
        cout << "2. Insert a new record\n";
        cout << "3. Search for a record\n";
        cout << "4. Display index file content\n";
        cout << "5. Run full PDF demo (10 nodes, 22 insertions)\n";
        cout << "0. Exit\n";
        cout << "Enter choice: ";
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input. Please enter a number.\n";
            choice = -1;
            continue;
        }

        if (choice == 1) {
            int n;
            cout << "Enter file name: ";
            cin >> filename;
            cout << "Enter number of records (nodes): ";
            cin >> n;
            CreateIndexFile(filename, n);
            cout << "Index file created.\n";
        } else if (choice == 2) {
            int key, offset;
            cout << "Enter Key and ByteOffset: ";
            cin >> key >> offset;
            int res = InsertNewRecordAtIndex(filename, key, offset);
            if (res == -1)
                cout << "Insertion failed (no space available).\n";
            else
                cout << "Record inserted in leaf node index: " << res << "\n";
        } else if (choice == 3) {
            int recordID;
            cout << "Enter RecordID to search: ";
            cin >> recordID;
            int offset = SearchARecord(filename, recordID);
            if (offset == -1)
                cout << "Record " << recordID << " not found.\n";
            else
                cout << "Record " << recordID << " found at ByteOffset: " << offset << "\n";
        } else if (choice == 4) {
            DisplayIndexFileContent(filename);
        } else if (choice == 5) {
            runPdfDemo(filename);
        } else if (choice != 0) {
            cout << "Unknown option.\n";
        }
    } while (choice != 0);

    return 0;
}