#include "structurecontroller.h"
#include <algorithm>
#include <sstream>

std::string StructureController::kind() const { return m_kind; }
std::string StructureController::status() const { return m_status; }
int StructureController::traversalValue() const
{
    return m_traversalIndex >= 0 && m_traversalIndex < static_cast<int>(m_traversal.size())
        ? m_traversal[m_traversalIndex] : -1;
}
int StructureController::traversalIndex() const { return m_traversalIndex; }
int StructureController::traversalCount() const { return static_cast<int>(m_traversal.size()); }
const std::vector<int> &StructureController::traversal() const { return m_traversal; }
std::string StructureController::traversalOrder() const { return m_traversalOrder; }
bool StructureController::isTraversing() const { return m_traversing; }
void StructureController::pauseTraversal()
{
    m_traversing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
}
void StructureController::resumeTraversal()
{
    if (m_traversalIndex + 1 < static_cast<int>(m_traversal.size())) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        m_traversing = true;
    }
}

StructureController::StructureController()
{
    m_list.insertEnd(8);
    m_list.insertEnd(3);
    m_list.insertEnd(6);
    m_status = "Sample linked list loaded.";
}

std::vector<int> StructureController::values() const
{
    if (m_kind == "Linked List") return m_list.values();
    if (m_kind == "Stack") return m_stack.values();
    if (m_kind == "Queue") return m_queue.values();
    if (m_kind == "Binary Search Tree") return m_tree.inorder();
    return {};
}

std::vector<TreeVisualNode> StructureController::treeNodes() const
{
    return m_tree.visual();
}

int StructureController::size() const
{
    return static_cast<int>(values().size());
}

void StructureController::setKind(const std::string &k)
{
    if (k == m_kind) return;
    m_kind = k;
    m_list = SinglyLinkedList{};
    m_stack = LinkedStack{};
    m_queue.clear();
    m_tree = BinarySearchTree{};
    m_traversing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    m_traversal.clear();
    m_traversalIndex = -1;

    if (k == "Linked List") {
        m_list.insertEnd(8);
        m_list.insertEnd(3);
        m_list.insertEnd(6);
    } else if (k == "Stack") {
        m_stack.push(4);
        m_stack.push(7);
        m_stack.push(2);
    } else if (k == "Queue") {
        m_queue.enqueue(3);
        m_queue.enqueue(8);
        m_queue.enqueue(5);
    } else if (k == "Binary Search Tree") {
        for (int v : {8, 4, 12, 2, 6, 10, 14}) m_tree.insert(v);
    }
    m_status = "Sample " + k + " loaded.";
}

void StructureController::reset()
{
    m_list = SinglyLinkedList{};
    m_stack = LinkedStack{};
    m_queue.clear();
    m_tree = BinarySearchTree{};
    m_traversing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    m_traversal.clear();
    m_traversalIndex = -1;
    m_status = "Structure cleared.";
}

void StructureController::insert(int value, int position)
{
    if (m_kind == "Linked List") {
        bool ok = position < 0 ? false : position == 0 ? (m_list.insertBeginning(value), true) : position == static_cast<int>(m_list.size()) ? (m_list.insertEnd(value), true) : m_list.insertAt(static_cast<std::size_t>(position), value);
        m_status = ok ? ("Inserted " + std::to_string(value) + " at position " + std::to_string(position) + ".") : "Position is outside the list bounds.";
    } else if (m_kind == "Stack") {
        m_stack.push(value);
        m_status = "Pushed " + std::to_string(value) + " onto the top.";
    } else if (m_kind == "Queue") {
        m_queue.enqueue(value);
        m_status = "Enqueued " + std::to_string(value) + " at the rear.";
    } else {
        constexpr int maximumDepth = 3;
        if (m_tree.insertionDepth(value) > maximumDepth) {
            m_status = "Cannot insert: the tree visualizer supports at most four levels.";
        } else {
            const bool inserted = m_tree.insert(value);
            if (inserted) {
                m_traversing = false;
                m_traversal.clear();
                m_traversalIndex = -1;
            }
            m_status = inserted ? ("Inserted " + std::to_string(value) + " into the BST.") : "Duplicate values are ignored in this BST.";
        }
    }
}

void StructureController::remove(int position)
{
    if (m_kind == "Linked List") {
        const bool ok = m_list.eraseAt(position);
        m_status = ok ? ("Deleted the node at position " + std::to_string(position) + ".") : "Position is outside the list bounds.";
    } else if (m_kind == "Stack") {
        try {
            const int value = m_stack.pop();
            m_status = "Popped " + std::to_string(value) + " from the top.";
        } catch (const std::underflow_error&) {
            m_status = "Cannot pop: the stack is empty.";
        }
    } else if (m_kind == "Queue") {
        try {
            const int value = m_queue.dequeue();
            m_status = "Dequeued " + std::to_string(value) + " from the front.";
        } catch (const std::underflow_error&) {
            m_status = "Cannot dequeue: the queue is empty.";
        }
    } else {
        const bool removed = m_tree.erase(position);
        if (removed) {
            m_traversing = false;
            m_traversal.clear();
            m_traversalIndex = -1;
        }
        m_status = removed ? ("Deleted " + std::to_string(position) + " from the BST and repositioned affected nodes.") : (std::to_string(position) + " is not in the tree.");
    }
}

void StructureController::search(int value)
{
    if (m_kind == "Linked List") {
        int i = m_list.find(value);
        m_status = i < 0 ? (std::to_string(value) + " is not in the list.") : ("Found " + std::to_string(value) + " at position " + std::to_string(i) + ".");
    } else if (m_kind == "Binary Search Tree") {
        m_status = m_tree.contains(value) ? (std::to_string(value) + " exists in the tree.") : (std::to_string(value) + " is not in the tree.");
    } else {
        auto vals = values();
        m_status = "Front/top value is " + (vals.empty() ? "(empty)" : std::to_string(vals.front())) + ".";
    }
}

void StructureController::traverse(const std::string &order)
{
    m_traversing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    m_traversal.clear();
    m_traversalIndex = -1;
    if (m_kind != "Binary Search Tree") {
        std::ostringstream ss;
        auto vals = values();
        for (size_t i = 0; i < vals.size(); ++i) {
            if (i > 0) ss << " -> ";
            ss << vals[i];
        }
        m_status = "Current order: " + ss.str();
    } else {
        std::vector<int> v;
        if (order == "Preorder") v = m_tree.preorder();
        else if (order == "Postorder") v = m_tree.postorder();
        else if (order == "Level-order") v = m_tree.levelorder();
        else v = m_tree.inorder();

        m_traversal = v;
        m_traversalOrder = order;
        if (m_traversal.empty()) {
            m_status = "The tree is empty; there are no nodes to visit.";
        } else {
            m_traversalIndex = 0;
            m_status = order + ": visiting " + std::to_string(m_traversal.front()) + " (1 of " + std::to_string(m_traversal.size()) + ").";
            if (m_traversal.size() > 1) m_traversing = true;
        }
    }
}

void StructureController::nextTraversalStep()
{
    m_traversing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    if (m_traversalIndex < 0 || m_traversalIndex + 1 >= static_cast<int>(m_traversal.size())) return;
    ++m_traversalIndex;
    m_status = m_traversalOrder + ": visiting " + std::to_string(traversalValue()) + " (" + std::to_string(m_traversalIndex + 1) + " of " + std::to_string(m_traversal.size()) + ").";
}

void StructureController::previousTraversalStep()
{
    m_traversing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    if (m_traversalIndex <= 0) return;
    --m_traversalIndex;
    m_status = m_traversalOrder + ": revisiting " + std::to_string(traversalValue()) + " (" + std::to_string(m_traversalIndex + 1) + " of " + std::to_string(m_traversal.size()) + ").";
}

void StructureController::restartTraversal()
{
    m_traversing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    if (m_traversal.empty()) return;
    m_traversalIndex = 0;
    m_status = m_traversalOrder + ": restarted at " + std::to_string(traversalValue()) + " (1 of " + std::to_string(m_traversal.size()) + ").";
}

bool StructureController::update(std::chrono::milliseconds elapsed)
{
    if (!m_traversing) return false;
    m_elapsedSinceStep += elapsed;
    if (m_elapsedSinceStep >= std::chrono::milliseconds(650)) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        if (m_traversalIndex + 1 < static_cast<int>(m_traversal.size())) {
            ++m_traversalIndex;
            m_status = m_traversalOrder + ": visited " + std::to_string(m_traversalIndex + 1) + " of " + std::to_string(m_traversal.size()) + " nodes.";
            if (m_traversalIndex + 1 >= static_cast<int>(m_traversal.size())) {
                m_traversing = false;
            }
            return true;
        } else {
            m_traversing = false;
            return true;
        }
    }
    return false;
}
