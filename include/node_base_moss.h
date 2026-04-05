/**
 * @file node_base_moss.h
 * @brief Base class for MOSS-Drive nodes with MOSS communication support
 */

#pragma once

#include <memory>
#include <string>
#include <csignal>
#include <thread>
#include <chrono>
#include <atomic>

// MOSS headers
#include <mlog/mlog.h>
#include <mcom/mcom.h>

namespace moss_drive {

class NodeBaseMoss {
public:
    NodeBaseMoss(const std::string& node_name, bool simulation_mode = true)
        : node_name_(node_name), simulation_mode_(simulation_mode), running_(false) {
        if (!simulation_mode_) {
            initMOSS();
        }
    }

    virtual ~NodeBaseMoss() {
        if (moss_node_ && moss_node_->is_running()) {
            moss_node_->stop();
        }
    }

    bool init() {
        if (simulation_mode_) {
            return initSimulation();
        } else {
            if (!moss_node_) {
                logger_->error("Failed to create MOSS node");
                return false;
            }
            if (!moss_node_->init()) {
                logger_->error("Failed to initialize MOSS node");
                return false;
            }
            if (!moss_node_->start()) {
                logger_->error("Failed to start MOSS node");
                return false;
            }
            logger_->info("MOSS node started successfully");
            return initImplementation();
        }
    }

    void run() {
        if (simulation_mode_) {
            runSimulation();
        } else {
            runMOSS();
        }
    }

    void stop() {
        running_ = false;
    }

    bool is_simulation_mode() const { return simulation_mode_; }

    std::shared_ptr<moss::mcom::Node> get_moss_node() { return moss_node_; }
    std::shared_ptr<moss::mlog::Logger> get_logger() { return logger_; }

protected:
    // Override in subclass for simulation-specific init
    virtual bool initSimulation() { return true; }

    // Override in subclass for simulation main loop
    virtual void runSimulation() {}

    // Override in subclass for MOSS-specific init (called after MOSS node is started)
    virtual bool initImplementation() { return true; }

    // Override in subclass for MOSS main loop
    virtual void runMOSS() {
        logger_->info("Node running with MOSS, press Ctrl+C to stop");
        while (running_ && !(moss_node_->get_state() == moss::mcom::NodeState::RUNNING)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        while (running_ && moss_node_->is_running()) {
            moss_node_->spin_once();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        logger_->info("Node stopped");
        moss_node_->stop();
    }

    // Helper to create a publisher
    template<typename T>
    moss::mcom::topic::ProtoPublisherPtr<T> create_publisher(const std::string& topic_name) {
        if (simulation_mode_) {
            return nullptr;
        }
        return moss_node_->create_publisher<T>(topic_name);
    }

    // Helper to create a subscriber
    template<typename T>
    moss::mcom::topic::ProtoSubscriberPtr<T> create_subscriber(
        const std::string& topic_name,
        typename moss::mcom::topic::ProtoSubscriber<T>::DataCallback callback) {
        if (simulation_mode_) {
            return nullptr;
        }
        auto sub = moss_node_->create_subscriber<T>(topic_name, callback);
        if (sub) {
            sub->subscribe();
        }
        return sub;
    }

    std::string node_name_;
    bool simulation_mode_;
    std::atomic<bool> running_{false};

private:
    void initMOSS() {
        moss::mlog::LoggerConfig log_config;
        log_config.name = node_name_;
        log_config.level = moss::mlog::LogLevel::Info;
        log_config.async = false;
        logger_ = moss::mlog::LoggerFactory::instance().create_logger(log_config);

        moss_node_ = moss::mcom::Node::create(node_name_, 0);
        running_ = true;
    }

    std::shared_ptr<moss::mlog::Logger> logger_;
    std::shared_ptr<moss::mcom::Node> moss_node_;
};

}  // namespace moss_drive
