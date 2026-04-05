/**
 * @file perception_node_main.cpp
 * @brief Perception Node - publishes detected objects and lane markings
 */

#include <csignal>
#include <iostream>
#include <thread>
#include <chrono>
#include <memory>
#include <random>
#include <vector>
#include <cmath>
#include <cstdio>

#include "node_base_moss.h"
#include "moss_drive.pb.h"
#include "header.pb.h"

using namespace moss_drive;

constexpr const char* TOPIC_OBJECTS = "/perception/objects";
constexpr const char* TOPIC_LANES = "/perception/lanes";

class PerceptionNode : public NodeBaseMoss {
public:
    PerceptionNode()
        : NodeBaseMoss("perception_node", false),
          sequence_(0) {}

    bool initImplementation() override {
        publisher_objects_ = create_publisher<moss_drive::DetectedObjects>(TOPIC_OBJECTS);
        publisher_lanes_ = create_publisher<moss_drive::LaneMarkings>(TOPIC_LANES);

        if (!publisher_objects_ || !publisher_lanes_) {
            get_logger()->error("Failed to create publishers");
            return false;
        }

        get_logger()->info("Publishing to: %s, %s", TOPIC_OBJECTS, TOPIC_LANES);
        return true;
    }

    void runMOSS() override {
        get_logger()->info("Starting main loop (20Hz)");

        while (running_ && get_moss_node()->is_running()) {
            auto now = std::chrono::system_clock::now();
            auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch()).count();

            publishObjects(timestamp);
            publishLanes(timestamp);

            if (sequence_ % 100 == 0) {
                get_logger()->info("Published objects and lanes (seq={})", sequence_);
            }

            sequence_++;
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        get_logger()->info("Perception Node shutting down");
        get_moss_node()->stop();
    }

private:
    void publishObjects(uint64_t timestamp) {
        static std::mt19937 gen{std::random_device{}()};
        static std::uniform_real_distribution<float> x_dist{5.0f, 50.0f};
        static std::uniform_real_distribution<float> y_dist{-2.0f, 2.0f};
        static std::uniform_real_distribution<float> vx_dist{-1.0f, 1.0f};
        static std::uniform_real_distribution<float> conf_dist{0.75f, 0.98f};

        moss_drive::DetectedObjects msg;
        msg.mutable_header()->set_timestamp_ns(timestamp);
        msg.mutable_header()->set_frame_id("base_link");
        msg.mutable_header()->set_sequence(sequence_);
        msg.set_detection_confidence(conf_dist(gen));

        int num_objects = 2 + (sequence_ % 5);
        for (int i = 0; i < num_objects; ++i) {
            auto* obj = msg.add_objects();
            obj->set_id("obj_" + std::to_string(i));
            obj->set_x(x_dist(gen));
            obj->set_y(y_dist(gen));
            obj->set_z(0.0f);
            obj->set_velocity_x(vx_dist(gen));
            obj->set_velocity_y(0.0f);
            obj->set_length(4.0f + (i % 3) * 0.5f);
            obj->set_width(1.8f);
            obj->set_height(1.5f);
            obj->set_heading(0.0f);
            obj->set_type((i % 3 == 0) ? "pedestrian" : "car");
            obj->set_confidence(conf_dist(gen));
        }

        publisher_objects_->publish(msg);
    }

    void publishLanes(uint64_t timestamp) {
        moss_drive::LaneMarkings msg;
        msg.mutable_header()->set_timestamp_ns(timestamp);
        msg.mutable_header()->set_frame_id("base_link");
        msg.mutable_header()->set_sequence(sequence_);
        msg.set_lane_confidence(0.95f);

        for (int i = 0; i < 10; ++i) {
            auto* left = msg.add_left_lane();
            auto* right = msg.add_right_lane();
            left->set_line_id(1);
            right->set_line_id(2);
            left->set_confidence(0.95f);
            right->set_confidence(0.95f);

            for (int j = 0; j <= i; ++j) {
                left->add_x(j * 5.0f);
                left->add_y(-1.75f + j * 0.02f);
                right->add_x(j * 5.0f);
                right->add_y(1.75f - j * 0.02f);
            }
        }

        publisher_lanes_->publish(msg);
    }

    uint32_t sequence_;
    moss::mcom::topic::ProtoPublisherPtr<moss_drive::DetectedObjects> publisher_objects_;
    moss::mcom::topic::ProtoPublisherPtr<moss_drive::LaneMarkings> publisher_lanes_;
};

int main(int argc, char** argv) {
    printf("===========================================\n");
    printf("  Perception Node - MOSS-Drive\n");
    printf("===========================================\n");

    PerceptionNode node;

    if (!node.init()) {
        std::cerr << "Failed to initialize Perception Node\n";
        return 1;
    }

    node.run();

    return 0;
}
