#include "structures.h"

#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>

struct SinglyLinkedList::Node {
    int value;
    std::unique_ptr<Node> next;

    explicit Node(int nodeValue) : value(nodeValue) {}
};

SinglyLinkedList::SinglyLinkedList() = default;
SinglyLinkedList::~SinglyLinkedList() = default;
SinglyLinkedList::SinglyLinkedList(SinglyLinkedList &&) noexcept = default;
SinglyLinkedList &SinglyLinkedList::operator=(SinglyLinkedList &&) noexcept = default;

std::size_t SinglyLinkedList::size() const { return count; }

std::vector<int> SinglyLinkedList::values() const
{
    std::vector<int> result;
    for (const Node *node = head.get(); node; node = node->next.get()) {
        result.push_back(node->value);
    }
    return result;
}

void SinglyLinkedList::insertBeginning(int value)
{
    auto node = std::make_unique<Node>(value);
    node->next = std::move(head);
    head = std::move(node);
    ++count;
}

void SinglyLinkedList::insertEnd(int value)
{
    auto node = std::make_unique<Node>(value);
    Node *last = head.get();
    if (!last) {
        head = std::move(node);
    } else {
        while (last->next) last = last->next.get();
        last->next = std::move(node);
    }
    ++count;
}

bool SinglyLinkedList::insertAt(std::size_t index, int value)
{
    if (index > count) return false;
    if (index == 0) {
        insertBeginning(value);
        return true;
    }

    Node *previous = head.get();
    for (std::size_t i = 1; i < index; ++i) previous = previous->next.get();
    auto node = std::make_unique<Node>(value);
    node->next = std::move(previous->next);
    previous->next = std::move(node);
    ++count;
    return true;
}

bool SinglyLinkedList::eraseAt(std::size_t index)
{
    if (index >= count) return false;
    if (index == 0) {
        head = std::move(head->next);
    } else {
        Node *previous = head.get();
        for (std::size_t i = 1; i < index; ++i) previous = previous->next.get();
        previous->next = std::move(previous->next->next);
    }
    --count;
    return true;
}

int SinglyLinkedList::find(int value) const
{
    int index = 0;
    for (const Node *node = head.get(); node; node = node->next.get(), ++index) {
        if (node->value == value) return index;
    }
    return -1;
}

struct LinkedStack::Node {
    int value;
    std::unique_ptr<Node> next;

    explicit Node(int nodeValue) : value(nodeValue) {}
};

LinkedStack::LinkedStack() = default;
LinkedStack::~LinkedStack() = default;
LinkedStack::LinkedStack(LinkedStack &&) noexcept = default;
LinkedStack &LinkedStack::operator=(LinkedStack &&) noexcept = default;

std::size_t LinkedStack::size() const { return count; }
bool LinkedStack::empty() const { return count == 0; }

void LinkedStack::push(int value)
{
    auto node = std::make_unique<Node>(value);
    node->next = std::move(topNode);
    topNode = std::move(node);
    ++count;
}

int LinkedStack::pop()
{
    if (empty()) throw std::underflow_error("pop from empty stack");
    const int value = topNode->value;
    topNode = std::move(topNode->next);
    --count;
    return value;
}

int LinkedStack::peek() const
{
    if (empty()) throw std::underflow_error("peek at empty stack");
    return topNode->value;
}

std::vector<int> LinkedStack::values() const
{
    std::vector<int> result;
    for (const Node *node = topNode.get(); node; node = node->next.get()) {
        result.push_back(node->value);
    }
    return result;
}

struct LinkedQueue::Node {
    int value;
    Node *next = nullptr;

    explicit Node(int nodeValue) : value(nodeValue) {}
};

LinkedQueue::LinkedQueue() = default;

LinkedQueue::~LinkedQueue()
{
    clear();
}

std::size_t LinkedQueue::size() const { return count; }
bool LinkedQueue::empty() const { return count == 0; }

void LinkedQueue::enqueue(int value)
{
    Node *node = new Node(value);
    if (rearNode) rearNode->next = node;
    else frontNode = node;
    rearNode = node;
    ++count;
}

int LinkedQueue::dequeue()
{
    if (empty()) throw std::underflow_error("dequeue from empty queue");
    Node *node = frontNode;
    const int value = node->value;
    frontNode = node->next;
    if (!frontNode) rearNode = nullptr;
    delete node;
    --count;
    return value;
}

int LinkedQueue::peek() const
{
    if (empty()) throw std::underflow_error("peek at empty queue");
    return frontNode->value;
}

void LinkedQueue::clear()
{
    while (frontNode) {
        Node *next = frontNode->next;
        delete frontNode;
        frontNode = next;
    }
    rearNode = nullptr;
    count = 0;
}

std::vector<int> LinkedQueue::values() const
{
    std::vector<int> result;
    for (const Node *node = frontNode; node; node = node->next) {
        result.push_back(node->value);
    }
    return result;
}

bool LinkedQueue::hasValidEnds() const
{
    return (count == 0) == (frontNode == nullptr && rearNode == nullptr);
}

struct BinarySearchTree::Node {
    int value;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;

    explicit Node(int nodeValue) : value(nodeValue) {}
};

BinarySearchTree::BinarySearchTree() = default;
BinarySearchTree::~BinarySearchTree() = default;
BinarySearchTree::BinarySearchTree(BinarySearchTree &&) noexcept = default;
BinarySearchTree &BinarySearchTree::operator=(BinarySearchTree &&) noexcept = default;

bool BinarySearchTree::insert(int value)
{
    std::unique_ptr<Node> *link = &root;
    while (*link) {
        if ((*link)->value == value) return false;
        link = value < (*link)->value ? &(*link)->left : &(*link)->right;
    }
    *link = std::make_unique<Node>(value);
    return true;
}

int BinarySearchTree::insertionDepth(int value) const
{
    const Node *node = root.get();
    int depth = 0;
    while (node) {
        if (node->value == value) return depth;
        node = value < node->value ? node->left.get() : node->right.get();
        ++depth;
    }
    return depth;
}

bool BinarySearchTree::contains(int value) const
{
    const Node *node = root.get();
    while (node) {
        if (node->value == value) return true;
        node = value < node->value ? node->left.get() : node->right.get();
    }
    return false;
}

bool BinarySearchTree::erase(int value)
{
    std::unique_ptr<Node> *link = &root;
    while (*link && (*link)->value != value) {
        link = value < (*link)->value ? &(*link)->left : &(*link)->right;
    }
    if (!*link) return false;
    if (!(*link)->left) {
        *link = std::move((*link)->right);
    } else if (!(*link)->right) {
        *link = std::move((*link)->left);
    } else {
        Node *successor = (*link)->right.get();
        while (successor->left) successor = successor->left.get();
        (*link)->value = successor->value;
        std::unique_ptr<Node> *successorLink = &(*link)->right;
        while ((*successorLink)->left) successorLink = &(*successorLink)->left;
        *successorLink = std::move((*successorLink)->right);
    }
    return true;
}

std::vector<int> BinarySearchTree::inorder() const
{
    std::vector<int> result;
    const auto visit = [&](const auto &self, const Node *node) -> void {
        if (!node) return;
        self(self, node->left.get());
        result.push_back(node->value);
        self(self, node->right.get());
    };
    visit(visit, root.get());
    return result;
}

std::vector<int> BinarySearchTree::preorder() const
{
    std::vector<int> result;
    const auto visit = [&](const auto &self, const Node *node) -> void {
        if (!node) return;
        result.push_back(node->value);
        self(self, node->left.get());
        self(self, node->right.get());
    };
    visit(visit, root.get());
    return result;
}

std::vector<int> BinarySearchTree::postorder() const
{
    std::vector<int> result;
    const auto visit = [&](const auto &self, const Node *node) -> void {
        if (!node) return;
        self(self, node->left.get());
        self(self, node->right.get());
        result.push_back(node->value);
    };
    visit(visit, root.get());
    return result;
}

std::vector<int> BinarySearchTree::levelorder() const
{
    std::vector<int> result;
    if (!root) return result;
    std::queue<const Node *> nodes;
    nodes.push(root.get());
    while (!nodes.empty()) {
        const Node *node = nodes.front();
        nodes.pop();
        result.push_back(node->value);
        if (node->left) nodes.push(node->left.get());
        if (node->right) nodes.push(node->right.get());
    }
    return result;
}

std::vector<TreeVisualNode> BinarySearchTree::visual() const
{
    std::vector<TreeVisualNode> result;
    if (!root) return result;
    struct Entry { const Node *node; int depth; int position; };
    std::queue<Entry> nodes;
    nodes.push({root.get(), 0, 0});
    while (!nodes.empty()) {
        const Entry entry = nodes.front();
        nodes.pop();
        result.push_back({entry.node->value, entry.depth, entry.position});
        if (entry.node->left) nodes.push({entry.node->left.get(), entry.depth + 1, entry.position * 2});
        if (entry.node->right) nodes.push({entry.node->right.get(), entry.depth + 1, entry.position * 2 + 1});
    }
    return result;
}

WeightedGraph::WeightedGraph(int vertices) : edges(vertices > 0 ? static_cast<std::size_t>(vertices) : 0) {}

int WeightedGraph::size() const { return static_cast<int>(edges.size()); }

bool WeightedGraph::addEdge(int from, int to, int weight, bool undirected)
{
    if (from < 0 || to < 0 || from >= size() || to >= size() || weight < 0) return false;
    edges[from].push_back({to, weight});
    if (undirected) edges[to].push_back({from, weight});
    return true;
}

std::vector<int> WeightedGraph::bfs(int start) const
{
    if (start < 0 || start >= size()) return {};
    std::vector<bool> seen(edges.size());
    std::queue<int> nodes;
    std::vector<int> result;
    seen[start] = true;
    nodes.push(start);
    while (!nodes.empty()) {
        const int node = nodes.front();
        nodes.pop();
        result.push_back(node);
        for (const auto &edge : edges[node]) {
            const int next = edge.first;
            if (!seen[next]) {
                seen[next] = true;
                nodes.push(next);
            }
        }
    }
    return result;
}

std::vector<int> WeightedGraph::dfs(int start) const
{
    if (start < 0 || start >= size()) return {};
    std::vector<bool> seen(edges.size());
    std::vector<int> result;
    std::function<void(int)> visit = [&](int node) {
        seen[node] = true;
        result.push_back(node);
        for (const auto &edge : edges[node]) {
            if (!seen[edge.first]) visit(edge.first);
        }
    };
    visit(start);
    return result;
}

std::vector<long long> WeightedGraph::dijkstra(int start) const
{
    if (start < 0 || start >= size()) return {};
    const long long infinity = std::numeric_limits<long long>::max() / 4;
    std::vector<long long> distances(edges.size(), infinity);
    using Entry = std::pair<long long, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> nodes;
    distances[start] = 0;
    nodes.push({0, start});
    while (!nodes.empty()) {
        const auto [distance, node] = nodes.top();
        nodes.pop();
        if (distance != distances[node]) continue;
        for (const auto &edge : edges[node]) {
            const int next = edge.first;
            const int weight = edge.second;
            if (distance + weight < distances[next]) {
                distances[next] = distance + weight;
                nodes.push({distances[next], next});
            }
        }
    }
    return distances;
}
