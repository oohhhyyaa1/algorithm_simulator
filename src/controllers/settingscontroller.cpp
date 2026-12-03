#include "settingscontroller.h"

#include <algorithm>

bool ActivityItem::operator==(const ActivityItem &other) const
{
    return section == other.section && algorithm == other.algorithm && input == other.input &&
           target == other.target && hasTarget == other.hasTarget && hasGraph == other.hasGraph &&
           graphNodeCount == other.graphNodeCount && graphStartNode == other.graphStartNode &&
           graphDestinationNode == other.graphDestinationNode;
}

bool SettingsController::reducedMotion() const { return m_reducedMotion; }
void SettingsController::setReducedMotion(bool enabled) { m_reducedMotion = enabled; }
double SettingsController::playbackSpeed() const { return m_playbackSpeed; }

void SettingsController::setPlaybackSpeed(double speed)
{
    m_playbackSpeed = std::max(0.5, std::min(speed, 3.0));
}

bool SettingsController::sidebarCollapsed() const { return m_sidebarCollapsed; }
void SettingsController::setSidebarCollapsed(bool collapsed) { m_sidebarCollapsed = collapsed; }

const std::vector<ActivityItem> &SettingsController::recentActivities() const
{
    return m_activities;
}

void SettingsController::recordRecentActivity(const ActivityItem &activity)
{
    if (activity.section.empty() || activity.section.size() > 64 || activity.algorithm.size() > 64) return;

    ActivityItem normalized = activity;
    if (normalized.input.size() > 512) normalized.input = normalized.input.substr(0, 512);

    const auto existing = std::find(m_activities.begin(), m_activities.end(), normalized);
    if (existing != m_activities.end()) m_activities.erase(existing);

    m_activities.insert(m_activities.begin(), normalized);
    while (m_activities.size() > 10) m_activities.pop_back();
}

void SettingsController::resetPreferences()
{
    m_reducedMotion = false;
    m_playbackSpeed = 1.0;
    m_sidebarCollapsed = false;
    m_activities.clear();
}
