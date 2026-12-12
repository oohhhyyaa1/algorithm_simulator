#include "graphcontroller.h"
#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

std::string GraphController::algorithm() const { return m_algorithm; }
int GraphController::stepIndex() const { return m_index; }
int GraphController::stepCount() const { return static_cast<int>(m_steps.size()); }
bool GraphController::playing() const { return m_playing; }
double GraphController::speed() const { return m_speed; }
const std::vector<GraphEdge> &GraphController::edgeList() const { return m_edges; }
int GraphController::nodeCount() const { return m_nodeCount; }
int GraphController::startNode() const { return m_startNode; }
std::string GraphController::lastError() const { return m_lastError; }

GraphController::GraphController()
{
    m_edges = {{0,1,4},{0,2,2},{1,3,5},{2,3,1},{2,4,7},{3,5,2},{4,5,1},{5,6,3}};
    run(0);
}

void GraphController::setAlgorithm(const std::string &a)
{
    if (m_algorithm == a) return;
    m_algorithm = a;
    run(m_startNode);
}

void GraphController::setSpeed(double speed)
{
    m_speed = std::max(0.5, std::min(speed, 3.0));
}

const GraphStep& GraphController::current() const
{
    static const GraphStep empty;
    if (m_steps.empty()) return empty;
    int idx = std::max(0, std::min(m_index, static_cast<int>(m_steps.size()) - 1));
    return m_steps[idx];
}

const std::vector<int>& GraphController::visited() const { return current().visited; }
const std::vector<int>& GraphController::discovered() const { return current().discovered; }
int GraphController::active() const { return current().active; }
int GraphController::edgeTo() const { return current().edgeTo; }
std::string GraphController::narration() const { return current().narration; }
int GraphController::edgesExamined() const { return current().edges; }

std::vector<std::string> GraphController::distances() const
{
    std::vector<std::string> a;
    for (auto d : current().distances) {
        if (d >= std::numeric_limits<long long>::max() / 8) a.push_back("∞");
        else a.push_back(std::to_string(d));
    }
    return a;
}

std::vector<std::string> GraphController::previousNodes() const
{
    std::vector<std::string> a;
    for (int node : current().previous) {
        if (node < 0) a.push_back("—");
        else a.push_back(std::to_string(node));
    }
    return a;
}

const std::vector<std::string>& GraphController::priorityQueue() const
{
    return current().priorityQueue;
}

GraphConfiguration GraphController::configuration() const
{
    return {m_nodeCount, m_startNode, m_edges};
}

bool GraphController::restoreConfiguration(const GraphConfiguration &config, std::string *errorMsg)
{
    if (config.nodeCount < 2 || config.nodeCount > 12 || config.startNode < 0 || config.startNode >= config.nodeCount || config.edges.size() > static_cast<size_t>(config.nodeCount * (config.nodeCount - 1) / 2)) {
        if (errorMsg) *errorMsg = "The saved graph configuration has invalid node or start-node values.";
        m_lastError = "The saved graph configuration has invalid node or start-node values.";
        return false;
    }
    std::vector<GraphEdge> restoredEdges;
    restoredEdges.reserve(config.edges.size());
    for (const auto &edge : config.edges) {
        int from = edge.from;
        int to = edge.to;
        int weight = edge.weight;
        if (from < 0 || to < 0 || from >= config.nodeCount || to >= config.nodeCount || from == to || weight < 0) {
            if (errorMsg) *errorMsg = "The saved graph contains an invalid edge.";
            m_lastError = "The saved graph contains an invalid edge.";
            return false;
        }
        bool duplicate = std::any_of(restoredEdges.cbegin(), restoredEdges.cend(), [from, to](const GraphEdge &candidate) {
            return (candidate.from == from && candidate.to == to) || (candidate.from == to && candidate.to == from);
        });
        if (duplicate) {
            if (errorMsg) *errorMsg = "The saved graph contains the same undirected edge more than once.";
            m_lastError = "The saved graph contains the same undirected edge more than once.";
            return false;
        }
        restoredEdges.push_back(edge);
    }
    m_edges = std::move(restoredEdges);
    m_nodeCount = config.nodeCount;
    run(config.startNode);
    return true;
}

std::vector<int> GraphController::shortestPathTo(int destination) const
{
    std::vector<int> path;
    if (m_algorithm != "Dijkstra's Shortest Path" || destination < 0 || destination >= static_cast<int>(current().distances.size()) || current().distances[destination] >= std::numeric_limits<long long>::max() / 8) return path;
    int node = destination;
    for (int remaining = static_cast<int>(current().previous.size()) + 1; remaining > 0 && node >= 0; --remaining) {
        path.insert(path.begin(), node);
        if (node >= static_cast<int>(current().previous.size())) return {};
        node = current().previous[node];
    }
    if (path.empty() || path.front() != m_steps.front().active) return {};
    return path;
}

void GraphController::run(int start)
{
    if (start < 0 || start >= m_nodeCount) {
        m_lastError = "Choose a start node from 0 to " + std::to_string(m_nodeCount - 1) + ".";
        return;
    }
    m_startNode = start;
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    m_lastError.clear();
    m_steps.clear();
    m_index = 0;
    const int n = m_nodeCount;
    std::vector<std::vector<std::pair<int, int>>> adj(n);
    for (auto e : m_edges) {
        adj[e.from].push_back({e.to, e.weight});
        adj[e.to].push_back({e.from, e.weight});
    }

    std::vector<bool> seen(n, false);
    std::vector<int> visitedNodes;
    std::vector<int> previous(n, -1);
    std::vector<std::string> queued;
    int examined = 0;
    std::vector<long long> dist(n, std::numeric_limits<long long>::max() / 4);

    auto save = [&](int active, int to, const std::string &text) {
        GraphStep s;
        s.active = active;
        s.edgeTo = to;
        s.visited = visitedNodes;
        for (int node = 0; node < n; ++node) {
            if (seen[node] || dist[node] < std::numeric_limits<long long>::max() / 8) {
                s.discovered.push_back(node);
            }
        }
        s.distances = dist;
        s.previous = previous;
        s.priorityQueue = queued;
        s.edges = examined;
        s.narration = text;
        m_steps.push_back(s);
    };

    if (m_algorithm == "Breadth-First Search") {
        std::queue<int> q;
        q.push(start);
        seen[start] = true;
        save(start, -1, "Start BFS at node " + std::to_string(start) + " and add it to the queue.");
        while (!q.empty()) {
            int v = q.front(); q.pop();
            visitedNodes.push_back(v);
            save(v, -1, "Visit node " + std::to_string(v) + ". Its unvisited neighbors join the queue.");
            for (auto [to, w] : adj[v]) {
                (void)w;
                ++examined;
                save(v, to, "Examine edge " + std::to_string(v) + " → " + std::to_string(to) + ".");
                if (!seen[to]) {
                    seen[to] = true;
                    q.push(to);
                }
            }
        }
    } else if (m_algorithm == "Depth-First Search") {
        std::function<void(int)> dfs = [&](int v) {
            seen[v] = true;
            visitedNodes.push_back(v);
            save(v, -1, "Visit node " + std::to_string(v) + " and explore its neighbors deeply.");
            for (auto [to, w] : adj[v]) {
                (void)w;
                ++examined;
                save(v, to, "Examine edge " + std::to_string(v) + " → " + std::to_string(to) + ".");
                if (!seen[to]) dfs(to);
            }
        };
        dfs(start);
    } else {
        using E = std::pair<long long, int>;
        std::priority_queue<E, std::vector<E>, std::greater<E>> q;
        auto snapshotQueue = [&]() {
            auto copy = q;
            queued.clear();
            while (!copy.empty()) {
                const auto [distance, node] = copy.top();
                copy.pop();
                queued.push_back(std::to_string(node) + ":" + std::to_string(distance));
            }
        };
        dist[start] = 0;
        q.push({0, start});
        snapshotQueue();
        save(start, -1, "Set the start node " + std::to_string(start) + " distance to 0 and enqueue it.");
        while (!q.empty()) {
            auto [d, v] = q.top(); q.pop();
            snapshotQueue();
            if (d != dist[v] || seen[v]) continue;
            seen[v] = true;
            visitedNodes.push_back(v);
            save(v, -1, "Settle node " + std::to_string(v) + " with distance " + std::to_string(d) + ".");
            for (auto [to, w] : adj[v]) {
                ++examined;
                save(v, to, "Check edge weight " + std::to_string(w) + " from " + std::to_string(v) + " to " + std::to_string(to) + ".");
                if (d + w < dist[to]) {
                    dist[to] = d + w;
                    previous[to] = v;
                    q.push({dist[to], to});
                    snapshotQueue();
                    save(v, to, "Update node " + std::to_string(to) + " distance to " + std::to_string(dist[to]) + " and add it to the priority queue.");
                }
            }
        }
    }
    GraphStep done = current();
    done.active = -1;
    done.edgeTo = -1;
    done.visited = visitedNodes;
    done.discovered.clear();
    for (int node = 0; node < n; ++node) {
        if (seen[node] || dist[node] < std::numeric_limits<long long>::max() / 8) {
            done.discovered.push_back(node);
        }
    }
    done.distances = dist;
    done.previous = previous;
    done.edges = examined;
    done.narration = m_algorithm + " complete.";
    m_steps.push_back(done);
}

void GraphController::next()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    if (m_index + 1 < static_cast<int>(m_steps.size())) ++m_index;
}

void GraphController::previous()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    if (m_index > 0) --m_index;
}

void GraphController::restart()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    m_index = 0;
}

void GraphController::playPause()
{
    if (m_playing) {
        m_playing = false;
    } else if (m_index + 1 < static_cast<int>(m_steps.size())) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        m_playing = true;
    }
}

void GraphController::startPlayback()
{
    if (!m_playing && m_index + 1 < static_cast<int>(m_steps.size())) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        m_playing = true;
    }
}

void GraphController::pausePlayback()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
}

bool GraphController::addEdge(int from, int to, int weight, std::string *errorMsg)
{
    const int maxUndirectedEdges = m_nodeCount * (m_nodeCount - 1) / 2;
    if (from < 0 || to < 0 || from >= m_nodeCount || to >= m_nodeCount || from == to || weight < 0) {
        std::string err = "Edge endpoints must be between 0 and " + std::to_string(m_nodeCount - 1) + ", endpoints must differ, and weight must be nonnegative.";
        if (errorMsg) *errorMsg = err;
        m_lastError = err;
        return false;
    }
    if (static_cast<int>(m_edges.size()) >= maxUndirectedEdges) {
        std::string err = "The graph already has all " + std::to_string(maxUndirectedEdges) + " possible undirected edges.";
        if (errorMsg) *errorMsg = err;
        m_lastError = err;
        return false;
    }
    for (const GraphEdge &edge : m_edges) {
        if ((edge.from == from && edge.to == to) || (edge.from == to && edge.to == from)) {
            std::string err = "That undirected edge already exists.";
            if (errorMsg) *errorMsg = err;
            m_lastError = err;
            return false;
        }
    }
    m_edges.push_back(GraphEdge{from, to, weight});
    run(m_startNode);
    return true;
}

bool GraphController::removeEdge(int from, int to, std::string *errorMsg)
{
    if (from < 0 || to < 0 || from >= m_nodeCount || to >= m_nodeCount || from == to) {
        std::string err = "Choose two different nodes from 0 to " + std::to_string(m_nodeCount - 1) + ".";
        if (errorMsg) *errorMsg = err;
        m_lastError = err;
        return false;
    }
    auto edge = std::find_if(m_edges.begin(), m_edges.end(), [from, to](const GraphEdge &candidate) {
        return (candidate.from == from && candidate.to == to) || (candidate.from == to && candidate.to == from);
    });
    if (edge == m_edges.end()) {
        std::string err = "There is no edge between those nodes to remove.";
        if (errorMsg) *errorMsg = err;
        m_lastError = err;
        return false;
    }
    m_edges.erase(edge);
    run(m_startNode);
    return true;
}

bool GraphController::addNode(std::string *errorMsg)
{
    constexpr int maximumNodes = 12;
    if (m_nodeCount >= maximumNodes) {
        std::string err = "The custom graph supports at most " + std::to_string(maximumNodes) + " nodes.";
        if (errorMsg) *errorMsg = err;
        m_lastError = err;
        return false;
    }
    ++m_nodeCount;
    run(m_startNode);
    return true;
}

bool GraphController::removeNode(int node, std::string *errorMsg)
{
    constexpr int minimumNodes = 2;
    if (node < 0 || node >= m_nodeCount) {
        std::string err = "Choose a node from 0 to " + std::to_string(m_nodeCount - 1) + ".";
        if (errorMsg) *errorMsg = err;
        m_lastError = err;
        return false;
    }
    if (m_nodeCount <= minimumNodes) {
        std::string err = "A graph must keep at least " + std::to_string(minimumNodes) + " nodes.";
        if (errorMsg) *errorMsg = err;
        m_lastError = err;
        return false;
    }
    m_edges.erase(std::remove_if(m_edges.begin(), m_edges.end(), [node](const GraphEdge &edge) {
        return edge.from == node || edge.to == node;
    }), m_edges.end());

    for (GraphEdge &edge : m_edges) {
        if (edge.from > node) --edge.from;
        if (edge.to > node) --edge.to;
    }
    --m_nodeCount;
    if (m_startNode > node) --m_startNode;
    else if (m_startNode == node) m_startNode = std::min(node, m_nodeCount - 1);
    run(m_startNode);
    return true;
}

bool GraphController::update(std::chrono::milliseconds elapsed)
{
    if (!m_playing) return false;
    m_elapsedSinceStep += elapsed;
    auto stepInterval = std::chrono::milliseconds(std::max(100, static_cast<int>(650.0 / m_speed)));
    if (m_elapsedSinceStep >= stepInterval) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        if (m_index + 1 < static_cast<int>(m_steps.size())) {
            ++m_index;
            return true;
        } else {
            m_playing = false;
            return true;
        }
    }
    return false;
}
