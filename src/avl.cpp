// avl.cpp - AVL tree (Duaan)
// A binary search tree that rebalances itself after every insert/delete, so its height stays
// about log2(n). That makes search, insert and delete O(log n).
//
// MANY FUNCTIONS HERE ARE RECURSIVE: insert(n, ...) works on the subtree under node n,
// calls itself on n->left or n->right, and RETURNS the (maybe new) root of that subtree.
// That is why you see lines like  n->left = insert(n->left, ...).
#include "avl.h"
#include "color.h"
#include <iostream>

AVLTree::AVLTree() : root(nullptr), count(0), lastVisits(0) {}   // empty tree

AVLTree::~AVLTree() { destroy(root); }

void AVLTree::destroy(AVLNode* n) {            // delete children first, then the node (postorder)
    if (n == nullptr) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

int AVLTree::height(AVLNode* n) const { return n == nullptr ? 0 : n->height; }   // empty tree has height 0

// balance factor = left height - right height; must stay -1, 0 or +1
int AVLTree::balanceFactor(AVLNode* n) const { return n == nullptr ? 0 : height(n->left) - height(n->right); }

void AVLTree::updateHeight(AVLNode* n) {
    int hl = height(n->left), hr = height(n->right);
    n->height = 1 + (hl > hr ? hl : hr);       // 1 for this node + the taller side
}

// Right rotation around y: y's left child x becomes the root of this subtree,
// y becomes x's right child, and x's old right subtree becomes y's left subtree.
//
//        y                x        (picture: y's left child is x,
//       / \              / \        x's right child is middle)
//      x   C    -->     A   y
//     / \                  / \      (left side: before,
//    A   middle       middle  C      right side: after)
//
// The order A < x < middle < y < C is kept, but the left side is now one level shorter.
AVLNode* AVLTree::rotateRight(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* middle = x->right;
    x->right = y;
    y->left = middle;
    updateHeight(y);                          // y is now lower, so update it first
    updateHeight(x);
    return x;
}

// Left rotation: the mirror image of rotateRight.
AVLNode* AVLTree::rotateLeft(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* middle = y->left;
    y->left = x;
    x->right = middle;
    updateHeight(x);
    updateHeight(y);
    return y;
}

// Fix node n if it became unbalanced. Four cases: LL, LR, RR, RL.
//   Left-Left   (left side too tall, extra node on the left of the left child)  -> one right rotation
//   Left-Right  (left side too tall, extra node on the right of the left child) -> left rotation on the child, then right rotation
//   Right-Right and Right-Left are the mirror images.
AVLNode* AVLTree::rebalance(AVLNode* n) {
    updateHeight(n);
    int bf = balanceFactor(n);
    if (bf > 1) {                                             // left side too tall
        if (balanceFactor(n->left) < 0) {                     // Left-Right case
            if (verbose) std::cout << "  " << paint("[AVL] Left-Right rotation at " + n->key, C_AVL) << "\n";
            n->left = rotateLeft(n->left);
        } else if (verbose) {                                 // Left-Left case
            std::cout << "  " << paint("[AVL] Right rotation (Left-Left case) at " + n->key, C_AVL) << "\n";
        }
        return rotateRight(n);
    }
    if (bf < -1) {                                            // right side too tall
        if (balanceFactor(n->right) > 0) {                    // Right-Left case
            if (verbose) std::cout << "  " << paint("[AVL] Right-Left rotation at " + n->key, C_AVL) << "\n";
            n->right = rotateRight(n->right);
        } else if (verbose) {                                 // Right-Right case
            std::cout << "  " << paint("[AVL] Left rotation (Right-Right case) at " + n->key, C_AVL) << "\n";
        }
        return rotateLeft(n);
    }
    return n;                                                 // already balanced
}

// Insert into the subtree under n, like a normal BST, then rebalance on the way back up.
// ok becomes true only if the key was really added.
AVLNode* AVLTree::insert(AVLNode* n, const std::string& key, int value, bool& ok) {
    if (n == nullptr) {                                       // found the empty spot
        ok = true;
        return new AVLNode{key, value, 1, nullptr, nullptr};
    }
    if (key < n->key)      n->left = insert(n->left, key, value, ok);    // smaller: go left
    else if (key > n->key) n->right = insert(n->right, key, value, ok);  // bigger: go right
    else { ok = false; return n; }                            // duplicate key: nothing added
    return rebalance(n);                                      // fix balance on the way back up
}

// Public insert: starts at the root. Returns false if the key is already in the tree.
bool AVLTree::insert(const std::string& key, int value) {
    bool ok = false;
    root = insert(root, key, value, ok);
    if (ok) count++;
    return ok;
}

AVLNode* AVLTree::minNode(AVLNode* n) const {
    while (n != nullptr && n->left != nullptr) n = n->left;  // the smallest key is the leftmost node
    return n;
}

// Delete key from the subtree under n, then rebalance on the way back up.
AVLNode* AVLTree::remove(AVLNode* n, const std::string& key, bool& ok) {
    if (n == nullptr) return nullptr;                         // key not in the tree
    if (key < n->key)      n->left = remove(n->left, key, ok);
    else if (key > n->key) n->right = remove(n->right, key, ok);
    else {                                                    // found the node to delete
        ok = true;
        if (n->left == nullptr || n->right == nullptr) {      // 0 or 1 child: replace n by its child
            AVLNode* child = (n->left != nullptr) ? n->left : n->right;
            delete n;
            return child;
        }
        AVLNode* next = minNode(n->right);                    // 2 children: copy the next bigger key here
        n->key = next->key;
        n->value = next->value;
        n->right = remove(n->right, next->key, ok);           // then delete that key from the right side
    }
    return rebalance(n);
}

// Public remove: returns false if the key was not in the tree.
bool AVLTree::remove(const std::string& key) {
    bool ok = false;
    root = remove(root, key, ok);
    if (ok) count--;
    return ok;
}

// Find key and return its value (array index), or -1. Not recursive: a simple loop down the tree.
int AVLTree::search(const std::string& key) const {
    lastVisits = 0;
    AVLNode* n = root;
    while (n != nullptr) {
        lastVisits++;                                         // counted so the menu can show the work done
        if (key == n->key) return n->value;
        n = (key < n->key) ? n->left : n->right;              // go left for smaller, right for bigger
    }
    return -1;
}

bool AVLTree::contains(const std::string& key) const { return search(key) != -1; }
int  AVLTree::size() const { return count; }
int  AVLTree::getHeight() const { return height(root); }
int  AVLTree::lastSearchVisits() const { return lastVisits; }

// The three ways to walk a tree. They differ only in WHEN the node itself is printed.
void AVLTree::inorder(AVLNode* n) const {                     // left, node, right = sorted order
    if (n == nullptr) return;
    inorder(n->left);
    std::cout << n->key << " ";
    inorder(n->right);
}
void AVLTree::preorder(AVLNode* n) const {                    // node, left, right
    if (n == nullptr) return;
    std::cout << n->key << " ";
    preorder(n->left);
    preorder(n->right);
}
void AVLTree::postorder(AVLNode* n) const {                   // left, right, node
    if (n == nullptr) return;
    postorder(n->left);
    postorder(n->right);
    std::cout << n->key << " ";
}
void AVLTree::printInorder() const {
    TextColour tc(C_AVL);   // tree output is in the avl colour
    inorder(root);
    std::cout << "\n";
}
void AVLTree::printPreorder() const {
    TextColour tc(C_AVL);   // tree output is in the avl colour
    preorder(root);
    std::cout << "\n";
}
void AVLTree::printPostorder() const {
    TextColour tc(C_AVL);   // tree output is in the avl colour
    postorder(root);
    std::cout << "\n";
}

// Returns the real height of subtree n and sets ok = false if anything is wrong.
// lo / hi = the keys this subtree must stay between (nullptr = no limit). Used only by the tests.
int AVLTree::checkNode(AVLNode* n, const std::string* lo, const std::string* hi, bool& ok) const {
    if (n == nullptr) return 0;
    if ((lo != nullptr && !(*lo < n->key)) || (hi != nullptr && !(n->key < *hi))) ok = false;  // order
    int hl = checkNode(n->left, lo, &n->key, ok);
    int hr = checkNode(n->right, &n->key, hi, ok);
    int h = 1 + (hl > hr ? hl : hr);
    if (h != n->height || hl - hr > 1 || hr - hl > 1) ok = false;                            // balance
    return h;
}

bool AVLTree::isValid() const {
    bool ok = true;
    checkNode(root, nullptr, nullptr, ok);
    return ok;
}
