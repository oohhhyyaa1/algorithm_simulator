#pragma once

#include "datastructures/structures.h"
#include <string>
#include <vector>
#include <chrono>

class StructureController {
public:
    StructureController();

    std::string kind() const { return m_kind; }
    void setKind(const std::string &k);
    std::vector<int> values() const;
    std::vector<TreeVisualNode> treeNodes() const;
    std::string status() const { return m_status; }
    int size() const;
    int traversalValue() const { return m_traversalIndex >= 0 && m_traversalIndex < static_cast<int>(m_traversal.size()) ? m_traversal[m_traversalIndex] : -1; }
    int traversalIndex() const { return m_traversalIndex; }
    int traversalCount() const { return static_cast<int>(m_traversal.size()); }
    const std::vector<int>& traversal() const { return m_traversal; }
    std::string traversalOrder() const { return m_traversalOrder; }

    void reset();
    void insert(int value, int position = 0);
    void remove(int position = 0);
    void search(int value);
    void traverse(const std::string &order = "Inorder");
    void nextTraversalStep();
    void previousTraversalStep();
    void restartTraversal();

    bool isTraversing() const { return m_traversing; }
    void pauseTraversal() { m_traversing = false; }
    void resumeTraversal() { if (m_traversalIndex + 1 < static_cast<int>(m_traversal.size())) m_traversing = true; }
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
