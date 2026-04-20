#include <csignal>
#include <iostream>
#include <thread>
#include <chrono>
#include <memory>

#include "mperf/mperf.h"
#include "mlog/mlog.h"

using namespace moss::mperf;

std::atomic<bool> running{true};

void signal_handler(int sig) {
    running = false;
}

int main(int argc, char* argv[]) {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    mlog::LoggerConfig log_config;
    log_config.name = "metrics_node";
    log_config.level = mlog::LogLevel::Info;
    auto logger = mlog::LoggerFactory::instance().create_logger(log_config);

    logger->info("Starting metrics node...");

    Config config;
    config.node_name = "metrics_node";
    config.enable_system_collector = true;
    config.enable_prometheus_exporter = true;
    config.system_collect_interval = std::chrono::milliseconds(5000);
    config.exporter_config.port = 9090;

    Mperf mperf(config);

    if (!mperf.init()) {
        logger->error("Failed to initialize mperf");
        return 1;
    }

    if (!mperf.start()) {
        logger->error("Failed to start mperf");
        return 1;
    }

    logger->info("Metrics node started");
    logger->info("Prometheus metrics available at http://0.0.0.0:9090/metrics");

    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    logger->info("Stopping metrics node...");
    mperf.stop();
    logger->info("Metrics node stopped");

    return 0;
}
