// avl.h - AVL tree index: ID -> array index (Duaan)
#ifndef AVL_H
#define AVL_H

#include <string>

struct AVLNode {
    std::string key;         // e.g. "L05", "S3", "I11"
    int value;               // index in its array
    int height;
    AVLNode* left;
    AVLNode* right;
};

class AVLTree {
private:
    AVLNode* root;
    int count;
    mutable int lastVisits;  // nodes visited in last search (for demo)

    int height(AVLNode* n) const;
    int balanceFactor(AVLNode* n) const;
    void updateHeight(AVLNode* n);
    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* rebalance(AVLNode* n);          // prints rotation type if verbose
    AVLNode* insert(AVLNode* n, const std::string& key, int value, bool& ok);
    AVLNode* remove(AVLNode* n, const std::string& key, bool& ok);
    AVLNode* minNode(AVLNode* n) const;
    void inorder(AVLNode* n) const;
    void preorder(AVLNode* n) const;
    void postorder(AVLNode* n) const;
    void destroy(AVLNode* n);

public:
    bool verbose = false;                    // true -> print rotations

    AVLTree();
    ~AVLTree();

    bool insert(const std::string& key, int value);   // false if duplicate
    bool remove(const std::string& key);              // false if not found
    int  search(const std::string& key) const;        // -1 if not found
    bool contains(const std::string& key) const;

    int  size() const;
    int  getHeight() const;
    int  lastSearchVisits() const;
    void printInorder() const;
    void printPreorder() const;
    void printPostorder() const;
};

#endif
