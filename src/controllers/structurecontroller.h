#pragma once

#include "datastructures/structures.h"
#include <string>
#include <vector>
#include <chrono>

class StructureController {
public:
    StructureController();

    std::string kind() const;
    void setKind(const std::string &k);
    std::vector<int> values() const;
    std::vector<TreeVisualNode> treeNodes() const;
    std::string status() const;
    int size() const;
    int traversalValue() const;
    int traversalIndex() const;
    int traversalCount() const;
    const std::vector<int>& traversal() const;
    std::string traversalOrder() const;

    void reset();
    void insert(int value, int position = 0);
    void remove(int position = 0);
    void search(int value);
    void traverse(const std::string &order = "Inorder");
    void nextTraversalStep();
    void previousTraversalStep();
    void restartTraversal();

    bool isTraversing() const;
    void pauseTraversal();
    void resumeTraversal();
    bool update(std::chrono::milliseconds elapsed);

private:
    std::string m_kind = "Linked List";
    std::string m_status = "Ready. Choose an operation.";
    SinglyLinkedList m_list;
    LinkedStack m_stack;
    LinkedQueue m_queue;
    BinarySearchTree m_tree;

    std::vector<int> m_traversal;
    std::string m_traversalOrder;
    int m_traversalIndex = -1;
    bool m_traversing = false;
    std::chrono::milliseconds m_elapsedSinceStep{0};
};
