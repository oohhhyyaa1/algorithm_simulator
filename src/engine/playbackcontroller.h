#pragma once

#include "engine/step.h"
#include <vector>
#include <string>
#include <chrono>
#include <functional>

class PlaybackController {
public:
    PlaybackController();

    const std::vector<int>& values() const;
    const std::vector<int>& nodePositions() const;
    int animationDuration() const;
    std::string operation() const;
    std::string narration() const;
    std::string why() const;
    const std::map<std::string, std::string>& variables() const;
    int activeA() const;
    int activeB() const;
    int pseudocodeLine() const;
    int comparisons() const;
    int swaps() const;
    int writes() const;
    int stepIndex() const { return m_index; }
    int stepCount() const { return static_cast<int>(m_steps.size()); }
    bool playing() const { return m_playing; }
    bool complete() const;
    double speed() const { return m_speed; }
    std::string algorithm() const { return m_algorithm; }
    int searchTarget() const { return m_searchTarget; }
    void setSpeed(double speed);

    bool sortInput(const std::string &text, std::string *errorMsg = nullptr);
    void selectAlgorithm(const std::string &name);
    void setSearchTarget(int target);
    void next();
    void previous();
    void restart();
    void playPause();
    void startPlayback();
    void pausePlayback();
    void seek(int index);

    // Call regularly in update loop to advance when playing
    bool update(std::chrono::milliseconds elapsed);

    const std::vector<ExecutionStep>& steps() const { return m_steps; }
    const ExecutionStep& current() const;

private:
    std::vector<ExecutionStep> m_steps;
    std::vector<int> m_input;
    std::vector<int> m_positions;
    int m_index = 0;
    double m_speed = 1.0;
    std::string m_algorithm = "Bubble Sort";
    int m_searchTarget = 6;
    bool m_playing = false;
    std::chrono::milliseconds m_elapsedSinceStep{0};

    void updatePositions();
};
