#include "playbackcontroller.h"
#include "algorithms/sortingalgorithms.h"
#include <algorithm>
#include <sstream>
#include <cctype>

static std::vector<std::string> splitTokens(const std::string &str) {
    std::vector<std::string> tokens;
    std::string cur;
    for (char c : str) {
        if (c == ',' || std::isspace(static_cast<unsigned char>(c))) {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) tokens.push_back(cur);
    return tokens;
}

PlaybackController::PlaybackController()
{
    sortInput("8, 3, 6, 1, 9, 4, 2");
}

int PlaybackController::stepIndex() const { return m_index; }
int PlaybackController::stepCount() const { return static_cast<int>(m_steps.size()); }
bool PlaybackController::playing() const { return m_playing; }
double PlaybackController::speed() const { return m_speed; }
std::string PlaybackController::algorithm() const { return m_algorithm; }
int PlaybackController::searchTarget() const { return m_searchTarget; }
const std::vector<ExecutionStep> &PlaybackController::steps() const { return m_steps; }

const ExecutionStep &PlaybackController::current() const
{
    static const ExecutionStep empty;
    if (m_steps.empty()) return empty;
    int idx = std::max(0, std::min(m_index, static_cast<int>(m_steps.size()) - 1));
    return m_steps[idx];
}

const std::vector<int>& PlaybackController::values() const
{
    return current().values;
}

const std::vector<int>& PlaybackController::nodePositions() const
{
    return m_positions;
}

int PlaybackController::animationDuration() const
{
    return std::max(90, static_cast<int>(380.0 / m_speed));
}

std::string PlaybackController::operation() const { return current().operation; }
std::string PlaybackController::narration() const { return current().narration; }
std::string PlaybackController::why() const { return current().why; }
const std::map<std::string, std::string>& PlaybackController::variables() const { return current().variables; }
int PlaybackController::activeA() const { return current().activeA; }
int PlaybackController::activeB() const { return current().activeB; }
int PlaybackController::pseudocodeLine() const { return current().pseudocodeLine; }
int PlaybackController::comparisons() const { return current().comparisons; }
int PlaybackController::swaps() const { return current().swaps; }
int PlaybackController::writes() const { return current().writes; }
bool PlaybackController::complete() const { return !m_steps.empty() && current().complete; }

void PlaybackController::setSpeed(double speed)
{
    m_speed = std::max(0.5, std::min(speed, 3.0));
}

void PlaybackController::updatePositions()
{
    const auto &ids = current().nodeIds;
    m_positions.resize(ids.size());
    for (size_t pos = 0; pos < ids.size(); ++pos) {
        if (ids[pos] >= 0 && ids[pos] < static_cast<int>(m_positions.size())) {
            m_positions[ids[pos]] = static_cast<int>(pos);
        }
    }
}

bool PlaybackController::sortInput(const std::string &text, std::string *errorMsg)
{
    auto tokens = splitTokens(text);
    if (tokens.empty()) {
        if (errorMsg) *errorMsg = "Enter at least one integer.";
        return false;
    }
    if (tokens.size() > 16) {
        if (errorMsg) *errorMsg = "Use 16 or fewer values to keep the nodes readable.";
        return false;
    }
    std::vector<int> input;
    for (const auto &token : tokens) {
        try {
            size_t idx = 0;
            int val = std::stoi(token, &idx);
            if (idx != token.size()) {
                if (errorMsg) *errorMsg = "Use whole numbers separated by commas or spaces.";
                return false;
            }
            input.push_back(val);
        } catch (...) {
            if (errorMsg) *errorMsg = "Use whole numbers separated by commas or spaces.";
            return false;
        }
    }
    m_input = input;
    m_playing = false;
    m_steps = (m_algorithm == "Linear Search" || m_algorithm == "Binary Search")
                  ? SortingAlgorithms::search(m_algorithm, input, m_searchTarget)
                  : SortingAlgorithms::generate(m_algorithm, input);
    m_index = 0;
    updatePositions();
    return true;
}

void PlaybackController::selectAlgorithm(const std::string &name)
{
    auto algos = SortingAlgorithms::names();
    bool found = (std::find(algos.begin(), algos.end(), name) != algos.end() || name == "Linear Search" || name == "Binary Search");
    if (!found) return;

    m_algorithm = name;
    m_steps = (m_algorithm == "Linear Search" || m_algorithm == "Binary Search")
                  ? SortingAlgorithms::search(m_algorithm, m_input, m_searchTarget)
                  : SortingAlgorithms::generate(m_algorithm, m_input);
    m_index = 0;
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    updatePositions();
}

void PlaybackController::setSearchTarget(int target)
{
    m_searchTarget = target;
    if (m_algorithm == "Linear Search" || m_algorithm == "Binary Search") {
        m_steps = SortingAlgorithms::search(m_algorithm, m_input, m_searchTarget);
        m_index = 0;
        m_playing = false;
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        updatePositions();
    }
}

void PlaybackController::next()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    if (m_index + 1 < static_cast<int>(m_steps.size())) ++m_index;
    updatePositions();
}

void PlaybackController::previous()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    if (m_index > 0) --m_index;
    updatePositions();
}

void PlaybackController::restart()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    m_index = 0;
    updatePositions();
}

void PlaybackController::playPause()
{
    if (m_playing) {
        m_playing = false;
    } else if (!complete()) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        m_playing = true;
    }
}

void PlaybackController::startPlayback()
{
    if (!complete() && !m_playing) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        m_playing = true;
    }
}

void PlaybackController::pausePlayback()
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
}

void PlaybackController::seek(int index)
{
    m_playing = false;
    m_elapsedSinceStep = std::chrono::milliseconds(0);
    m_index = std::max(0, std::min(index, std::max(0, static_cast<int>(m_steps.size()) - 1)));
    updatePositions();
}

bool PlaybackController::update(std::chrono::milliseconds elapsed)
{
    if (!m_playing) return false;
    m_elapsedSinceStep += elapsed;
    auto stepInterval = std::chrono::milliseconds(std::max(100, static_cast<int>(650.0 / m_speed)));
    if (m_elapsedSinceStep >= stepInterval) {
        m_elapsedSinceStep = std::chrono::milliseconds(0);
        if (m_index + 1 < static_cast<int>(m_steps.size())) {
            ++m_index;
            updatePositions();
            if (complete()) {
                m_playing = false;
            }
            return true;
        } else {
            m_playing = false;
            return true;
        }
    }
    return false;
}
