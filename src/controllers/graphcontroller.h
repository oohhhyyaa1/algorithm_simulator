#pragma once

#include <vector>
#include <string>
#include <chrono>

struct GraphStep {
    int active = -1;
    int edgeTo = -1;
    std::vector<int> visited;
    std::vector<int> discovered;
    std::vector<long long> distances;
    std::vector<int> previous;
    std::vector<std::string> priorityQueue;
    int edges = 0;
    std::string narration;
};

struct GraphEdge {
    int from;
    int to;
    int weight;
    bool operator==(const GraphEdge &o) const {
        return from == o.from && to == o.to && weight == o.weight;
    }
};

struct GraphConfiguration {
    int nodeCount = 7;
    int startNode = 0;
    std::vector<GraphEdge> edges;
};

class GraphController {
public:
    explicit GraphController();

    std::string algorithm() const;
    void setAlgorithm(const std::string &a);

    const std::vector<int>& visited() const;
    const std::vector<int>& discovered() const;
    int active() const;
    int edgeTo() const;
    std::string narration() const;
    int edgesExamined() const;
    int stepIndex() const;
    int stepCount() const;
    bool playing() const;
    double speed() const;
    void setSpeed(double speed);

    std::vector<std::string> distances() const;
    std::vector<std::string> previousNodes() const;
    const std::vector<std::string>& priorityQueue() const;
    const std::vector<GraphEdge>& edgeList() const;
    int nodeCount() const;
    int startNode() const;

    void run(int start);
    void next();
    void previous();
    void restart();
    void playPause();
    void startPlayback();
    void pausePlayback();
    bool addEdge(int from, int to, int weight, std::string *errorMsg = nullptr);
    bool removeEdge(int from, int to, std::string *errorMsg = nullptr);
    bool addNode(std::string *errorMsg = nullptr);
    bool removeNode(int node, std::string *errorMsg = nullptr);
    std::vector<int> shortestPathTo(int destination) const;

    GraphConfiguration configuration() const;
    bool restoreConfiguration(const GraphConfiguration &config, std::string *errorMsg = nullptr);

    bool update(std::chrono::milliseconds elapsed);
    const GraphStep& current() const;

    std::string lastError() const;

private:
    std::vector<GraphEdge> m_edges;
    std::vector<GraphStep> m_steps;
    std::string m_algorithm = "Breadth-First Search";
    int m_nodeCount = 7;
    int m_startNode = 0;
    int m_index = 0;
    double m_speed = 1.0;
    bool m_playing = false;
    std::chrono::milliseconds m_elapsedSinceStep{0};
    std::string m_lastError;
};
