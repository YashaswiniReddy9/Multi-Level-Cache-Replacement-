#include "AVLTree.h"
#include <algorithm>

AVLTree::AVLTree() = default;
AVLTree::~AVLTree() { destroy(root_); }

int AVLTree::node_height(Node* node) {
    return node ? node->height : 0;
}

AVLTree::Node* AVLTree::rotate_left(Node* node) {
    Node* right = node->right;
    Node* middle = right->left;
    right->left = node;
    node->right = middle;
    node->height = 1 + std::max(node_height(node->left), node_height(node->right));
    right->height = 1 + std::max(node_height(right->left), node_height(right->right));
    return right;
}

AVLTree::Node* AVLTree::rotate_right(Node* node) {
    Node* left = node->left;
    Node* middle = left->right;
    left->right = node;
    node->left = middle;
    node->height = 1 + std::max(node_height(node->left), node_height(node->right));
    left->height = 1 + std::max(node_height(left->left), node_height(left->right));
    return left;
}

AVLTree::Node* AVLTree::balance(Node* node) {
    node->height = 1 + std::max(node_height(node->left), node_height(node->right));
    int difference = node_height(node->left) - node_height(node->right);
    if (difference > 1) {
        if (node_height(node->left->left) < node_height(node->left->right)) {
            node->left = rotate_left(node->left);
        }
        return rotate_right(node);
    }
    if (difference < -1) {
        if (node_height(node->right->right) < node_height(node->right->left)) {
            node->right = rotate_right(node->right);
        }
        return rotate_left(node);
    }
    return node;
}

AVLTree::Node* AVLTree::insert_node(Node* node, int key, bool& inserted) {
    if (!node) {
        inserted = true;
        return new Node(key);
    }
    if (key < node->key) node->left = insert_node(node->left, key, inserted);
    else if (key > node->key) node->right = insert_node(node->right, key, inserted);
    else inserted = false;
    return inserted ? balance(node) : node;
}

AVLTree::Node* AVLTree::erase_node(Node* node, int key, bool& erased) {
    if (!node) return nullptr;
    if (key < node->key) {
        node->left = erase_node(node->left, key, erased);
    } else if (key > node->key) {
        node->right = erase_node(node->right, key, erased);
    } else {
        erased = true;
        if (!node->left || !node->right) {
            Node* child = node->left ? node->left : node->right;
            delete node;
            return child;
        }
        Node* successor = node->right;
        while (successor->left) successor = successor->left;
        node->key = successor->key;
        bool dummy = false;
        node->right = erase_node(node->right, successor->key, dummy);
    }
    return balance(node);
}

void AVLTree::destroy(Node* node) {
    if (!node) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

bool AVLTree::search_node(Node* node, int key) {
    if (!node) return false;
    if (key == node->key) return true;
    return key < node->key ? search_node(node->left, key)
                           : search_node(node->right, key);
}

void AVLTree::inorder_node(Node* node, std::vector<int>& result) {
    if (!node) return;
    inorder_node(node->left, result);
    result.push_back(node->key);
    inorder_node(node->right, result);
}

void AVLTree::insert(int key) {
    bool inserted = false;
    root_ = insert_node(root_, key, inserted);
    if (inserted) size_++;
}

bool AVLTree::erase(int key) {
    bool erased = false;
    root_ = erase_node(root_, key, erased);
    if (erased) size_--;
    return erased;
}

bool AVLTree::search(int key) const { return search_node(root_, key); }
std::size_t AVLTree::size() const { return size_; }

std::vector<int> AVLTree::inorder() const {
    std::vector<int> result;
    inorder_node(root_, result);
    return result;
}

void AVLTree::clear() {
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
}
