/**
 * @file shared_data.cpp
 * @brief Shared data implementation
 */

#include "shared_data.h"

namespace moss_drive {

// Global shared data instances - these simulate the topic data flow
static SharedData<DetectedObjectsSim> g_perception_objects;
static SharedData<LaneMarkingsSim> g_perception_lanes;
static SharedData<VehiclePoseSim> g_localization_pose;
static SharedData<TrajectorySim> g_planning_trajectory;
static SharedData<ControlCommandSim> g_control_cmd;
static SharedData<SafetyStatusSim> g_safety_status;

SharedData<DetectedObjectsSim>& get_perception_objects() {
    return g_perception_objects;
}

SharedData<LaneMarkingsSim>& get_perception_lanes() {
    return g_perception_lanes;
}

SharedData<VehiclePoseSim>& get_localization_pose() {
    return g_localization_pose;
}

SharedData<TrajectorySim>& get_planning_trajectory() {
    return g_planning_trajectory;
}

SharedData<ControlCommandSim>& get_control_cmd() {
    return g_control_cmd;
}

SharedData<SafetyStatusSim>& get_safety_status() {
    return g_safety_status;
}

}  // namespace moss_drive
