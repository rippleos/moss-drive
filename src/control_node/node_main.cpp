/**
 * @file node_main.cpp
 * @brief Control Node - subscribes to planning trajectory, publishes control commands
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

constexpr const char* TOPIC_TRAJECTORY = "/planning/trajectory";
constexpr const char* TOPIC_POSE = "/localization/pose";
constexpr const char* TOPIC_CONTROL = "/control/cmd";

class ControlNode : public NodeBaseMoss {
public:
    ControlNode()
        : NodeBaseMoss("control_node", false),
          sequence_(0),
          current_velocity_(0.0f),
          last_error_(0.0f) {}

    bool initImplementation() override {
        sub_trajectory_ = create_subscriber<moss_drive::Trajectory>(
            TOPIC_TRAJECTORY,
            [this](const moss_drive::Trajectory& msg, uint64_t ts) {
                last_trajectory_ = msg;
                last_trajectory_ts_ = ts;
            });

        sub_pose_ = create_subscriber<moss_drive::VehiclePose>(
            TOPIC_POSE,
            [this](const moss_drive::VehiclePose& msg, uint64_t ts) {
                last_pose_ = msg;
                last_pose_ts_ = ts;
            });

        publisher_cmd_ = create_publisher<moss_drive::ControlCommand>(TOPIC_CONTROL);

        if (!sub_trajectory_ || !sub_pose_ || !publisher_cmd_) {
            get_logger()->error("Failed to create publishers or subscribers");
            return false;
        }

        get_logger()->info("Subscribing to: %s, %s", TOPIC_TRAJECTORY, TOPIC_POSE);
        get_logger()->info("Publishing to: %s", TOPIC_CONTROL);
        return true;
    }

    void runMOSS() override {
        get_logger()->info("Starting main loop (50Hz)");

        while (running_ && get_moss_node()->is_running()) {
            auto now = std::chrono::system_clock::now();
            auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch()).count();

            drainSubscribers();
            computeAndPublishControl(timestamp);

            if (sequence_ % 50 == 0) {
                float target_velocity = 5.0f;
                if (last_trajectory_.waypoints_size() > 0) {
                    target_velocity = last_trajectory_.waypoints(0).velocity();
                }
                get_logger()->info("Control: target=%.1f, current=%.1f, throttle=%.2f, brake=%.2f, steer=%.2f",
                    target_velocity, current_velocity_,
                    last_control_.throttle(), last_control_.brake(), last_control_.steering());
            }

            sequence_++;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }

        get_logger()->info("Control Node shutting down");
        get_moss_node()->stop();
    }

private:
    void drainSubscribers() {
        moss_drive::Trajectory traj;
        moss_drive::VehiclePose pose;
        uint64_t ts;

        while (sub_trajectory_->read(traj, &ts)) {
            last_trajectory_ = traj;
            last_trajectory_ts_ = ts;
        }
        while (sub_pose_->read(pose, &ts)) {
            last_pose_ = pose;
            last_pose_ts_ = ts;
        }
    }

    void computeAndPublishControl(uint64_t timestamp) {
        float target_velocity = 5.0f;
        if (last_trajectory_.waypoints_size() > 0) {
            target_velocity = last_trajectory_.waypoints(0).velocity();
        }

        float dt = 0.02f;
        float error = target_velocity - current_velocity_;
        float kp = 0.5f, ki = 0.1f, kd = 0.05f;
        float throttle = kp * error + ki * error * dt + kd * (error - last_error_) / dt;
        throttle = std::max(0.0f, std::min(1.0f, throttle));

        moss_drive::ControlCommand cmd;
        cmd.mutable_header()->set_timestamp_ns(timestamp);
        cmd.mutable_header()->set_frame_id("base_link");
        cmd.mutable_header()->set_sequence(sequence_);
        cmd.set_gear(4);
        cmd.set_hazard_lights(false);

        if (error < -0.5f) {
            cmd.set_brake(std::min(1.0f, -error * 0.3f));
            cmd.set_throttle(0.0f);
        } else {
            cmd.set_brake(0.0f);
            cmd.set_throttle(throttle);
        }

        float steering = 0.0f;
        if (last_trajectory_.waypoints_size() > 0) {
            steering = last_trajectory_.waypoints(0).curvature() * 0.5f;
        }
        cmd.set_steering(steering);

        if (last_trajectory_.type() == TRAJECTORY_TYPE_EMERGENCY) {
            cmd.set_brake(1.0f);
            cmd.set_throttle(0.0f);
            cmd.set_hazard_lights(true);
        }

        float acceleration = (cmd.throttle() - cmd.brake()) * 2.0f;
        current_velocity_ += acceleration * dt;
        current_velocity_ = std::max(0.0f, current_velocity_);
        last_error_ = error;

        last_control_ = cmd;
        publisher_cmd_->publish(cmd);
    }

    uint32_t sequence_;
    float current_velocity_;
    float last_error_;

    moss_drive::Trajectory last_trajectory_;
    uint64_t last_trajectory_ts_;
    moss_drive::VehiclePose last_pose_;
    uint64_t last_pose_ts_;
    moss_drive::ControlCommand last_control_;

    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::Trajectory> sub_trajectory_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::VehiclePose> sub_pose_;
    moss::mcom::topic::ProtoPublisherPtr<moss_drive::ControlCommand> publisher_cmd_;
};

int main(int argc, char** argv) {
    printf("===========================================\n");
    printf("  Control Node - MOSS-Drive\n");
    printf("===========================================\n");

    ControlNode node;

    if (!node.init()) {
        std::cerr << "Failed to initialize Control Node\n";
        return 1;
    }

    node.run();

    return 0;
}
