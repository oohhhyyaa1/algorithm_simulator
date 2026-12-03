#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

struct TreeVisualNode {
    int value;
    int depth;
    int position;
};

class SinglyLinkedList {
    struct Node;
public:
    SinglyLinkedList();
    ~SinglyLinkedList();
    SinglyLinkedList(SinglyLinkedList &&) noexcept;
    SinglyLinkedList &operator=(SinglyLinkedList &&) noexcept;
    SinglyLinkedList(const SinglyLinkedList &) = delete;
    SinglyLinkedList &operator=(const SinglyLinkedList &) = delete;

    std::size_t size() const;
    std::vector<int> values() const;
    void insertBeginning(int value);
    void insertEnd(int value);
    bool insertAt(std::size_t index, int value);
    bool eraseAt(std::size_t index);
    int find(int value) const;

private:
    std::unique_ptr<Node> head;
    std::size_t count = 0;
};

class LinkedStack {
    struct Node;
public:
    LinkedStack();
    ~LinkedStack();
    LinkedStack(LinkedStack &&) noexcept;
    LinkedStack &operator=(LinkedStack &&) noexcept;
    LinkedStack(const LinkedStack &) = delete;
    LinkedStack &operator=(const LinkedStack &) = delete;

    std::size_t size() const;
    bool empty() const;
    void push(int value);
    int pop();
    int peek() const;
    std::vector<int> values() const;

private:
    std::unique_ptr<Node> topNode;
    std::size_t count = 0;
};

class LinkedQueue {
    struct Node;
public:
    LinkedQueue();
    ~LinkedQueue();
    LinkedQueue(const LinkedQueue &) = delete;
    LinkedQueue &operator=(const LinkedQueue &) = delete;

    std::size_t size() const;
    bool empty() const;
    void enqueue(int value);
    int dequeue();
    int peek() const;
    void clear();
    std::vector<int> values() const;
    bool hasValidEnds() const;

private:
    Node *frontNode = nullptr;
    Node *rearNode = nullptr;
    std::size_t count = 0;
};

class BinarySearchTree {
    struct Node;
public:
    BinarySearchTree();
    ~BinarySearchTree();
    BinarySearchTree(BinarySearchTree &&) noexcept;
    BinarySearchTree &operator=(BinarySearchTree &&) noexcept;
    BinarySearchTree(const BinarySearchTree &) = delete;
    BinarySearchTree &operator=(const BinarySearchTree &) = delete;

    bool insert(int value);
    int insertionDepth(int value) const;
    bool contains(int value) const;
    bool erase(int value);
    std::vector<int> inorder() const;
    std::vector<int> preorder() const;
    std::vector<int> postorder() const;
    std::vector<int> levelorder() const;
    std::vector<TreeVisualNode> visual() const;

private:
    std::unique_ptr<Node> root;
};

class WeightedGraph {
public:
    explicit WeightedGraph(int vertices = 0);

    int size() const;
    bool addEdge(int from, int to, int weight, bool undirected = true);
    std::vector<int> bfs(int start) const;
    std::vector<int> dfs(int start) const;
    std::vector<long long> dijkstra(int start) const;

private:
    std::vector<std::vector<std::pair<int, int>>> edges;
};
