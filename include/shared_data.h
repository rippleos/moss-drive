/**
 * @file shared_data.h
 * @brief Shared data structures for simulation mode
 *
 * This file defines shared data buffers that simulate the data flow
 * between nodes when running in simulation mode.
 */

#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <chrono>
#include <vector>
#include <string>

namespace moss_drive {

// Thread-safe shared data for simulation
template<typename T>
class SharedData {
public:
    SharedData() : sequence_(0) {}

    void publish(const T& data) {
        std::lock_guard<std::mutex> lock(mutex_);
        data_ = data;
        timestamp_ = std::chrono::system_clock::now();
        sequence_.fetch_add(1);
    }

    bool consume(T& out_data) {
        std::lock_guard<std::mutex> lock(mutex_);
        uint32_t current_seq = sequence_.load();
        if (last_consumed_seq_.load() != current_seq) {
            out_data = data_;
            last_consumed_seq_.store(current_seq);
            return true;
        }
        return false;
    }

    bool has_new_data() const {
        return sequence_.load() != last_consumed_seq_.load();
    }

    uint32_t get_sequence() const { return sequence_.load(); }

private:
    T data_;
    std::mutex mutex_;
    std::atomic<uint32_t> sequence_{0};
    std::atomic<uint32_t> last_consumed_seq_{0};
    std::chrono::system_clock::time_point timestamp_;
};

// Detection data
struct DetectedObjectSim {
    std::string id;
    float x = 0, y = 0, z = 0;
    float velocity_x = 0, velocity_y = 0;
    float length = 4.0f, width = 1.8f, height = 1.5f;
    float heading = 0;
    std::string type = "car";
    float confidence = 0.9f;
};

struct DetectedObjectsSim {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    float detection_confidence = 0.9f;
    std::vector<DetectedObjectSim> objects;
};

struct LaneLineSim {
    int32_t line_id = 0;
    float confidence = 0.95f;
    std::vector<float> x, y;
};

struct LaneMarkingsSim {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    float lane_confidence = 0.95f;
    std::vector<LaneLineSim> left_lane, right_lane;
};

struct VehiclePoseSim {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "map";
    uint32_t sequence = 0;
    double x = 0, y = 0, z = 0;
    float roll = 0, pitch = 0, yaw = 0;
    float velocity = 0;
    double latitude = 0, longitude = 0;
};

struct WaypointSim {
    double x = 0, y = 0;
    float velocity = 5.0f;
    float acceleration = 0;
    float curvature = 0;
};

enum class TrajectoryTypeSim : int {
    UNKNOWN = 0,
    EMERGENCY = 1,
    LANE_KEEPING = 2,
    LANE_CHANGE = 3,
    TURNING = 4
};

struct TrajectorySim {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "map";
    uint32_t sequence = 0;
    std::vector<WaypointSim> waypoints;
    TrajectoryTypeSim type = TrajectoryTypeSim::LANE_KEEPING;
    float planning_time_ms = 0;
};

struct ControlCommandSim {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    float throttle = 0;
    float brake = 0;
    float steering = 0;
    uint32_t gear = 4;  // D
    bool hazard_lights = false;
};

struct SafetyStatusSim {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    bool emergency_brake = false;
    bool collision_warning = false;
    float time_to_collision = 999.0f;
    float distance_to_obstacle = 100.0f;
    uint32_t warning_level = 0;  // Normal
    std::string description = "Normal operation";
};

// Global shared data instances
extern SharedData<DetectedObjectsSim>& get_perception_objects();
extern SharedData<LaneMarkingsSim>& get_perception_lanes();
extern SharedData<VehiclePoseSim>& get_localization_pose();
extern SharedData<TrajectorySim>& get_planning_trajectory();
extern SharedData<ControlCommandSim>& get_control_cmd();
extern SharedData<SafetyStatusSim>& get_safety_status();

}  // namespace moss_drive
