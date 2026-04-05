/**
 * @file node_main.cpp
 * @brief Safety Monitor Node - monitors all safety-critical topics
 */

#include <csignal>
#include <iostream>
#include <thread>
#include <chrono>
#include <memory>
#include <cmath>
#include <cstdio>

#include "node_base_moss.h"
#include "moss_drive.pb.h"
#include "header.pb.h"

using namespace moss_drive;

constexpr const char* TOPIC_OBJECTS = "/perception/objects";
constexpr const char* TOPIC_POSE = "/localization/pose";
constexpr const char* TOPIC_CONTROL = "/control/cmd";
constexpr const char* TOPIC_SAFETY = "/safety/status";

class SafetyMonitorNode : public NodeBaseMoss {
public:
    SafetyMonitorNode()
        : NodeBaseMoss("safety_monitor_node", false),
          sequence_(0) {}

    bool initImplementation() override {
        sub_objects_ = create_subscriber<moss_drive::DetectedObjects>(
            TOPIC_OBJECTS,
            [this](const moss_drive::DetectedObjects& msg, uint64_t ts) {
                last_objects_ = msg;
                last_objects_ts_ = ts;
            });

        sub_pose_ = create_subscriber<moss_drive::VehiclePose>(
            TOPIC_POSE,
            [this](const moss_drive::VehiclePose& msg, uint64_t ts) {
                last_pose_ = msg;
                last_pose_ts_ = ts;
            });

        sub_control_ = create_subscriber<moss_drive::ControlCommand>(
            TOPIC_CONTROL,
            [this](const moss_drive::ControlCommand& msg, uint64_t ts) {
                last_control_ = msg;
                last_control_ts_ = ts;
            });

        publisher_safety_ = create_publisher<moss_drive::SafetyStatus>(TOPIC_SAFETY);

        if (!sub_objects_ || !sub_pose_ || !sub_control_ || !publisher_safety_) {
            get_logger()->error("Failed to create publishers or subscribers");
            return false;
        }

        get_logger()->info("Subscribing to: %s, %s, %s", TOPIC_OBJECTS, TOPIC_POSE, TOPIC_CONTROL);
        get_logger()->info("Publishing to: %s", TOPIC_SAFETY);
        return true;
    }

    void runMOSS() override {
        get_logger()->info("Starting main loop (50Hz)");

        while (running_ && get_moss_node()->is_running()) {
            auto now = std::chrono::system_clock::now();
            auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch()).count();

            drainSubscribers();
            computeAndPublishSafety(timestamp);

            if (sequence_ % 50 == 0) {
                get_logger()->info("Status: %s (TTC=%.1fs, dist=%.1fm, level=%u)",
                    last_status_description_.c_str(),
                    last_ttc_,
                    last_dist_,
                    last_warning_level_);
            }

            sequence_++;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }

        get_logger()->info("Safety Monitor Node shutting down");
        get_moss_node()->stop();
    }

private:
    void drainSubscribers() {
        moss_drive::DetectedObjects objs;
        moss_drive::VehiclePose pose;
        moss_drive::ControlCommand cmd;
        uint64_t ts;

        while (sub_objects_->read(objs, &ts)) {
            last_objects_ = objs;
            last_objects_ts_ = ts;
        }
        while (sub_pose_->read(pose, &ts)) {
            last_pose_ = pose;
            last_pose_ts_ = ts;
        }
        while (sub_control_->read(cmd, &ts)) {
            last_control_ = cmd;
            last_control_ts_ = ts;
        }
    }

    void computeAndPublishSafety(uint64_t timestamp) {
        float min_ttc = 999.0f;
        float min_dist = 100.0f;
        bool collision_warning = false;
        bool emergency_brake = false;
        uint32_t warning_level = 0;

        if (last_objects_.objects_size() > 0 && last_pose_.velocity() >= 0.0f) {
            for (int i = 0; i < last_objects_.objects_size(); ++i) {
                const auto& obj = last_objects_.objects(i);
                float dist = std::sqrt(obj.x() * obj.x() + obj.y() * obj.y());
                if (dist < min_dist && dist > 0) {
                    min_dist = dist;
                    float rel_vel = std::abs(obj.velocity_x() - last_pose_.velocity());
                    if (rel_vel > 0.1f) {
                        min_ttc = dist / rel_vel;
                    } else {
                        min_ttc = 999.0f;
                    }
                }
                if (dist < 5.0f && std::abs(obj.y()) < 1.5f) {
                    collision_warning = true;
                }
            }
        }

        if (collision_warning || min_ttc < 2.0f) {
            warning_level = 3;
            emergency_brake = true;
        } else if (min_ttc < 5.0f) {
            warning_level = 2;
        } else if (min_ttc < 10.0f) {
            warning_level = 1;
        }

        std::string description;
        if (warning_level == 0) {
            description = "Normal operation";
        } else if (warning_level == 1) {
            description = "Caution: object detected";
        } else if (warning_level == 2) {
            description = "Warning: low TTC";
        } else {
            description = "EMERGENCY: collision imminent!";
        }

        moss_drive::SafetyStatus status;
        status.mutable_header()->set_timestamp_ns(timestamp);
        status.mutable_header()->set_frame_id("base_link");
        status.mutable_header()->set_sequence(sequence_);
        status.set_time_to_collision(min_ttc);
        status.set_distance_to_obstacle(min_dist);
        status.set_warning_level(warning_level);
        status.set_collision_warning(collision_warning);
        status.set_emergency_brake(emergency_brake);
        status.set_description(description);

        last_status_description_ = description;
        last_ttc_ = min_ttc;
        last_dist_ = min_dist;
        last_warning_level_ = warning_level;

        publisher_safety_->publish(status);
    }

    uint32_t sequence_;

    moss_drive::DetectedObjects last_objects_;
    uint64_t last_objects_ts_;
    moss_drive::VehiclePose last_pose_;
    uint64_t last_pose_ts_;
    moss_drive::ControlCommand last_control_;
    uint64_t last_control_ts_;

    std::string last_status_description_;
    float last_ttc_;
    float last_dist_;
    uint32_t last_warning_level_;

    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::DetectedObjects> sub_objects_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::VehiclePose> sub_pose_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::ControlCommand> sub_control_;
    moss::mcom::topic::ProtoPublisherPtr<moss_drive::SafetyStatus> publisher_safety_;
};

int main(int argc, char** argv) {
    printf("===========================================\n");
    printf("  Safety Monitor Node - MOSS-Drive\n");
    printf("===========================================\n");

    SafetyMonitorNode node;

    if (!node.init()) {
        std::cerr << "Failed to initialize Safety Monitor Node\n";
        return 1;
    }

    node.run();

    return 0;
}