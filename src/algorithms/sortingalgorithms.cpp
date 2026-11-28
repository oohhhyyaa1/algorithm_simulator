#include "sortingalgorithms.h"
#include <algorithm>
#include <functional>
#include <sstream>

static std::string describeValues(const std::vector<int> &values)
{
    std::ostringstream ss;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i > 0) ss << ", ";
        ss << values[i];
    }
    return ss.str();
}

std::vector<std::string> SortingAlgorithms::names()
{
    return {"Bubble Sort", "Selection Sort", "Insertion Sort", "Merge Sort", "Quick Sort"};
}

std::vector<ExecutionStep> SortingAlgorithms::generate(const std::string &name, const std::vector<int> &input)
{
    if (name == "Bubble Sort") return BubbleSort::generate(input);
    if (name == "Linear Search" || name == "Binary Search") return search(name, input, 6);
    std::vector<ExecutionStep> steps;
    std::vector<int> a = input;
    std::vector<int> ids; 
    for (size_t i = 0; i < input.size(); ++i) ids.push_back(static_cast<int>(i));
    int comparisons = 0, swaps = 0, writes = 0;
    
    auto record = [&](int x, int y, int line, const std::string &op, const std::string &narration, const std::string &why, std::map<std::string, std::string> variables) {
        ExecutionStep s; s.values = a; s.nodeIds = ids; s.activeA = x; s.activeB = y; s.pseudocodeLine = line;
        s.comparisons = comparisons; s.swaps = swaps; s.writes = writes;
        variables["comparisons"] = std::to_string(comparisons);
        variables["swaps"] = std::to_string(swaps);
        variables["writes"] = std::to_string(writes);
        variables["array"] = describeValues(a);
        s.variables = variables; s.operation = op; s.narration = narration; s.why = why; steps.push_back(s);
    };

    {
        std::map<std::string, std::string> vars = {{"n", std::to_string(a.size())}};
        std::string narr = name + " is ready to sort " + std::to_string(a.size()) + " values.";
        record(-1, -1, 0, "Ready to sort", narr, "The algorithm trace records every meaningful operation so playback and rewind show the exact earlier state.", vars);
    }

    if (name == "Selection Sort") {
        for (size_t i = 0; i < a.size(); ++i) {
            size_t min = i;
            for (size_t j = i + 1; j < a.size(); ++j) {
                ++comparisons;
                std::string narr = "Comparing candidate minimum " + std::to_string(a[min]) + " with " + std::to_string(a[j]) + ".";
                record(static_cast<int>(min), static_cast<int>(j), 2, "Find minimum", narr, "Selection Sort scans the remaining suffix to find its smallest value.", {{"i", std::to_string(i)}, {"j", std::to_string(j)}, {"minIndex", std::to_string(min)}});
                if (a[j] < a[min]) min = j;
            }
            if (min != i) {
                int y = a[min];
                std::swap(a[i], a[min]);
                std::swap(ids[i], ids[min]);
                ++swaps; writes += 2;
                std::string narr = "Move the minimum " + std::to_string(y) + " into position " + std::to_string(i) + ".";
                record(static_cast<int>(i), static_cast<int>(min), 4, "Place minimum", narr, "Each pass places one minimum value at the beginning of the unsorted suffix.", {{"i", std::to_string(i)}, {"minIndex", std::to_string(min)}});
            }
        }
    } else if (name == "Insertion Sort") {
        for (size_t i = 1; i < a.size(); ++i) {
            size_t j = i;
            while (j > 0) {
                const int key = a[j];
                ++comparisons;
                std::string narr = "Compare key " + std::to_string(key) + " with its preceding value " + std::to_string(a[j - 1]) + ".";
                record(static_cast<int>(j - 1), static_cast<int>(j), 2, "Compare key", narr, "Insertion Sort grows a sorted prefix by moving the next value left until it reaches its correct position.", {{"i", std::to_string(i)}, {"j", std::to_string(j)}, {"key", std::to_string(key)}});
                if (a[j - 1] <= a[j]) break;
                std::swap(a[j - 1], a[j]);
                std::swap(ids[j - 1], ids[j]);
                ++swaps; writes += 2;
                std::string narr2 = "Move " + std::to_string(a[j - 1]) + " one position left past " + std::to_string(a[j]) + ".";
                record(static_cast<int>(j - 1), static_cast<int>(j), 3, "Swap key left", narr2, "The out-of-order adjacent pair swaps. This keeps each node visible and preserves the order of equal values.", {{"i", std::to_string(i)}, {"j", std::to_string(j - 1)}, {"key", std::to_string(a[j - 1])}});
                --j;
            }
        }
    } else {
        std::function<void(int, int)> quick = [&](int low, int high) {
            if (low >= high) return;
            int pivot = a[high], i = low;
            for (int j = low; j < high; ++j) {
                ++comparisons;
                std::string narr = "Compare " + std::to_string(a[j]) + " with pivot " + std::to_string(pivot) + ".";
                record(j, high, 2, "Compare with pivot", narr, "Lomuto partition moves values no greater than the pivot into the left partition.", {{"low", std::to_string(low)}, {"high", std::to_string(high)}, {"i", std::to_string(i)}, {"j", std::to_string(j)}, {"pivot", std::to_string(pivot)}});
                if (a[j] <= pivot) {
                    if (i != j) {
                        std::swap(a[i], a[j]);
                        std::swap(ids[i], ids[j]);
                        ++swaps; writes += 2;
                        std::string narr2 = "Move " + std::to_string(a[i]) + " into the left partition.";
                        record(i, j, 3, "Partition swap", narr2, "This swap maintains the partition invariant: values to the left are no greater than the pivot.", {{"low", std::to_string(low)}, {"high", std::to_string(high)}, {"i", std::to_string(i)}, {"j", std::to_string(j)}, {"pivot", std::to_string(pivot)}});
                    }
                    ++i;
                }
            }
            if (i != high) {
                std::swap(a[i], a[high]);
                std::swap(ids[i], ids[high]);
                ++swaps; writes += 2;
            }
            std::string narr3 = "Pivot " + std::to_string(pivot) + " is now in its final position.";
            record(i, high, 4, "Place pivot", narr3, "After partitioning, no value crosses the pivot's final position.", {{"low", std::to_string(low)}, {"high", std::to_string(high)}, {"pivotIndex", std::to_string(i)}, {"pivot", std::to_string(pivot)}});
            quick(low, i - 1);
            quick(i + 1, high);
        };
        if (name == "Quick Sort") quick(0, static_cast<int>(a.size()) - 1);
        else {
            std::function<void(int, int)> merge = [&](int lo, int hi) {
                if (hi - lo < 2) return;
                const int mid = (lo + hi) / 2;
                merge(lo, mid); merge(mid, hi);
                std::vector<int> left, leftIds, right, rightIds, merged, mergedIds;
                for (int p = lo; p < mid; ++p) { left.push_back(a[p]); leftIds.push_back(ids[p]); }
                for (int p = mid; p < hi; ++p) { right.push_back(a[p]); rightIds.push_back(ids[p]); }
                int l = 0, r = 0, k = lo;
                auto projectMergeState = [&] {
                    int p = lo;
                    for (size_t t = 0; t < merged.size(); ++t) { a[p] = merged[t]; ids[p++] = mergedIds[t]; }
                    for (size_t t = l; t < left.size(); ++t) { a[p] = left[t]; ids[p++] = leftIds[t]; }
                    for (size_t t = r; t < right.size(); ++t) { a[p] = right[t]; ids[p++] = rightIds[t]; }
                };
                while (l < static_cast<int>(left.size()) && r < static_cast<int>(right.size())) {
                    const int leftPosition = k;
                    const int rightPosition = k + (static_cast<int>(left.size()) - l);
                    ++comparisons;
                    std::string narr = "Choose between " + std::to_string(left[l]) + " and " + std::to_string(right[r]) + ".";
                    record(leftPosition, rightPosition, 4, "Merge compare", narr, "Merge Sort combines two sorted halves by repeatedly taking the smaller front value.", {{"lo", std::to_string(lo)}, {"mid", std::to_string(mid)}, {"hi", std::to_string(hi)}, {"leftIndex", std::to_string(l)}, {"rightIndex", std::to_string(r)}, {"writeIndex", std::to_string(k)}});
                    if (left[l] <= right[r]) { merged.push_back(left[l]); mergedIds.push_back(leftIds[l]); ++l; }
                    else { merged.push_back(right[r]); mergedIds.push_back(rightIds[r]); ++r; }
                    ++writes; ++k; projectMergeState();
                    std::string narr2 = "Write " + std::to_string(a[k - 1]) + " into the merged range.";
                    record(k - 1, -1, 5, "Write merged value", narr2, "The next smallest node moves into the output prefix while every remaining node stays visible.", {{"lo", std::to_string(lo)}, {"mid", std::to_string(mid)}, {"hi", std::to_string(hi)}, {"leftIndex", std::to_string(l)}, {"rightIndex", std::to_string(r)}, {"writeIndex", std::to_string(k - 1)}});
                }
                while (l < static_cast<int>(left.size())) {
                    merged.push_back(left[l]); mergedIds.push_back(leftIds[l]); ++l; ++writes; ++k; projectMergeState();
                    std::string narr3 = "Copy " + std::to_string(a[k - 1]) + " into the merged range.";
                    record(k - 1, -1, 6, "Copy remainder", narr3, "The remaining left-half values are already sorted, so they extend the merged output in order.", {{"lo", std::to_string(lo)}, {"mid", std::to_string(mid)}, {"hi", std::to_string(hi)}, {"leftIndex", std::to_string(l)}, {"rightIndex", std::to_string(r)}, {"writeIndex", std::to_string(k - 1)}});
                }
                while (r < static_cast<int>(right.size())) {
                    merged.push_back(right[r]); mergedIds.push_back(rightIds[r]); ++r; ++writes; ++k; projectMergeState();
                    std::string narr4 = "Copy " + std::to_string(a[k - 1]) + " into the merged range.";
                    record(k - 1, -1, 6, "Copy remainder", narr4, "The remaining right-half values are already sorted, so they extend the merged output in order.", {{"lo", std::to_string(lo)}, {"mid", std::to_string(mid)}, {"hi", std::to_string(hi)}, {"leftIndex", std::to_string(l)}, {"rightIndex", std::to_string(r)}, {"writeIndex", std::to_string(k - 1)}});
                }
            };
            merge(0, static_cast<int>(a.size()));
        }
    }
    ExecutionStep done; 
    done.values = a; 
    done.nodeIds = ids; 
    done.comparisons = comparisons; 
    done.swaps = swaps; 
    done.writes = writes; 
    done.variables = {{"n", std::to_string(a.size())}, {"comparisons", std::to_string(comparisons)}, {"swaps", std::to_string(swaps)}, {"writes", std::to_string(writes)}, {"array", describeValues(a)}}; 
    done.pseudocodeLine = 5; 
    done.operation = "Sort complete"; 
    done.narration = "Sorted. " + name + " used " + std::to_string(comparisons) + " comparisons, " + std::to_string(swaps) + " swaps, and " + std::to_string(writes) + " writes."; 
    done.why = "The algorithm's invariant is satisfied: the sequence is in ascending order."; 
    done.complete = true; 
    steps.push_back(done);
    return steps;
}

std::vector<ExecutionStep> BubbleSort::generate(const std::vector<int> &input)
{
    std::vector<ExecutionStep> steps;
    std::vector<int> values = input;
    int comparisons = 0;
    int swaps = 0;
    int writes = 0;

    ExecutionStep initial;
    initial.values = values;
    initial.nodeIds.resize(values.size()); 
    for (size_t i = 0; i < values.size(); ++i) initial.nodeIds[i] = static_cast<int>(i);
    initial.operation = "Ready to sort";
    initial.narration = "Bubble Sort is ready to process " + std::to_string(values.size()) + (values.size() == 1 ? " element." : " elements.");
    initial.why = "Bubble Sort compares neighboring values. An out-of-order pair is swapped, moving the larger value toward the end.";
    initial.variables = {{"n", std::to_string(values.size())}, {"comparisons", "0"}, {"swaps", "0"}, {"writes", "0"}, {"array", describeValues(values)}};
    steps.push_back(initial);

    for (int end = static_cast<int>(values.size()) - 1; end > 0; --end) {
        bool changed = false;
        for (int i = 0; i < end; ++i) {
            ++comparisons;
            ExecutionStep compare;
            compare.values = values; 
            compare.nodeIds = initial.nodeIds;
            compare.activeA = i;
            compare.activeB = i + 1;
            compare.pseudocodeLine = 4;
            compare.comparisons = comparisons;
            compare.swaps = swaps;
            compare.writes = writes;
            compare.variables = {{"i", std::to_string(i)}, {"end", std::to_string(end)}, {"comparisons", std::to_string(comparisons)}, {"swaps", std::to_string(swaps)}, {"writes", std::to_string(writes)}, {"array", describeValues(values)}};
            compare.operation = "Compare neighbors";
            compare.narration = "Comparing " + std::to_string(values[i]) + " and " + std::to_string(values[i + 1]) + ".";
            compare.why = "Bubble Sort checks adjacent pairs from left to right. The larger value in each out-of-order pair moves one position toward the end.";
            steps.push_back(compare);

            if (values[i] > values[i + 1]) {
                const int left = values[i];
                const int right = values[i + 1];
                std::swap(values[i], values[i + 1]);
                std::swap(initial.nodeIds[i], initial.nodeIds[i + 1]);
                ++swaps;
                writes += 2;
                changed = true;

                ExecutionStep sw;
                sw.values = values; 
                sw.nodeIds = initial.nodeIds;
                sw.activeA = i;
                sw.activeB = i + 1;
                sw.pseudocodeLine = 5;
                sw.comparisons = comparisons;
                sw.swaps = swaps;
                sw.writes = writes;
                sw.variables = {{"i", std::to_string(i)}, {"end", std::to_string(end)}, {"left", std::to_string(values[i])}, {"right", std::to_string(values[i + 1])}, {"comparisons", std::to_string(comparisons)}, {"swaps", std::to_string(swaps)}, {"writes", std::to_string(writes)}, {"array", describeValues(values)}};
                sw.operation = "Swap pair";
                sw.narration = std::to_string(left) + " is greater than " + std::to_string(right) + ", so the pair swaps. " + std::to_string(left) + " moves one place to the right.";
                sw.why = "The pair is out of ascending order. Exchanging " + std::to_string(left) + " and " + std::to_string(right) + " places the larger value farther toward its final position.";
                steps.push_back(sw);
            }
        }
        if (!changed)
            break;
    }

    ExecutionStep done;
    done.values = values; 
    done.nodeIds = initial.nodeIds;
    done.comparisons = comparisons;
    done.swaps = swaps;
    done.writes = writes;
    done.variables = {{"n", std::to_string(values.size())}, {"comparisons", std::to_string(comparisons)}, {"swaps", std::to_string(swaps)}, {"writes", std::to_string(writes)}, {"array", describeValues(values)}};
    done.pseudocodeLine = 4;
    done.operation = "Sort complete";
    done.narration = "Sorted. Bubble Sort used " + std::to_string(comparisons) + " comparisons and " + std::to_string(swaps) + " swaps.";
    done.why = "A pass with no swaps means every adjacent pair is already in order, so the full sequence is sorted.";
    done.complete = true;
    steps.push_back(done);
    return steps;
}
