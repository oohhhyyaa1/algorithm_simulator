#include "sortingalgorithms.h"
#include <algorithm>
#include <sstream>

static std::string describeSearchValues(const std::vector<int> &values)
{
    std::ostringstream ss;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i > 0) ss << ", ";
        ss << values[i];
    }
    return ss.str();
}

std::vector<ExecutionStep> SortingAlgorithms::search(const std::string &name, const std::vector<int> &input, int target)
{
    std::vector<ExecutionStep> steps;
    std::vector<int> values = input;
    std::vector<int> ids; 
    for (size_t i = 0; i < input.size(); ++i) ids.push_back(static_cast<int>(i));
    int comparisons = 0;

    auto frame = [&](int active, int low, int high, int line, const std::string &op, const std::string &narration) {
        ExecutionStep s; s.values = values; s.nodeIds = ids; s.activeA = active; s.activeB = (name == "Binary Search") ? high : -1;
        s.comparisons = comparisons; s.pseudocodeLine = line; s.operation = op; s.narration = narration;
        s.variables = {{"target", std::to_string(target)}, {"low", std::to_string(low)}, {"high", std::to_string(high)}, {"index", std::to_string(active)}, {"comparisons", std::to_string(comparisons)}, {"array", describeSearchValues(values)}};
        if (name == "Binary Search") s.variables["mid"] = std::to_string(active);
        s.why = name == "Linear Search" ? "Linear Search checks each value from left to right and stops when it finds the target or reaches the end."
                                        : "Binary Search keeps a sorted range and discards the half that cannot contain the target.";
        if (name == "Binary Search") s.narration += " Current bounds: low " + std::to_string(low) + ", high " + std::to_string(high) + ".";
        steps.push_back(s);
    };

    if (name == "Linear Search") {
        frame(-1, 0, static_cast<int>(values.size()) - 1, 0, "Ready to search", "Linear Search will look for " + std::to_string(target) + ".");
        int found = -1;
        for (size_t i = 0; i < values.size(); ++i) { 
            ++comparisons; 
            frame(static_cast<int>(i), 0, static_cast<int>(values.size()) - 1, 1, "Inspect value", "Check " + std::to_string(values[i]) + " against target " + std::to_string(target) + "."); 
            if (values[i] == target) { 
                found = static_cast<int>(i); 
                break; 
            } 
        }
        ExecutionStep done; 
        done.values = values; 
        done.nodeIds = ids; 
        done.comparisons = comparisons; 
        done.activeA = found; 
        done.pseudocodeLine = 3; 
        done.operation = found >= 0 ? "Target found" : "Target not found"; 
        done.narration = found >= 0 ? ("Found " + std::to_string(target) + " at index " + std::to_string(found) + " after " + std::to_string(comparisons) + " comparison(s).")
                                    : ("Target " + std::to_string(target) + " is not in the sequence."); 
        done.why = "Linear Search can stop at the first matching value. It has O(n) worst-case time and O(1) extra space."; 
        done.variables = {{"target", std::to_string(target)}, {"index", std::to_string(found)}, {"comparisons", std::to_string(comparisons)}, {"array", describeSearchValues(values)}}; 
        done.complete = true; 
        steps.push_back(done);
    } else {
        const bool sorted = std::is_sorted(values.begin(), values.end());
        if (!sorted) { 
            std::vector<std::pair<int, int>> pairs; 
            for (size_t i = 0; i < values.size(); ++i) pairs.push_back({values[i], ids[i]}); 
            std::stable_sort(pairs.begin(), pairs.end(), [](const auto &a, const auto &b){ return a.first < b.first; }); 
            for (size_t i = 0; i < pairs.size(); ++i) { values[i] = pairs[i].first; ids[i] = pairs[i].second; } 
            frame(-1, 0, static_cast<int>(values.size()) - 1, 0, "Prepare sorted input", "Binary Search requires sorted values, so the input is sorted first: " + describeSearchValues(values) + "."); 
        }
        int low = 0, high = static_cast<int>(values.size()) - 1, found = -1;
        while (low <= high) {
            int mid = low + (high - low) / 2;
            ++comparisons;
            frame(mid, low, high, 1, "Inspect midpoint", "Middle value " + std::to_string(values[mid]) + " is compared with target " + std::to_string(target) + ".");
            if (values[mid] == target) { found = mid; break; }
            if (values[mid] < target) low = mid + 1;
            else high = mid - 1;
        }
        ExecutionStep done;
        done.values = values;
        done.nodeIds = ids;
        done.comparisons = comparisons;
        done.activeA = found;
        done.pseudocodeLine = 4;
        done.operation = found >= 0 ? "Target found" : "Target not found";
        done.narration = found >= 0 ? ("Found " + std::to_string(target) + " at index " + std::to_string(found) + " after " + std::to_string(comparisons) + " comparison(s).")
                                    : ("Target " + std::to_string(target) + " is not in the sorted sequence.");
        done.why = "Each comparison removes half of the remaining search range, giving O(log n) time and O(1) extra space.";
        done.variables = {{"target", std::to_string(target)}, {"index", std::to_string(found)}, {"low", std::to_string(low)}, {"high", std::to_string(high)}, {"comparisons", std::to_string(comparisons)}, {"array", describeSearchValues(values)}};
        done.complete = true;
        steps.push_back(done);
    }
    return steps;
}
