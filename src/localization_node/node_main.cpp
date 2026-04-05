/**
 * @file node_main.cpp
 * @brief Localization Node - publishes vehicle pose
 */

#include <csignal>
#include <iostream>
#include <thread>
#include <chrono>
#include <memory>
#include <random>
#include <cmath>
#include <cstdio>

#include "node_base_moss.h"
#include "moss_drive.pb.h"

using namespace moss_drive;

constexpr const char* TOPIC_POSE = "/localization/pose";

class LocalizationNode : public NodeBaseMoss {
public:
    LocalizationNode()
        : NodeBaseMoss("localization_node", false),
          sequence_(0) {
        x_ = 0.0; y_ = 0.0; z_ = 0.0;
        yaw_ = 0.0;
    }

    bool initImplementation() override {
        publisher_pose_ = create_publisher<moss_drive::VehiclePose>(TOPIC_POSE);

        if (!publisher_pose_) {
            get_logger()->error("Failed to create publisher");
            return false;
        }

        get_logger()->info("Publishing to: %s", TOPIC_POSE);
        return true;
    }

    void runMOSS() override {
        get_logger()->info("Starting main loop (100Hz)");

        while (running_ && get_moss_node()->is_running()) {
            auto now = std::chrono::system_clock::now();
            auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch()).count();

            publishPose(timestamp);

            if (sequence_ % 100 == 0) {
                get_logger()->info("Published pose (seq={})", sequence_);
            }

            sequence_++;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        get_logger()->info("Localization Node shutting down");
        get_moss_node()->stop();
    }

private:
    void publishPose(uint64_t timestamp) {
        static std::mt19937 gen{std::random_device{}()};
        static std::normal_distribution<float> noise{0.0f, 0.01f};

        moss_drive::VehiclePose msg;
        msg.mutable_header()->set_timestamp_ns(timestamp);
        msg.mutable_header()->set_frame_id("map");
        msg.mutable_header()->set_sequence(sequence_);

        float t = sequence_ * 0.001f;
        float radius = 10.0f;
        float speed = 5.0f;

        double px = x_ + radius * std::sin(t * speed / radius);
        double py = y_ + radius * (1.0f - std::cos(t * speed / radius));
        double pz = 0.0;
        float yaw = t * speed / radius;

        px += noise(gen);
        py += noise(gen);
        yaw += noise(gen) * 0.1f;

        msg.set_x(px);
        msg.set_y(py);
        msg.set_z(pz);
        msg.set_yaw(yaw);
        msg.set_roll(0.0f);
        msg.set_pitch(0.0f);
        msg.set_velocity(speed);
        msg.set_latitude(31.0 + py / 111320.0);
        msg.set_longitude(121.0 + px / (111320.0 * std::cos(31.0 * M_PI / 180.0)));

        publisher_pose_->publish(msg);
    }

    uint32_t sequence_;
    double x_, y_, z_;
    float yaw_;
    moss::mcom::topic::ProtoPublisherPtr<moss_drive::VehiclePose> publisher_pose_;
};

int main(int argc, char** argv) {
    printf("===========================================\n");
    printf("  Localization Node - MOSS-Drive\n");
    printf("===========================================\n");

    LocalizationNode node;

    if (!node.init()) {
        std::cerr << "Failed to initialize Localization Node\n";
        return 1;
    }

    node.run();

    return 0;
}
