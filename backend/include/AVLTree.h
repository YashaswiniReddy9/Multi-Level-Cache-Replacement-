#pragma once
#include <cstddef>
#include <memory>
#include <vector>

class AVLTree {
public:
    AVLTree();
    ~AVLTree();
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    void insert(int key);
    bool erase(int key);
    bool search(int key) const;
    std::size_t size() const;
    std::vector<int> inorder() const;
    void clear();

private:
    struct Node {
        int key;
        int height = 1;
        Node* left = nullptr;
        Node* right = nullptr;
        explicit Node(int value) : key(value) {}
    };
    Node* root_ = nullptr;
    std::size_t size_ = 0;

    static int node_height(Node* node);
    static Node* rotate_left(Node* node);
    static Node* rotate_right(Node* node);
    static Node* balance(Node* node);
    static Node* insert_node(Node* node, int key, bool& inserted);
    static Node* erase_node(Node* node, int key, bool& erased);
    static void destroy(Node* node);
    static bool search_node(Node* node, int key);
    static void inorder_node(Node* node, std::vector<int>& result);
};
