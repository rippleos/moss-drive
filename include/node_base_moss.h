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

#include <mlog/mlog.h>
#include <mcom/mcom.h>
#include <mperf/mperf.h>

namespace moss_drive {

class NodeBaseMoss {
public:
    NodeBaseMoss(const std::string& node_name, bool simulation_mode = true)
        : node_name_(node_name)
        , simulation_mode_(simulation_mode)
        , running_(false)
        , metrics_enabled_(false) {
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

    void enable_metrics(bool enable = true) {
        metrics_enabled_ = enable;
    }

    moss::mperf::TopicCollector& topic_collector() { return topic_collector_; }
    moss::mperf::NodeCollector& node_collector() { return node_collector_; }

protected:
    virtual bool initSimulation() { return true; }
    virtual void runSimulation() {}
    virtual bool initImplementation() { return true; }

    virtual void runMOSS() {
        logger_->info("Node running with MOSS, press Ctrl+C to stop");

        node_collector_.record_event(moss::mperf::NodeEvent::START);

        while (running_ && !(moss_node_->get_state() == moss::mcom::NodeState::RUNNING)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        while (running_ && moss_node_->is_running()) {
            auto spin_start = std::chrono::steady_clock::now();

            moss_node_->spin_once();

            if (metrics_enabled_) {
                auto spin_end = std::chrono::steady_clock::now();
                auto spin_ms = std::chrono::duration_cast<std::chrono::milliseconds>(spin_end - spin_start).count();
                (void)spin_ms;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        logger_->info("Node stopped");
        node_collector_.record_event(moss::mperf::NodeEvent::STOP);
        moss_node_->stop();
    }

    template<typename T>
    moss::mcom::topic::ProtoPublisherPtr<T> create_publisher(const std::string& topic_name) {
        if (simulation_mode_) {
            return nullptr;
        }
        return moss_node_->create_publisher<T>(topic_name);
    }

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

    template<typename T>
    void publish_with_metrics(
        moss::mcom::topic::ProtoPublisherPtr<T> publisher,
        const std::string& topic_name,
        const T& msg) {
        if (publisher) {
            size_t msg_size = msg.ByteSizeLong();
            publisher->publish(msg);

            if (metrics_enabled_) {
                topic_collector_.record_publish(topic_name, msg_size);
            }
        }
    }

    void record_subscribe_metrics(const std::string& topic_name, size_t msg_size) {
        if (metrics_enabled_) {
            topic_collector_.record_subscribe(topic_name, msg_size);
        }
    }

    void record_latency_metrics(const std::string& topic_name, double latency_ms) {
        if (metrics_enabled_) {
            topic_collector_.record_latency(topic_name, latency_ms);
        }
    }

    std::string node_name_;
    bool simulation_mode_;
    std::atomic<bool> running_{false};
    bool metrics_enabled_;

private:
    void initMOSS() {
        moss::mlog::LoggerConfig log_config;
        log_config.name = node_name_;
        log_config.level = moss::mlog::LogLevel::Info;
        log_config.async = false;
        logger_ = moss::mlog::LoggerFactory::instance().create_logger(log_config);

        moss_node_ = moss::mcom::Node::create(node_name_, 0);
        running_ = true;

        moss::mperf::MetricsRegistry::instance().init(node_name_);
        node_collector_.record_event(moss::mperf::NodeEvent::INIT_END);
    }

    std::shared_ptr<moss::mlog::Logger> logger_;
    std::shared_ptr<moss::mcom::Node> moss_node_;

    moss::mperf::TopicCollector topic_collector_;
    moss::mperf::NodeCollector node_collector_;
};

}  // namespace moss_drive
