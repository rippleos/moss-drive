/**
 * @file node_base.h
 * @brief Base class for MOSS-Drive nodes with common functionality
 */

#pragma once

#include <memory>
#include <string>
#include <csignal>
#include "mlog/mlog.h"
#include "mcom/node/node.h"

namespace moss_drive {

class NodeBase {
public:
    NodeBase(const std::string& node_name) : node_name_(node_name) {
        // Initialize MOSS logger
        mlog::LoggerConfig config;
        config.name = node_name;
        config.level = mlog::LogLevel::Info;
        config.async = false;
        logger_ = mlog::LoggerFactory::instance().create_logger(config);
        
        // Create MOSS node
        moss_node_ = mcom::Node::create(node_name);
    }
    
    virtual ~NodeBase() {
        if (moss_node_ && moss_node_->is_running()) {
            moss_node_->stop();
        }
    }
    
    bool init() {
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
        return true;
    }
    
    virtual bool initImpl() = 0;
    virtual void runImpl() = 0;
    
    void run() {
        if (!init()) {
            logger_->error("Node initialization failed");
            return;
        }
        
        if (!initImpl()) {
            logger_->error("Node-specific initialization failed");
            return;
        }
        
        logger_->info("Node running, press Ctrl+C to stop");
        
        // Run loop - subclasses implement runImpl()
        while (running_) {
            runImpl();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        logger_->info("Node stopped");
        moss_node_->stop();
    }
    
    void stop() {
        running_ = false;
    }
    
protected:
    std::string node_name_;
    bool running_ = true;
    std::shared_ptr<mlog::Logger> logger_;
    std::shared_ptr<mcom::Node> moss_node_;
};

}  // namespace moss_drive
