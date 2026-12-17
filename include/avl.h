// avl.h - AVL tree index: key -> array index (Duaan)
//
// WHAT IT IS:
//   A binary search tree (BST): smaller keys go left, bigger keys go right.
//   AVL = named after its inventors (Adelson-Velsky and Landis). After every insert/delete it
//   "rotates" nodes so the tree stays short (height about log2 n). So search is O(log n).
//   Example: 122 place codes -> tree height 8, so a search looks at 8 nodes at most.
//
// Keys used:  location codes ("FCSE_FEE" -> 45), so the user can type a code instead of a number;
//             incident keys from incidentKey(id) ("I007" -> index in incidents[]).
#ifndef AVL_H
#define AVL_H

#include <string>

struct AVLNode {
    std::string key;         // what we search by, e.g. "FCSE_FEE"
    int value;               // index in its array
    int height;              // height of the subtree under this node (a leaf has height 1)
    AVLNode* left;           // smaller keys
    AVLNode* right;          // bigger keys
};

class AVLTree {
private:
    AVLNode* root;
    int count;               // number of keys in the tree
    mutable int lastVisits;  // nodes visited in last search (for demo); "mutable" = may change in a const function

    int height(AVLNode* n) const;
    int balanceFactor(AVLNode* n) const;     // left height - right height
    void updateHeight(AVLNode* n);
    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* rebalance(AVLNode* n);          // prints rotation type if verbose
    AVLNode* insert(AVLNode* n, const std::string& key, int value, bool& ok);
    AVLNode* remove(AVLNode* n, const std::string& key, bool& ok);
    AVLNode* minNode(AVLNode* n) const;      // smallest key under n (go left as far as possible)
    void inorder(AVLNode* n) const;
    void preorder(AVLNode* n) const;
    void postorder(AVLNode* n) const;
    void destroy(AVLNode* n);                // deletes every node under n
    int  checkNode(AVLNode* n, const std::string* lo, const std::string* hi, bool& ok) const;

public:
    bool verbose = false;                    // true -> print rotations

    AVLTree();
    ~AVLTree();
    AVLTree(const AVLTree&) = delete;              // owns its nodes: no copies
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(const std::string& key, int value);   // false if duplicate
    bool remove(const std::string& key);              // false if not found
    int  search(const std::string& key) const;        // -1 if not found
    bool contains(const std::string& key) const;

    int  size() const;
    int  getHeight() const;
    int  lastSearchVisits() const;
    void printInorder() const;               // keys in sorted order
    void printPreorder() const;
    void printPostorder() const;
    bool isValid() const;    // self-check: keys in order, every node balanced, heights right (for tests)
};

#endif
