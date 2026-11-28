#pragma once

#include <string>
#include <vector>
#include <map>

struct ExecutionStep {
    std::vector<int> values;
    std::vector<int> nodeIds;
    int activeA = -1;
    int activeB = -1;
    int pseudocodeLine = 0;
    int comparisons = 0;
    int swaps = 0;
    int writes = 0;
    std::string operation;
    std::string narration;
    std::string why;
    std::map<std::string, std::string> variables;
    bool complete = false;
};
