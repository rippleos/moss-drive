#!/bin/bash
# MOSS-Drive Launch Script
# Usage: ./run_nodes.sh [start|stop|status]

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build/src"
MOSS_ROOT="/mnt/data/workspace/moss"

# MOSS Library paths
export LD_LIBRARY_PATH="${MOSS_ROOT}/mshm/build/src:${MOSS_ROOT}/mdds/build/src:${MOSS_ROOT}/mlog/build:${MOSS_ROOT}/mruntime/build/src:${MOSS_ROOT}/mcom/build:${MOSS_ROOT}/msomeip/build:${MOSS_ROOT}/mrouting/build:${MOSS_ROOT}/msafety/build:${MOSS_ROOT}/mparam/build:${MOSS_ROOT}/mlaunch/build:${MOSS_ROOT}/mvisual/build/src:${LD_LIBRARY_PATH}"

NODES="perception_node localization_node planning_node control_node safety_monitor_node visualization_node mdds_discovery_server"

# ============================================================================
# Stop all nodes
# ============================================================================
stop_nodes() {
    echo "Stopping all MOSS-Drive nodes..."

    # Kill by process name
    for node in $NODES; do
        pids=$(pgrep -f "${node}" 2>/dev/null || true)
        if [ -n "$pids" ]; then
            echo "  Killing $node (PIDs: $pids)"
            pkill -9 -f "$node" 2>/dev/null || true
        fi
    done

    # Also kill any leftover node processes
    for node in $NODES; do
        pids=$(pgrep -f "moss-drive.*${node}" 2>/dev/null || true)
        if [ -n "$pids" ]; then
            pkill -9 -f "moss-drive.*${node}" 2>/dev/null || true
        fi
    done

    sleep 1

    # Verify
    remaining=$(pgrep -f "perception_node|localization_node|planning_node|control_node|safety_monitor|visualization_node|mdds_discovery" 2>/dev/null || true)
    if [ -n "$remaining" ]; then
        echo "Warning: Some processes still running: $remaining"
    else
        echo "All nodes stopped"
    fi
}

# ============================================================================
# Show status
# ============================================================================
status_nodes() {
    echo "MOSS-Drive Node Status:"
    echo ""
    for node in $NODES; do
        pids=$(pgrep -f "${node}" 2>/dev/null || true)
        if [ -n "$pids" ]; then
            echo "  [$node] running (PIDs: $pids)"
        else
            echo "  [$node] stopped"
        fi
    done
}

# ============================================================================
# Start all nodes
# ============================================================================
start_nodes() {
    echo "==========================================="
    echo "  MOSS-Drive - Starting all nodes"
    echo "==========================================="
    echo "MOSS_ROOT: ${MOSS_ROOT}"
    echo ""

    # Check if nodes are built
    for node in perception_node localization_node planning_node control_node safety_monitor_node visualization_node; do
        if [ ! -f "${BUILD_DIR}/${node}/${node}" ]; then
            echo "Error: ${node} not found at ${BUILD_DIR}/${node}/${node}"
            echo "Please build the project first: cd build && cmake .. && cmake --build ."
            exit 1
        fi
    done

    # Cleanup function
    cleanup() {
        echo ""
        echo "Shutting down all nodes..."
        for pid in $PIDS; do
            kill $pid 2>/dev/null || true
        done
        wait
        echo "All nodes stopped"
        exit 0
    }

    trap cleanup SIGINT SIGTERM

    # Launch nodes in dependency order
    PIDS=""

    echo "Starting perception_node..."
    "${BUILD_DIR}/perception_node/perception_node" &
    PIDS="$PIDS $!"

    echo "Starting localization_node..."
    "${BUILD_DIR}/localization_node/localization_node" &
    PIDS="$PIDS $!"

    sleep 1

    echo "Starting planning_node..."
    "${BUILD_DIR}/planning_node/planning_node" &
    PIDS="$PIDS $!"

    echo "Starting control_node..."
    "${BUILD_DIR}/control_node/control_node" &
    PIDS="$PIDS $!"

    sleep 1

    echo "Starting safety_monitor_node..."
    "${BUILD_DIR}/safety_monitor_node/safety_monitor_node" &
    PIDS="$PIDS $!"

    echo "Starting visualization_node..."
    "${BUILD_DIR}/visualization_node/visualization_node" &
    PIDS="$PIDS $!"

    echo ""
    echo "==========================================="
    echo "All nodes started! PIDs: $PIDS"
    echo "Press Ctrl+C to stop"
    echo "==========================================="

    wait $PIDS
}

# ============================================================================
# Main
# ============================================================================
case "${1:-start}" in
    start)
        start_nodes
        ;;
    stop)
        stop_nodes
        ;;
    status)
        status_nodes
        ;;
    *)
        echo "Usage: $0 {start|stop|status}"
        exit 1
        ;;
esac
