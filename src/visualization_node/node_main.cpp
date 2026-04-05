/**
 * @file node_main.cpp
 * @brief Visualization Node - subscribes to all topics and displays data
 */

#include <csignal>
#include <iostream>
#include <thread>
#include <chrono>
#include <memory>
#include <cstdio>
#include <cmath>

#include "node_base_moss.h"
#include "moss_drive.pb.h"
#include "header.pb.h"

using namespace moss_drive;

constexpr const char* TOPIC_OBJECTS = "/perception/objects";
constexpr const char* TOPIC_LANES = "/perception/lanes";
constexpr const char* TOPIC_POSE = "/localization/pose";
constexpr const char* TOPIC_TRAJECTORY = "/planning/trajectory";
constexpr const char* TOPIC_CONTROL = "/control/cmd";
constexpr const char* TOPIC_SAFETY = "/safety/status";

class VisualizationNode : public NodeBaseMoss {
public:
    VisualizationNode()
        : NodeBaseMoss("visualization_node", false),
          sequence_(0),
          last_stats_print_(0),
          data_counts{0, 0, 0, 0, 0, 0} {}

    bool initImplementation() override {
        sub_objects_ = create_subscriber<moss_drive::DetectedObjects>(
            TOPIC_OBJECTS,
            [this](const moss_drive::DetectedObjects& msg, uint64_t ts) {
                last_objects_ = msg;
                last_objects_ts_ = ts;
                data_counts[0]++;
            });

        sub_lanes_ = create_subscriber<moss_drive::LaneMarkings>(
            TOPIC_LANES,
            [this](const moss_drive::LaneMarkings& msg, uint64_t ts) {
                last_lanes_ = msg;
                last_lanes_ts_ = ts;
                data_counts[1]++;
            });

        sub_pose_ = create_subscriber<moss_drive::VehiclePose>(
            TOPIC_POSE,
            [this](const moss_drive::VehiclePose& msg, uint64_t ts) {
                last_pose_ = msg;
                last_pose_ts_ = ts;
                data_counts[2]++;
            });

        sub_trajectory_ = create_subscriber<moss_drive::Trajectory>(
            TOPIC_TRAJECTORY,
            [this](const moss_drive::Trajectory& msg, uint64_t ts) {
                last_trajectory_ = msg;
                last_trajectory_ts_ = ts;
                data_counts[3]++;
            });

        sub_control_ = create_subscriber<moss_drive::ControlCommand>(
            TOPIC_CONTROL,
            [this](const moss_drive::ControlCommand& msg, uint64_t ts) {
                last_control_ = msg;
                last_control_ts_ = ts;
                data_counts[4]++;
            });

        sub_safety_ = create_subscriber<moss_drive::SafetyStatus>(
            TOPIC_SAFETY,
            [this](const moss_drive::SafetyStatus& msg, uint64_t ts) {
                last_safety_ = msg;
                last_safety_ts_ = ts;
                data_counts[5]++;
            });

        if (!sub_objects_ || !sub_lanes_ || !sub_pose_ ||
            !sub_trajectory_ || !sub_control_ || !sub_safety_) {
            get_logger()->error("Failed to create subscribers");
            return false;
        }

        get_logger()->info("Subscribing to: %s, %s, %s, %s, %s, %s",
            TOPIC_OBJECTS, TOPIC_LANES, TOPIC_POSE,
            TOPIC_TRAJECTORY, TOPIC_CONTROL, TOPIC_SAFETY);
        return true;
    }

    void runMOSS() override {
        get_logger()->info("Starting main loop (10Hz monitoring)");

        while (running_ && get_moss_node()->is_running()) {
            drainSubscribers();

            if (sequence_ - last_stats_print_ >= 10) {
                printDashboard();
                last_stats_print_ = sequence_;
            }

            sequence_++;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        get_logger()->info("Visualization Node shutting down");
        get_moss_node()->stop();
    }

private:
    void drainSubscribers() {
        moss_drive::DetectedObjects objs;
        moss_drive::LaneMarkings lanes;
        moss_drive::VehiclePose pose;
        moss_drive::Trajectory traj;
        moss_drive::ControlCommand cmd;
        moss_drive::SafetyStatus safety;
        uint64_t ts;

        while (sub_objects_->read(objs, &ts)) {
            last_objects_ = objs;
            last_objects_ts_ = ts;
            data_counts[0]++;
        }
        while (sub_lanes_->read(lanes, &ts)) {
            last_lanes_ = lanes;
            last_lanes_ts_ = ts;
            data_counts[1]++;
        }
        while (sub_pose_->read(pose, &ts)) {
            last_pose_ = pose;
            last_pose_ts_ = ts;
            data_counts[2]++;
        }
        while (sub_trajectory_->read(traj, &ts)) {
            last_trajectory_ = traj;
            last_trajectory_ts_ = ts;
            data_counts[3]++;
        }
        while (sub_control_->read(cmd, &ts)) {
            last_control_ = cmd;
            last_control_ts_ = ts;
            data_counts[4]++;
        }
        while (sub_safety_->read(safety, &ts)) {
            last_safety_ = safety;
            last_safety_ts_ = ts;
            data_counts[5]++;
        }
    }

    void printDashboard() {
        printf("\n");
        printf("===========================================\n");
        printf("  MOSS-Drive System Status (seq=%u)\n", sequence_);
        printf("===========================================\n");
        printf("[Perception] objects: %d, lanes: %d\n",
            data_counts[0], data_counts[1]);
        printf("[Localization] pose: (%.2f, %.2f, %.2f), vel=%.1f m/s\n",
            last_pose_.x(), last_pose_.y(), last_pose_.z(), last_pose_.velocity());
        printf("[Planning] trajectory: %d waypoints, type=%d\n",
            last_trajectory_.waypoints_size(),
            static_cast<int>(last_trajectory_.type()));
        printf("[Control] throttle=%.2f, brake=%.2f, steer=%.2f\n",
            last_control_.throttle(), last_control_.brake(), last_control_.steering());
        printf("[Safety] %s (TTC=%.1fs, dist=%.1fm)\n",
            last_safety_.description().c_str(),
            last_safety_.time_to_collision(),
            last_safety_.distance_to_obstacle());

        printf("\n[Track View]\n");
        printTrackView();
        printf("\n");
    }

    void printTrackView() {
        const int width = 50;
        const int height = 20;
        const float scale = 2.0f;

        char grid[height][width];
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (y == height/2) grid[y][x] = '-';
                else if (y == height/2 - 2 || y == height/2 + 2) grid[y][x] = '=';
                else grid[y][x] = ' ';
            }
        }

        int vx = width / 2;
        int vy = height / 2;
        if (vx >= 0 && vx < width && vy >= 0 && vy < height) {
            grid[vy][vx] = 'V';
        }

        for (int i = 0; i < last_objects_.objects_size(); i++) {
            const auto& obj = last_objects_.objects(i);
            int ox = vx + static_cast<int>(obj.x() / scale);
            int oy = vy - static_cast<int>(obj.y() / scale);
            if (ox >= 0 && ox < width && oy >= 0 && oy < height) {
                grid[oy][ox] = 'O';
            }
        }

        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                printf("%c", grid[y][x]);
            }
            printf("\n");
        }
        printf("  N=%c S=%c W=%c E=%c\n", '^', 'v', '<', '>');
    }

    uint32_t sequence_;
    uint32_t last_stats_print_;
    int data_counts[6];

    moss_drive::DetectedObjects last_objects_;
    uint64_t last_objects_ts_;
    moss_drive::LaneMarkings last_lanes_;
    uint64_t last_lanes_ts_;
    moss_drive::VehiclePose last_pose_;
    uint64_t last_pose_ts_;
    moss_drive::Trajectory last_trajectory_;
    uint64_t last_trajectory_ts_;
    moss_drive::ControlCommand last_control_;
    uint64_t last_control_ts_;
    moss_drive::SafetyStatus last_safety_;
    uint64_t last_safety_ts_;

    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::DetectedObjects> sub_objects_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::LaneMarkings> sub_lanes_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::VehiclePose> sub_pose_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::Trajectory> sub_trajectory_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::ControlCommand> sub_control_;
    moss::mcom::topic::ProtoSubscriberPtr<moss_drive::SafetyStatus> sub_safety_;
};

int main(int argc, char** argv) {
    printf("===========================================\n");
    printf("  Visualization Node - MOSS-Drive\n");
    printf("===========================================\n");

    VisualizationNode node;

    if (!node.init()) {
        std::cerr << "Failed to initialize Visualization Node\n";
        return 1;
    }

    node.run();

    return 0;
}
