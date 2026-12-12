#include "algorithms/sortingalgorithms.h"
#include "engine/playbackcontroller.h"
#include "datastructures/structures.h"
#include "controllers/structurecontroller.h"
#include "controllers/graphcontroller.h"
#include "controllers/settingscontroller.h"
#include <iostream>
#include <cassert>
#include <algorithm>
#include <thread>
#include <chrono>

#define ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        std::cerr << "Assertion failed: " #cond " at " << __FILE__ << ":" << __LINE__ << std::endl; \
        std::exit(1); \
    } \
} while(0)

#define ASSERT_FALSE(cond) ASSERT_TRUE(!(cond))
#define ASSERT_EQ(a, b) ASSERT_TRUE((a) == (b))

void testSettings() {
    SettingsController settings;
    ASSERT_FALSE(settings.reducedMotion());
    ASSERT_EQ(settings.playbackSpeed(), 1.0);
    ASSERT_FALSE(settings.sidebarCollapsed());

    settings.setPlaybackSpeed(0.1);
    ASSERT_EQ(settings.playbackSpeed(), 0.5);
    settings.setPlaybackSpeed(4.0);
    ASSERT_EQ(settings.playbackSpeed(), 3.0);
    settings.setPlaybackSpeed(1.5);
    settings.setReducedMotion(true);
    settings.setSidebarCollapsed(true);

    ActivityItem quickSortActivity{"Sorting", "Quick Sort", "8, 3, -1"};
    settings.recordRecentActivity(quickSortActivity);
    ActivityItem searchAct{"Searching", "Binary Search", "1, 3, 8", 3, true};
    settings.recordRecentActivity(searchAct);
    ActivityItem graphAct{"Graphs", "Dijkstra's Shortest Path", "", -1, false, true, 3, 1, 2};
    settings.recordRecentActivity(graphAct);
    settings.recordRecentActivity(quickSortActivity);

    ASSERT_EQ(settings.recentActivities().size(), 3);
    ASSERT_EQ(settings.recentActivities().front().algorithm, "Quick Sort");

    settings.resetPreferences();
    ASSERT_FALSE(settings.reducedMotion());
    ASSERT_EQ(settings.playbackSpeed(), 1.0);
    ASSERT_FALSE(settings.sidebarCollapsed());
    ASSERT_TRUE(settings.recentActivities().empty());
}

void testSortingAndSearching() {
    const auto algorithms = SortingAlgorithms::names();
    const std::vector<std::vector<int>> cases = {
        {}, {5}, {2, 1}, {1, 2, 3, 4}, {4, 3, 2, 1}, {3, 1, 3, -2, 0, -2},
        {16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1}
    };

    for (const auto &algorithm : algorithms) {
        bool sawAlgorithmState = false;
        const int pseudocodeLineCount = (algorithm == "Bubble Sort") ? 7 : (algorithm == "Selection Sort" || algorithm == "Insertion Sort") ? 5 : 6;
        for (const auto &input : cases) {
            const auto trace = SortingAlgorithms::generate(algorithm, input);
            ASSERT_FALSE(trace.empty());
            ASSERT_TRUE(trace.front().values == input);
            ASSERT_TRUE(trace.back().complete);
            auto expected = input;
            std::sort(expected.begin(), expected.end());
            ASSERT_TRUE(trace.back().values == expected);

            for (const auto &step : trace) {
                ASSERT_EQ(step.values.size(), input.size());
                ASSERT_EQ(step.nodeIds.size(), input.size());
                ASSERT_TRUE(step.comparisons >= 0 && step.swaps >= 0 && step.writes >= 0);
                ASSERT_TRUE(step.variables.count("comparisons") > 0);
                ASSERT_TRUE(step.variables.count("array") > 0);
                ASSERT_TRUE(step.pseudocodeLine >= 0 && step.pseudocodeLine <= pseudocodeLineCount);
                ASSERT_FALSE(step.operation.empty());
                ASSERT_FALSE(step.narration.empty());
                ASSERT_FALSE(step.why.empty());
                sawAlgorithmState = sawAlgorithmState || (step.variables.count("i") > 0) || (step.variables.count("pivot") > 0) || (step.variables.count("key") > 0) || (step.variables.count("writeIndex") > 0);

                auto ids = step.nodeIds;
                std::sort(ids.begin(), ids.end());
                for (size_t i = 0; i < ids.size(); ++i) {
                    ASSERT_EQ(ids[i], static_cast<int>(i));
                }
                for (size_t i = 0; i < step.values.size(); ++i) {
                    ASSERT_EQ(step.values[i], input[step.nodeIds[i]]);
                }
            }
        }
        ASSERT_TRUE(sawAlgorithmState);
    }

    // Searching
    for (const std::string &algorithm : {"Linear Search", "Binary Search"}) {
        const std::vector<int> searchInput{9, 3, 5, 3, 1};
        for (int target : {3, 77}) {
            auto trace = SortingAlgorithms::search(algorithm, searchInput, target);
            ASSERT_FALSE(trace.empty());
            ASSERT_TRUE(trace.back().complete);
            for (const auto &step : trace) {
                ASSERT_EQ(step.nodeIds.size(), step.values.size());
                ASSERT_TRUE(step.variables.count("target") > 0);
                ASSERT_TRUE(step.variables.count("array") > 0);
                ASSERT_TRUE(step.pseudocodeLine >= 0 && step.pseudocodeLine <= (algorithm == "Linear Search" ? 4 : 6));
                ASSERT_FALSE(step.operation.empty());
                ASSERT_FALSE(step.narration.empty());
                ASSERT_FALSE(step.why.empty());
                for (size_t i = 0; i < step.values.size(); ++i) {
                    ASSERT_EQ(step.values[i], searchInput[step.nodeIds[i]]);
                }
            }
            ASSERT_TRUE(trace.back().comparisons <= 5);
            if (algorithm == "Binary Search") {
                ASSERT_TRUE(std::is_sorted(trace.back().values.begin(), trace.back().values.end()));
            }
            bool found = std::find(trace.back().values.begin(), trace.back().values.end(), target) != trace.back().values.end();
            ASSERT_EQ(trace.back().operation == "Target found", found);
        }

        const auto emptyTrace = SortingAlgorithms::search(algorithm, {}, 3);
        ASSERT_FALSE(emptyTrace.empty());
        ASSERT_TRUE(emptyTrace.back().complete);
        ASSERT_TRUE(emptyTrace.back().operation != "Target found");

        const auto singleTrace = SortingAlgorithms::search(algorithm, {3}, 3);
        ASSERT_TRUE(singleTrace.back().complete);
        ASSERT_TRUE(singleTrace.back().operation == "Target found");
    }
}

void testDataStructures() {
    SinglyLinkedList list;
    ASSERT_TRUE(list.insertAt(0, 5));
    ASSERT_TRUE(list.insertAt(1, 8));
    ASSERT_TRUE(list.insertAt(1, 6));
    ASSERT_TRUE((list.values() == std::vector<int>{5, 6, 8}));
    ASSERT_EQ(list.find(6), 1);
    ASSERT_FALSE(list.insertAt(5, 4));
    ASSERT_TRUE(list.eraseAt(1));
    ASSERT_FALSE(list.eraseAt(5));
    ASSERT_TRUE((list.values() == std::vector<int>{5, 8}));

    LinkedStack stack;
    bool underflow = false;
    try { stack.pop(); } catch (const std::underflow_error&) { underflow = true; }
    ASSERT_TRUE(underflow);
    stack.push(2);
    stack.push(7);
    ASSERT_EQ(stack.peek(), 7);
    ASSERT_EQ(stack.pop(), 7);
    ASSERT_EQ(stack.pop(), 2);

    LinkedQueue queue;
    underflow = false;
    try { queue.dequeue(); } catch (const std::underflow_error&) { underflow = true; }
    ASSERT_TRUE(underflow);
    queue.enqueue(3);
    queue.enqueue(9);
    ASSERT_EQ(queue.peek(), 3);
    ASSERT_EQ(queue.dequeue(), 3);
    ASSERT_EQ(queue.dequeue(), 9);
    ASSERT_TRUE(queue.hasValidEnds());

    BinarySearchTree tree;
    for (int v : {5, 3, 7, 2, 4, 6, 8}) ASSERT_TRUE(tree.insert(v));
    ASSERT_FALSE(tree.insert(5));
    ASSERT_TRUE(tree.contains(4));
    ASSERT_FALSE(tree.contains(9));
    ASSERT_TRUE((tree.inorder() == std::vector<int>{2, 3, 4, 5, 6, 7, 8}));
    ASSERT_TRUE((tree.preorder() == std::vector<int>{5, 3, 2, 4, 7, 6, 8}));
    ASSERT_TRUE((tree.postorder() == std::vector<int>{2, 4, 3, 6, 8, 7, 5}));
    ASSERT_TRUE((tree.levelorder() == std::vector<int>{5, 3, 7, 2, 4, 6, 8}));
    ASSERT_TRUE(tree.erase(2));
    ASSERT_FALSE(tree.contains(2));
    ASSERT_TRUE(tree.erase(3));
    ASSERT_TRUE((tree.inorder() == std::vector<int>{4, 5, 6, 7, 8}));
    ASSERT_TRUE(tree.erase(5));
    ASSERT_TRUE((tree.inorder() == std::vector<int>{4, 6, 7, 8}));
    ASSERT_FALSE(tree.erase(99));

    // StructureController
    StructureController controller;
    controller.reset();
    ASSERT_EQ(controller.values().size(), 0);
    controller.insert(4, 0);
    controller.insert(2, 1);
    ASSERT_EQ(controller.values().size(), 2);
    controller.remove(9);
    ASSERT_TRUE(controller.status().find("outside") != std::string::npos);
    ASSERT_EQ(controller.values().size(), 2);
    controller.remove(0);
    ASSERT_EQ(controller.values().size(), 1);

    controller.setKind("Stack");
    ASSERT_EQ(controller.values().size(), 3);
    controller.remove();
    ASSERT_EQ(controller.values().size(), 2);
    controller.insert(42);
    controller.search(0);
    ASSERT_EQ(controller.values().front(), 42);
    controller.remove();
    controller.remove();
    controller.remove();
    controller.remove();
    ASSERT_TRUE(controller.status().find("empty") != std::string::npos);

    controller.setKind("Queue");
    controller.reset();
    controller.insert(6);
    controller.insert(7);
    ASSERT_EQ(controller.values().size(), 2);
    ASSERT_EQ(controller.values()[1], 7);
    controller.remove();
    ASSERT_EQ(controller.values().size(), 1);

    controller.setKind("Binary Search Tree");
    ASSERT_EQ(controller.treeNodes().size(), 7);
    controller.traverse("Level-order");
    ASSERT_EQ(controller.traversalValue(), 8);
    ASSERT_EQ(controller.traversalIndex(), 0);
    ASSERT_EQ(controller.traversalCount(), 7);
    controller.update(std::chrono::milliseconds(500));
    controller.pauseTraversal();
    controller.resumeTraversal();
    ASSERT_FALSE(controller.update(std::chrono::milliseconds(200)));
    ASSERT_TRUE(controller.update(std::chrono::milliseconds(450)));
    ASSERT_EQ(controller.traversalIndex(), 1);
    controller.restartTraversal();
    ASSERT_EQ(controller.traversalIndex(), 0);
    controller.previousTraversalStep();
    ASSERT_EQ(controller.traversalIndex(), 0);
    controller.nextTraversalStep();
    ASSERT_EQ(controller.traversalIndex(), 1);
    ASSERT_EQ(controller.traversalValue(), 4);
    controller.previousTraversalStep();
    ASSERT_EQ(controller.traversalIndex(), 0);
    controller.restartTraversal();
    ASSERT_EQ(controller.traversalIndex(), 0);
    ASSERT_EQ(controller.traversalValue(), 8);

    controller.insert(1);
    ASSERT_EQ(controller.treeNodes().size(), 8);
    ASSERT_TRUE(controller.status().find("Inserted") != std::string::npos);
    controller.insert(-100);
    ASSERT_TRUE(controller.status().find("four levels") != std::string::npos);
    ASSERT_EQ(controller.treeNodes().size(), 8);

    controller.traverse("Inorder");
    ASSERT_EQ(controller.traversalCount(), 8);
    controller.remove(4);
    ASSERT_TRUE(controller.status().find("Deleted 4") != std::string::npos);
    ASSERT_EQ(controller.treeNodes().size(), 7);
    auto bstVals = controller.values();
    ASSERT_TRUE(std::find(bstVals.begin(), bstVals.end(), 4) == bstVals.end());
    ASSERT_EQ(controller.traversalCount(), 0);
    controller.remove(99);
    ASSERT_TRUE(controller.status().find("not in the tree") != std::string::npos);
}

void testGraph() {
    WeightedGraph graph(5);
    ASSERT_TRUE(graph.addEdge(0, 1, 4));
    ASSERT_TRUE(graph.addEdge(0, 2, 1));
    ASSERT_TRUE(graph.addEdge(2, 1, 2));
    ASSERT_TRUE(graph.addEdge(1, 3, 1));
    ASSERT_TRUE((graph.bfs(0) == std::vector<int>{0, 1, 2, 3}));
    ASSERT_TRUE((graph.dfs(0) == std::vector<int>{0, 1, 2, 3}));
    const auto distances = graph.dijkstra(0);
    ASSERT_TRUE(distances[0] == 0 && distances[1] == 3 && distances[2] == 1 && distances[3] == 4);
    ASSERT_TRUE(distances[4] > 1000000);
    ASSERT_FALSE(graph.addEdge(0, 4, -1));
    ASSERT_TRUE(graph.dijkstra(9).empty());

    GraphController graphController;
    const int stepCountBefore = graphController.stepCount();
    const std::string narrationBefore = graphController.narration();
    graphController.run(7);
    ASSERT_TRUE(graphController.lastError().find("start node") != std::string::npos);
    ASSERT_EQ(graphController.stepCount(), stepCountBefore);
    ASSERT_EQ(graphController.narration(), narrationBefore);
    graphController.run(0);
    ASSERT_TRUE(graphController.lastError().empty());

    GraphController timedGraph;
    timedGraph.startPlayback();
    ASSERT_FALSE(timedGraph.update(std::chrono::milliseconds(500)));
    timedGraph.pausePlayback();
    timedGraph.startPlayback();
    ASSERT_FALSE(timedGraph.update(std::chrono::milliseconds(200)));
    ASSERT_TRUE(timedGraph.update(std::chrono::milliseconds(450)));
    ASSERT_EQ(timedGraph.stepIndex(), 1);

    graphController.setSpeed(2.0);
    ASSERT_EQ(graphController.speed(), 2.0);
    graphController.setSpeed(4.0);
    ASSERT_EQ(graphController.speed(), 3.0);

    graphController.setAlgorithm("Dijkstra's Shortest Path");
    ASSERT_TRUE((graphController.priorityQueue() == std::vector<std::string>{"0:0"}));
    ASSERT_TRUE(graphController.visited().empty());
    ASSERT_TRUE((graphController.discovered() == std::vector<int>{0}));

    while (graphController.distances()[1] == "∞" && graphController.stepIndex() + 1 < graphController.stepCount()) {
        graphController.next();
    }
    ASSERT_EQ(graphController.distances()[1], "4");
    ASSERT_FALSE(graphController.priorityQueue().empty());
    auto visited = graphController.visited();
    ASSERT_TRUE(std::find(visited.begin(), visited.end(), 1) == visited.end());

    while (std::find(graphController.visited().begin(), graphController.visited().end(), 1) == graphController.visited().end() &&
           graphController.stepIndex() + 1 < graphController.stepCount()) {
        graphController.next();
    }
    visited = graphController.visited();
    ASSERT_TRUE(std::find(visited.begin(), visited.end(), 1) != visited.end());

    graphController.restart();
    while (graphController.stepIndex() + 1 < graphController.stepCount()) graphController.next();
    ASSERT_EQ(graphController.distances().size(), 7);
    ASSERT_EQ(graphController.distances()[6], "8");
    ASSERT_EQ(graphController.previousNodes()[6], "5");

    const auto shortestPath = graphController.shortestPathTo(6);
    ASSERT_TRUE((shortestPath == std::vector<int>{0, 2, 3, 5, 6}));
    ASSERT_TRUE(graphController.shortestPathTo(7).empty());

    graphController.run(1);
    while (graphController.stepIndex() + 1 < graphController.stepCount()) graphController.next();
    const auto rerunPath = graphController.shortestPathTo(6);
    ASSERT_FALSE(rerunPath.empty());
    ASSERT_EQ(rerunPath.front(), 1);
    ASSERT_EQ(rerunPath.back(), 6);

    const size_t edgeCountBefore = graphController.edgeList().size();
    ASSERT_FALSE(graphController.addEdge(2, 2, 1));
    ASSERT_FALSE(graphController.addEdge(0, 6, -1));
    ASSERT_EQ(graphController.edgeList().size(), edgeCountBefore);
    ASSERT_FALSE(graphController.addEdge(0, 9, 3));
    ASSERT_TRUE(graphController.addEdge(0, 6, 5));

    const size_t edgesWithAdded = graphController.edgeList().size();
    ASSERT_FALSE(graphController.removeEdge(0, 4));
    ASSERT_EQ(graphController.edgeList().size(), edgesWithAdded);
    while (graphController.stepIndex() + 1 < graphController.stepCount()) graphController.next();
    ASSERT_TRUE((graphController.shortestPathTo(6) == std::vector<int>{1, 0, 6}));

    ASSERT_TRUE(graphController.removeEdge(6, 0));
    ASSERT_EQ(graphController.edgeList().size(), edgesWithAdded - 1);
    while (graphController.stepIndex() + 1 < graphController.stepCount()) graphController.next();
    ASSERT_TRUE((graphController.shortestPathTo(6) == std::vector<int>{1, 3, 5, 6}));
    ASSERT_FALSE(graphController.removeEdge(0, 9));

    // Configuration save / restore
    GraphController configSource;
    ASSERT_TRUE(configSource.addNode());
    ASSERT_TRUE(configSource.addEdge(0, 7, 11));
    configSource.run(7);
    const auto savedConfig = configSource.configuration();

    GraphController configTarget;
    ASSERT_TRUE(configTarget.restoreConfiguration(savedConfig));
    ASSERT_EQ(configTarget.nodeCount(), 8);
    ASSERT_TRUE(configTarget.edgeList() == configSource.edgeList());
    ASSERT_EQ(configTarget.startNode(), 7);

    auto invalidConfig = savedConfig;
    invalidConfig.edges.push_back(invalidConfig.edges.front());
    ASSERT_FALSE(configTarget.restoreConfiguration(invalidConfig));

    // Maximum and editable graph
    GraphController editableGraph;
    editableGraph.setAlgorithm("Dijkstra's Shortest Path");
    ASSERT_TRUE(editableGraph.addNode());
    ASSERT_EQ(editableGraph.nodeCount(), 8);
    editableGraph.run(1);
    ASSERT_TRUE(editableGraph.addEdge(1, 7, 5));
    while (editableGraph.stepIndex() + 1 < editableGraph.stepCount()) editableGraph.next();
    ASSERT_TRUE((editableGraph.shortestPathTo(7) == std::vector<int>{1, 7}));
    ASSERT_TRUE(editableGraph.removeNode(2));
    ASSERT_EQ(editableGraph.nodeCount(), 7);
    while (editableGraph.stepIndex() + 1 < editableGraph.stepCount()) editableGraph.next();
    ASSERT_TRUE((editableGraph.shortestPathTo(6) == std::vector<int>{1, 6}));
    ASSERT_FALSE(editableGraph.removeNode(-1));
    ASSERT_FALSE(editableGraph.removeNode(editableGraph.nodeCount()));
    while (editableGraph.nodeCount() < 12) ASSERT_TRUE(editableGraph.addNode());
    ASSERT_FALSE(editableGraph.addNode());
    while (editableGraph.nodeCount() > 2) ASSERT_TRUE(editableGraph.removeNode(editableGraph.nodeCount() - 1));
    ASSERT_EQ(editableGraph.nodeCount(), 2);
    ASSERT_FALSE(editableGraph.removeNode(0));
}

void testPlaybackAndComparison() {
    PlaybackController playback;
    ASSERT_EQ(playback.values().size(), 7);
    ASSERT_EQ(playback.values()[0], 8);
    playback.previous();
    ASSERT_EQ(playback.stepIndex(), 0);
    playback.seek(-20);
    ASSERT_EQ(playback.stepIndex(), 0);

    const auto acceptedValues = playback.values();
    std::string err;
    ASSERT_FALSE(playback.sortInput("1, invalid, 3", &err));
    ASSERT_FALSE(err.empty());
    ASSERT_TRUE(playback.values() == acceptedValues);
    ASSERT_TRUE(playback.sortInput("9, 3, 5"));
    ASSERT_EQ(playback.values().size(), 3);

    PlaybackController searchPlayback;
    searchPlayback.selectAlgorithm("Linear Search");
    ASSERT_TRUE(searchPlayback.sortInput("9, 1, 5"));
    searchPlayback.setSearchTarget(1);
    ASSERT_EQ(searchPlayback.variables().at("target"), "1");
    ASSERT_TRUE(searchPlayback.narration().find("look for 1") != std::string::npos);

    playback.next();
    ASSERT_EQ(playback.stepIndex(), 1);
    ASSERT_TRUE(playback.variables().count("i") > 0);
    playback.previous();
    ASSERT_EQ(playback.stepIndex(), 0);
    ASSERT_TRUE(playback.variables().count("n") > 0);
    ASSERT_TRUE(playback.variables().count("i") == 0);
    playback.seek(3);
    ASSERT_EQ(playback.stepIndex(), 3);
    playback.restart();
    ASSERT_EQ(playback.stepIndex(), 0);

    playback.setSpeed(3.0);
    ASSERT_EQ(playback.speed(), 3.0);
    playback.setSpeed(20.0);
    ASSERT_EQ(playback.speed(), 3.0);
    playback.setSpeed(1.0);

    playback.playPause();
    ASSERT_TRUE(playback.playing());
    playback.update(std::chrono::milliseconds(700));
    ASSERT_TRUE(playback.stepIndex() > 0);
    const int pausedAt = playback.stepIndex();
    playback.pausePlayback();
    PlaybackController timedPlayback;
    timedPlayback.startPlayback();
    ASSERT_FALSE(timedPlayback.update(std::chrono::milliseconds(500)));
    timedPlayback.pausePlayback();
    timedPlayback.startPlayback();
    ASSERT_FALSE(timedPlayback.update(std::chrono::milliseconds(200)));
    ASSERT_TRUE(timedPlayback.update(std::chrono::milliseconds(450)));
    ASSERT_EQ(timedPlayback.stepIndex(), 1);
    ASSERT_FALSE(playback.playing());
    playback.update(std::chrono::milliseconds(500));
    ASSERT_EQ(playback.stepIndex(), pausedAt);
    playback.startPlayback();
    ASSERT_TRUE(playback.playing());
    playback.update(std::chrono::milliseconds(700));
    ASSERT_TRUE(playback.stepIndex() > pausedAt);
    playback.pausePlayback();

    playback.selectAlgorithm("Insertion Sort");
    ASSERT_FALSE(playback.playing());
    ASSERT_EQ(playback.stepIndex(), 0);
    ASSERT_EQ(playback.algorithm(), "Insertion Sort");
    playback.seek(playback.stepCount() - 2);
    playback.playPause();
    while (playback.playing()) {
        playback.update(std::chrono::milliseconds(700));
    }
    ASSERT_TRUE(playback.complete());
    ASSERT_FALSE(playback.playing());

    // Comparison
    PlaybackController compA, compB;
    compA.selectAlgorithm("Bubble Sort");
    compB.selectAlgorithm("Insertion Sort");
    ASSERT_TRUE(compA.sortInput("7, 2, 5, 2, -1"));
    ASSERT_TRUE(compB.sortInput("7, 2, 5, 2, -1"));
    ASSERT_TRUE(compA.values() == compB.values());
    ASSERT_TRUE(compA.stepCount() > 0 && compB.stepCount() > 0);
    compA.seek(compA.stepCount() - 1);
    compB.seek(compB.stepCount() - 1);
    ASSERT_TRUE(compA.complete() && compB.complete());
    ASSERT_TRUE(compA.values() == compB.values());
    ASSERT_TRUE(compA.comparisons() >= 0 && compB.comparisons() >= 0);

    compA.restart();
    compB.restart();
    compA.startPlayback();
    compB.pausePlayback();
    ASSERT_TRUE(compA.playing() && !compB.playing());
    compB.startPlayback();
    ASSERT_TRUE(compA.playing() && compB.playing());
    compA.pausePlayback();
    ASSERT_TRUE(!compA.playing() && compB.playing());
    compA.startPlayback();
    ASSERT_TRUE(compA.playing() && compB.playing());
    compA.pausePlayback();
    compB.pausePlayback();
}

int main() {
    std::cout << "Running settings tests..." << std::endl;
    testSettings();
    std::cout << "Settings tests passed!" << std::endl;

    std::cout << "Running sorting and searching tests..." << std::endl;
    testSortingAndSearching();
    std::cout << "Sorting and searching tests passed!" << std::endl;

    std::cout << "Running data structures tests..." << std::endl;
    testDataStructures();
    std::cout << "Data structures tests passed!" << std::endl;

    std::cout << "Running graph tests..." << std::endl;
    testGraph();
    std::cout << "Graph tests passed!" << std::endl;

    std::cout << "Running playback and comparison tests..." << std::endl;
    testPlaybackAndComparison();
    std::cout << "Playback and comparison tests passed!" << std::endl;

    std::cout << "\nALL TESTS PASSED SUCCESSFULLY!" << std::endl;
    return 0;
}
