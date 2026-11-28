#pragma once

#include "engine/step.h"
#include <vector>
#include <string>

class BubbleSort {
public:
    static std::vector<ExecutionStep> generate(const std::vector<int> &input);
};

class SortingAlgorithms {
public:
    static std::vector<std::string> names();
    static std::vector<ExecutionStep> generate(const std::string &name, const std::vector<int> &input);
    static std::vector<ExecutionStep> search(const std::string &name, const std::vector<int> &input, int target);
};
