# Modified B-Tree Index on Binary File

**Course:** File Management and Processing — Fall 2026  
**Institution:** Faculty of Computers and Artificial Intelligence, Cairo University  
**Assignment:** Assignment 2 — Modified B-Tree  
**TA:** Eng. Lamiaa Atef

## Overview

A C++ implementation of an **order-5 Modified B-Tree index** stored as fixed-length records in a binary file. Each non-leaf entry stores the **maximum key** of its corresponding child subtree alongside that child's node index, while leaf entries store `(Key, ByteOffset)` pairs pointing to records in a data file.

Per the TA's announcement (December 8, 2026), **deletion is excluded**; this implementation covers **insertion** (normal insert, max-key propagation, left/right sibling redistribution, leaf/root splits, and cascading internal splits) and **search**.

## Node & File Format

Each node consists of **11 contiguous `int` values** (`NODE_INTS = 1 + 2 * ORDER`, 44 bytes when `sizeof(int) == 4`):

| Field Index | Description |
| :--- | :--- |
| `fields[0]` | Node flag: `-1` (empty), `0` (leaf), `1` (non-leaf) |
| `fields[1], fields[3], fields[5], fields[7], fields[9]` | Keys (`keyPos(i)`) |
| `fields[2], fields[4], fields[6], fields[8], fields[10]` | References (`refPos(i)`): `ByteOffset` for leaves, child node index for non-leaves |

- **Node `0` (`HEADER_INDEX`):** Reserved free-list header; `fields[1]` points to the first empty node (`-1` when no free nodes remain). Each empty node stores the next empty node index in `fields[1]`.
- **Node `1` (`ROOT_INDEX`):** Always holds the root node.
- **Sentinel value:** `-1` marks empty slots and is rejected as a key (`0` is treated as a valid key).

## Project Structure

| File | Responsibility |
| :--- | :--- |
| `btree.h` | Shared constants, `Node` struct, `keyPos`/`refPos` helpers, and function declarations |
| `storage.cpp` | Binary file I/O (`getNodeCount`, `readNode`, `writeNode`), `CreateIndexFile`, and free-list management (`countFreeNodes`, `allocateFreeNode`) |
| `search_display.cpp` | `DisplayIndexFileContent` and `SearchARecord` |
| `traversal_insert.cpp` | Node entry helpers, `findLeafPath`, `propagateMaxKey`, `insertFirstRecord`, and `insertIntoNonFullLeaf` |
| `redistribution.cpp` | Left and right sibling redistribution on leaf overflow (`tryRedistribute`) |
| `split_leaf_node.cpp` | Leaf split, root split, and cascading non-leaf splits (`splitLeafNode`) |
| `insert_record.cpp` | `InsertNewRecordAtIndex` coordinator and pre-split free-node availability check |
| `main.cpp` | Interactive CLI menu and the 22-insertion assignment demo (`runPdfDemo`) |

## Core Functions

- `void CreateIndexFile(string filename, int numberOfRecords)`  
  Creates a binary index file initialized with `numberOfRecords` empty nodes linked as a free list starting at Node `0`.
- `int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset)`  
  Inserts a key/offset pair while maintaining Modified B-Tree invariants. Returns the leaf node index where the record was placed, or `-1` on failure (insufficient free nodes for splitting, duplicate key, invalid key `-1`, or file error).
- `void DisplayIndexFileContent(string filename)`  
  Prints all nodes stored in the binary file, one node per line.
- `int SearchARecord(string filename, int RecordID)`  
  Searches from Node `1` down to the target leaf. Returns the record's `ByteOffset` if found, or `-1` otherwise.

## How to Compile and Run

Requires a C++17-compatible compiler (`g++`).

**Linux / macOS / Git Bash:**
```bash
g++ -std=c++17 storage.cpp search_display.cpp traversal_insert.cpp redistribution.cpp split_leaf_node.cpp insert_record.cpp main.cpp -o btree_app
./btree_app
```

**Windows (PowerShell):**
```powershell
g++ -std=c++17 storage.cpp search_display.cpp traversal_insert.cpp redistribution.cpp split_leaf_node.cpp insert_record.cpp main.cpp -o btree_app
.\btree_app.exe
```

## Menu Options

1. **Create new index file** — specify filename and node count
2. **Insert a new record** — enter `Key` and `ByteOffset`
3. **Search for a record** — enter `RecordID`
4. **Display index file content** — print every node in the file
5. **Run full PDF demo** — creates a 10-node file and runs all 22 insertions from the assignment specification (uses offset `196` for key `30` to match pages 3–9 of the PDF)
0. **Exit**

## Team Members

| Name | Student ID |
| :--- | :--- |
| Arwa Atef Ahmed | 20240808 |
| Mohamed Atef Ahmed | 20240809 |
| Sherif Ahmed Eisa | 20230190 |
| Hagar Khaled Mohamed | 20240645 |
| Mahmoud Seif El-Din Sayed | 20242315 |
| Abdullah Islam Fathy | 20230225 |