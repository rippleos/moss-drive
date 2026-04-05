/**
 * @file messages.h
 * @brief MOSS-Drive message types with serialization
 */

#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include <cstring>
#include <chrono>

namespace moss_drive {

// ============================================================================
// Base Message Interface
// ============================================================================

struct MessageBase {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    
    virtual ~MessageBase() = default;
    virtual std::vector<uint8_t> serialize() const = 0;
    virtual void deserialize(const std::vector<uint8_t>& data) = 0;
};

// ============================================================================
// Serialization Helpers
// ============================================================================

namespace detail {
    inline void serialize_string(std::vector<uint8_t>& buf, const std::string& str) {
        uint32_t len = str.size();
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&len), reinterpret_cast<const uint8_t*>(&len) + 4);
        buf.insert(buf.end(), str.begin(), str.end());
    }
    
    inline std::string deserialize_string(const std::vector<uint8_t>& buf, size_t& offset) {
        uint32_t len;
        std::memcpy(&len, buf.data() + offset, 4);
        offset += 4;
        std::string str(reinterpret_cast<const char*>(buf.data() + offset), len);
        offset += len;
        return str;
    }
}

// ============================================================================
// DetectedObjects
// ============================================================================

struct DetectedObject {
    std::string id;
    float x = 0, y = 0, z = 0;
    float velocity_x = 0, velocity_y = 0;
    float length = 0, width = 0, height = 0;
    float heading = 0;
    std::string type;
    float confidence = 0;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        detail::serialize_string(buf, id);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&x), reinterpret_cast<const uint8_t*>(&x) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&y), reinterpret_cast<const uint8_t*>(&y) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&z), reinterpret_cast<const uint8_t*>(&z) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&velocity_x), reinterpret_cast<const uint8_t*>(&velocity_x) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&velocity_y), reinterpret_cast<const uint8_t*>(&velocity_y) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&length), reinterpret_cast<const uint8_t*>(&length) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&width), reinterpret_cast<const uint8_t*>(&width) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&height), reinterpret_cast<const uint8_t*>(&height) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&heading), reinterpret_cast<const uint8_t*>(&heading) + 4);
        detail::serialize_string(buf, type);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&confidence), reinterpret_cast<const uint8_t*>(&confidence) + 4);
        return buf;
    }
    
    void deserialize(const std::vector<uint8_t>& buf) {
        size_t offset = 0;
        id = detail::deserialize_string(buf, offset);
        std::memcpy(&x, buf.data() + offset, 4); offset += 4;
        std::memcpy(&y, buf.data() + offset, 4); offset += 4;
        std::memcpy(&z, buf.data() + offset, 4); offset += 4;
        std::memcpy(&velocity_x, buf.data() + offset, 4); offset += 4;
        std::memcpy(&velocity_y, buf.data() + offset, 4); offset += 4;
        std::memcpy(&length, buf.data() + offset, 4); offset += 4;
        std::memcpy(&width, buf.data() + offset, 4); offset += 4;
        std::memcpy(&height, buf.data() + offset, 4); offset += 4;
        std::memcpy(&heading, buf.data() + offset, 4); offset += 4;
        type = detail::deserialize_string(buf, offset);
        std::memcpy(&confidence, buf.data() + offset, 4);
    }
};

struct DetectedObjects {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    std::vector<DetectedObject> objects;
    float detection_confidence = 0;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&timestamp_ns), reinterpret_cast<const uint8_t*>(&timestamp_ns) + 8);
        detail::serialize_string(buf, frame_id);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&sequence), reinterpret_cast<const uint8_t*>(&sequence) + 4);
        uint32_t count = objects.size();
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&count), reinterpret_cast<const uint8_t*>(&count) + 4);
        for (const auto& obj : objects) {
            auto obj_buf = obj.serialize();
            buf.insert(buf.end(), obj_buf.begin(), obj_buf.end());
        }
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&detection_confidence), reinterpret_cast<const uint8_t*>(&detection_confidence) + 4);
        return buf;
    }
};

// ============================================================================
// VehiclePose
// ============================================================================

struct VehiclePose {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "map";
    uint32_t sequence = 0;
    double x = 0, y = 0, z = 0;
    float roll = 0, pitch = 0, yaw = 0;
    float velocity = 0;
    double latitude = 0, longitude = 0;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&timestamp_ns), reinterpret_cast<const uint8_t*>(&timestamp_ns) + 8);
        detail::serialize_string(buf, frame_id);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&sequence), reinterpret_cast<const uint8_t*>(&sequence) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&x), reinterpret_cast<const uint8_t*>(&x) + 8);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&y), reinterpret_cast<const uint8_t*>(&y) + 8);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&z), reinterpret_cast<const uint8_t*>(&z) + 8);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&roll), reinterpret_cast<const uint8_t*>(&roll) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&pitch), reinterpret_cast<const uint8_t*>(&pitch) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&yaw), reinterpret_cast<const uint8_t*>(&yaw) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&velocity), reinterpret_cast<const uint8_t*>(&velocity) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&latitude), reinterpret_cast<const uint8_t*>(&latitude) + 8);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&longitude), reinterpret_cast<const uint8_t*>(&longitude) + 8);
        return buf;
    }
};

// ============================================================================
// Trajectory
// ============================================================================

struct Waypoint {
    double x = 0, y = 0;
    float velocity = 0;
    float acceleration = 0;
    float curvature = 0;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&x), reinterpret_cast<const uint8_t*>(&x) + 8);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&y), reinterpret_cast<const uint8_t*>(&y) + 8);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&velocity), reinterpret_cast<const uint8_t*>(&velocity) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&acceleration), reinterpret_cast<const uint8_t*>(&acceleration) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&curvature), reinterpret_cast<const uint8_t*>(&curvature) + 4);
        return buf;
    }
};

enum class TrajectoryType : uint8_t {
    EMERGENCY = 1,
    LANE_KEEPING = 2,
    LANE_CHANGE = 3,
    TURNING = 4
};

struct Trajectory {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "map";
    uint32_t sequence = 0;
    std::vector<Waypoint> waypoints;
    TrajectoryType type = TrajectoryType::LANE_KEEPING;
    float planning_time_ms = 0;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&timestamp_ns), reinterpret_cast<const uint8_t*>(&timestamp_ns) + 8);
        detail::serialize_string(buf, frame_id);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&sequence), reinterpret_cast<const uint8_t*>(&sequence) + 4);
        uint32_t count = waypoints.size();
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&count), reinterpret_cast<const uint8_t*>(&count) + 4);
        for (const auto& wp : waypoints) {
            auto wp_buf = wp.serialize();
            buf.insert(buf.end(), wp_buf.begin(), wp_buf.end());
        }
        uint8_t t = static_cast<uint8_t>(type);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&t), reinterpret_cast<const uint8_t*>(&t) + 1);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&planning_time_ms), reinterpret_cast<const uint8_t*>(&planning_time_ms) + 4);
        return buf;
    }
};

// ============================================================================
// ControlCommand
// ============================================================================

struct ControlCommand {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    float throttle = 0;
    float brake = 0;
    float steering = 0;
    uint32_t gear = 4;  // D
    bool hazard_lights = false;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&timestamp_ns), reinterpret_cast<const uint8_t*>(&timestamp_ns) + 8);
        detail::serialize_string(buf, frame_id);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&sequence), reinterpret_cast<const uint8_t*>(&sequence) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&throttle), reinterpret_cast<const uint8_t*>(&throttle) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&brake), reinterpret_cast<const uint8_t*>(&brake) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&steering), reinterpret_cast<const uint8_t*>(&steering) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&gear), reinterpret_cast<const uint8_t*>(&gear) + 4);
        uint8_t h = hazard_lights ? 1 : 0;
        buf.insert(buf.end(), h);
        return buf;
    }
};

// ============================================================================
// SafetyStatus
// ============================================================================

struct SafetyStatus {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    bool emergency_brake = false;
    bool collision_warning = false;
    float time_to_collision = 999.0f;
    float distance_to_obstacle = 999.0f;
    uint32_t warning_level = 0;
    std::string description = "NORMAL";
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&timestamp_ns), reinterpret_cast<const uint8_t*>(&timestamp_ns) + 8);
        detail::serialize_string(buf, frame_id);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&sequence), reinterpret_cast<const uint8_t*>(&sequence) + 4);
        uint8_t e = emergency_brake ? 1 : 0;
        uint8_t c = collision_warning ? 1 : 0;
        buf.insert(buf.end(), e);
        buf.insert(buf.end(), c);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&time_to_collision), reinterpret_cast<const uint8_t*>(&time_to_collision) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&distance_to_obstacle), reinterpret_cast<const uint8_t*>(&distance_to_obstacle) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&warning_level), reinterpret_cast<const uint8_t*>(&warning_level) + 4);
        detail::serialize_string(buf, description);
        return buf;
    }
};

}  // namespace moss_drive

// ============================================================================
// LaneMarkings (for perception_node)
// ============================================================================

namespace moss_drive {

struct LaneLine {
    std::vector<float> x, y;
    float confidence = 0;
    int line_id = 0;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        uint32_t count = x.size();
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&count), reinterpret_cast<const uint8_t*>(&count) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(x.data()), reinterpret_cast<const uint8_t*>(x.data()) + count * sizeof(float));
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(y.data()), reinterpret_cast<const uint8_t*>(y.data()) + count * sizeof(float));
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&confidence), reinterpret_cast<const uint8_t*>(&confidence) + 4);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&line_id), reinterpret_cast<const uint8_t*>(&line_id) + 4);
        return buf;
    }
};

struct LaneMarkings {
    uint64_t timestamp_ns = 0;
    std::string frame_id = "base_link";
    uint32_t sequence = 0;
    std::vector<LaneLine> left_lane;
    std::vector<LaneLine> right_lane;
    float lane_confidence = 0;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&timestamp_ns), reinterpret_cast<const uint8_t*>(&timestamp_ns) + 8);
        detail::serialize_string(buf, frame_id);
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&sequence), reinterpret_cast<const uint8_t*>(&sequence) + 4);
        
        uint32_t left_count = left_lane.size();
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&left_count), reinterpret_cast<const uint8_t*>(&left_count) + 4);
        for (const auto& lane : left_lane) {
            auto lane_buf = lane.serialize();
            buf.insert(buf.end(), lane_buf.begin(), lane_buf.end());
        }
        
        uint32_t right_count = right_lane.size();
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&right_count), reinterpret_cast<const uint8_t*>(&right_count) + 4);
        for (const auto& lane : right_lane) {
            auto lane_buf = lane.serialize();
            buf.insert(buf.end(), lane_buf.begin(), lane_buf.end());
        }
        
        buf.insert(buf.end(), reinterpret_cast<const uint8_t*>(&lane_confidence), reinterpret_cast<const uint8_t*>(&lane_confidence) + 4);
        return buf;
    }
};

}  // namespace moss_drive
