/**
 * @file node_main.cpp
 * @brief Planning Node - subscribes to perception/localization, publishes trajectory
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

using namespace moss_drive;

constexpr const char* TOPIC_OBJECTS = "/perception/objects";
constexpr const char* TOPIC_LANES = "/perception/lanes";
constexpr const char* TOPIC_POSE = "/localization/pose";
constexpr const char* TOPIC_TRAJECTORY = "/planning/trajectory";

class PlanningNode : public NodeBaseMoss {
public:
    PlanningNode()
        : NodeBaseMoss("planning_node", false),
          sequence_(0) {}

    bool initImplementation() override {
        sub_objects_ = create_subscriber<moss_drive::DetectedObjects>(
            TOPIC_OBJECTS,
            [this](const moss_drive::DetectedObjects& msg, uint64_t ts) {
                last_objects_ = msg;
                last_objects_ts_ = ts;
            });

        sub_lanes_ = create_subscriber<moss_drive::LaneMarkings>(
            TOPIC_LANES,
            [this](const moss_drive::LaneMarkings& msg, uint64_t ts) {
                last_lanes_ = msg;
                last_lanes_ts_ = ts;
            });

        sub_pose_ = create_subscriber<moss_drive::VehiclePose>(
            TOPIC_POSE,
            [this](const moss_drive::VehiclePose& msg, uint64_t ts) {
                last_pose_ = msg;
                last_pose_ts_ = ts;
            });

        publisher_trajectory_ = create_publisher<moss_drive::Trajectory>(TOPIC_TRAJECTORY);

        if (!sub_objects_ || !sub_lanes_ || !sub_pose_ || !publisher_trajectory_) {
            get_logger()->error("Failed to create publishers or subscribers");
            return false;
        }

        get_logger()->info("Subscribing to: %s, %s, %s", TOPIC_OBJECTS, TOPIC_LANES, TOPIC_POSE);
        get_logger()->info("Publishing to: %s", TOPIC_TRAJECTORY);
        return true;
    }

    void runMOSS() override {
        get_logger()->info("Starting main loop (10Hz)");

        while (running_ && get_moss_node()->is_running()) {
            auto now = std::chrono::system_clock::now();
            auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch()).count();

            drainSubscribers();
            computeAndPublishTrajectory(timestamp);

            if (sequence_ % 10 == 0) {
                get_logger()->info("Planning: objs=%d, lanes=%d, pose=%d, waypoints=%d, type=%d",
                    last_objects_.objects_size(),
                    last_lanes_.left_lane_size() + last_lanes_.right_lane_size(),
                    last_pose_.header().frame_id().empty() ? 0 : 1,
                    last_trajectory_.waypoints_size(),
                    last_trajectory_.type());
            }

            sequence_++;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        get_logger()->info("Planning Node shutting down");
        get_moss_node()->stop();
    }

private:
    void drainSubscribers() {
        moss_drive::DetectedObjects objs;
        moss_drive::LaneMarkings lanes;
        moss_drive::VehiclePose pose;
        uint64_t ts;

        while (sub_objects_->read(objs, &ts)) {
            last_objects_ = objs;
            last_objects_ts_ = ts;
        }
        while (sub_lanes_->read(lanes, &ts)) {
            last_lanes_ = lanes;
            last_lanes_ts_ = ts;
        }
        while (sub_pose_->read(pose, &ts)) {
            last_pose_ = pose;
            last_pose_ts_ = ts;
        }
    }

    void computeAndPublishTrajectory(uint64_t timestamp) {
        const int num_waypoints = 20;
        const float spacing = 2.0f;
        const float target_velocity = 5.0f;

        bool has_pose = !last_pose_.header().frame_id().empty();
        bool has_lanes = last_lanes_.left_lane_size() > 0 && last_lanes_.right_lane_size() > 0;
        bool has_objs = last_objects_.objects_size() > 0;

        moss_drive::Trajectory traj;
        traj.mutable_header()->set_timestamp_ns(timestamp);
        traj.mutable_header()->set_frame_id("map");
        traj.mutable_header()->set_sequence(sequence_);
        traj.set_planning_time_ms(5.0f);
        traj.set_type(moss_drive::TRAJECTORY_TYPE_LANE_KEEPING);

        double base_x = 0.0;
        double base_y = 0.0;
        if (has_pose) {
            base_x = last_pose_.x();
            base_y = last_pose_.y();
        }

        for (int i = 0; i < num_waypoints; ++i) {
            auto* wp = traj.add_waypoints();
            wp->set_x(base_x + (i + 1) * spacing);
            wp->set_y(base_y);
            wp->set_velocity(target_velocity);
            wp->set_acceleration(0.0f);
            wp->set_curvature(0.0f);

            if (has_lanes) {
                const auto& left_lane = last_lanes_.left_lane(0);
                const auto& right_lane = last_lanes_.right_lane(0);
                if (left_lane.y_size() > 0 && right_lane.y_size() > 0) {
                    float lane_y = (left_lane.y(0) + right_lane.y(0)) / 2.0f;
                    wp->set_y(lane_y);
                }
            }
        }

        if (has_objs) {
            for (int i = 0; i < last_objects_.objects_size(); ++i) {
                const auto& obj = last_objects_.objects(i);
                if (obj.x() > 0 && obj.x() < 50 && std::abs(obj.y()) < 2.0f) {
                    traj.set_type(moss_drive::TRAJECTORY_TYPE_EMERGENCY);
                    break;
                }
            }
        }

        last_trajectory_ = traj;
        publisher_trajectory_->publish(traj);
    }

    uint32_t sequence_;

    moss_drive::DetectedObjects last_objects_;
    uint64_t last_objects_ts_;
    moss_drive::LaneMarkings last_lanes_;
    uint64_t last_lanes_ts_;
    moss_drive::VehiclePose last_pose_;
    uint64_t last_pose_ts_;
    moss_drive::Trajectory last_trajectory_;

    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::DetectedObjects> sub_objects_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::LaneMarkings> sub_lanes_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::VehiclePose> sub_pose_;
    moss::mcom::topic::ProtoPublisherPtr<moss_drive::Trajectory> publisher_trajectory_;
};

int main(int argc, char** argv) {
    printf("===========================================\n");
    printf("  Planning Node - MOSS-Drive\n");
    printf("===========================================\n");

    PlanningNode node;

    if (!node.init()) {
        std::cerr << "Failed to initialize Planning Node\n";
        return 1;
    }

    node.run();

    return 0;
}
