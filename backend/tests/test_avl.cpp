#include "AVLTree.h"
#include <cassert>
#include <iostream>
#include <vector>

int main() {
    AVLTree tree;
    for (int i = 1; i <= 1000; ++i) tree.insert(i);
    assert(tree.size() == 1000);
    assert(tree.search(500));
    assert(!tree.search(5000));
    for (int i = 1; i <= 1000; ++i) assert(tree.erase(i));
    assert(tree.size() == 0);
    assert(tree.inorder().empty());
    tree.insert(3); tree.insert(1); tree.insert(2);
    std::vector<int> expected{1,2,3};
    assert(tree.inorder() == expected);
    std::cout << "test_avl passed\n";
}
