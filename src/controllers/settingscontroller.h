#pragma once

#include <string>
#include <vector>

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

    bool operator==(const ActivityItem &other) const;
};

class SettingsController {
public:
    SettingsController() = default;

    bool reducedMotion() const;
    void setReducedMotion(bool enabled);
    double playbackSpeed() const;
    void setPlaybackSpeed(double speed);
    bool sidebarCollapsed() const;
    void setSidebarCollapsed(bool collapsed);
    const std::vector<ActivityItem> &recentActivities() const;
    void recordRecentActivity(const ActivityItem &activity);
    void resetPreferences();

private:
    bool m_reducedMotion = false;
    double m_playbackSpeed = 1.0;
    bool m_sidebarCollapsed = false;
    std::vector<ActivityItem> m_activities;
};
