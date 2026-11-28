#pragma once

#include <string>
#include <vector>
#include <map>
#include <algorithm>

struct ActivityItem {
    std::string section;
    std::string algorithm;
    std::string input;
    int target = -1;
    bool hasTarget = false;
    bool hasGraph = false;
    int graphNodeCount = 0;
    int graphStartNode = 0;
    int graphDestinationNode = -1;

    bool operator==(const ActivityItem &o) const {
        return section == o.section && algorithm == o.algorithm && input == o.input &&
               target == o.target && hasTarget == o.hasTarget && hasGraph == o.hasGraph &&
               graphNodeCount == o.graphNodeCount && graphStartNode == o.graphStartNode &&
               graphDestinationNode == o.graphDestinationNode;
    }
};

class SettingsController {
public:
    SettingsController() = default;

    bool reducedMotion() const { return m_reducedMotion; }
    void setReducedMotion(bool enabled) { m_reducedMotion = enabled; }

    double playbackSpeed() const { return m_playbackSpeed; }
    void setPlaybackSpeed(double speed) {
        m_playbackSpeed = std::max(0.5, std::min(speed, 3.0));
    }

    bool sidebarCollapsed() const { return m_sidebarCollapsed; }
    void setSidebarCollapsed(bool collapsed) { m_sidebarCollapsed = collapsed; }

    const std::vector<ActivityItem>& recentActivities() const { return m_activities; }

    void recordRecentActivity(const ActivityItem &activity) {
        if (activity.section.empty() || activity.section.size() > 64 || activity.algorithm.size() > 64) return;
        ActivityItem normalized = activity;
        if (normalized.input.size() > 512) normalized.input = normalized.input.substr(0, 512);

        auto it = std::find(m_activities.begin(), m_activities.end(), normalized);
        if (it != m_activities.end()) m_activities.erase(it);

        m_activities.insert(m_activities.begin(), normalized);
        while (m_activities.size() > 10) m_activities.pop_back();
    }

    void resetPreferences() {
        m_reducedMotion = false;
        m_playbackSpeed = 1.0;
        m_sidebarCollapsed = false;
        m_activities.clear();
    }

private:
    bool m_reducedMotion = false;
    double m_playbackSpeed = 1.0;
    bool m_sidebarCollapsed = false;
    std::vector<ActivityItem> m_activities;
};
