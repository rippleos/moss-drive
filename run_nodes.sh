#!/bin/bash
# MOSS-Drive Launch Script
# Usage: ./run_nodes.sh [start|stop|status|check|topo|groups]
#
# Uses mexem (MOSS Executor Manager) for orchestration when available.
# Falls back to manual process management if mexem is not built.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build/src"
# moss-drive is a sibling of moss modules, both under /workspace/moss/
MOSS_ROOT="${SCRIPT_DIR}/.."
MEXEM_BIN="${MOSS_ROOT}/mexem/build/mexem"
CONFIG_FILE="${SCRIPT_DIR}/config/moss_drive.json"

# Library paths
export LD_LIBRARY_PATH="${MOSS_ROOT}/mshm/build/src:${MOSS_ROOT}/mdds/build/src:${MOSS_ROOT}/mlog/build:${MOSS_ROOT}/mruntime/build/src:${MOSS_ROOT}/mcom/build:${MOSS_ROOT}/msomeip/build:${MOSS_ROOT}/mrouting/build:${MOSS_ROOT}/msafety/build:${MOSS_ROOT}/mparam/build:${MOSS_ROOT}/mlaunch/build:${MOSS_ROOT}/mvisual/build/src:${LD_LIBRARY_PATH}"

NODES="perception_node localization_node planning_node control_node safety_monitor_node visualization_node"

# ============================================================================
# Check prerequisites
# ============================================================================
check_prerequisites() {
    # Check if nodes are built
    for node in $NODES; do
        if [ ! -f "${BUILD_DIR}/${node}/${node}" ]; then
            echo "Error: ${node} not found at ${BUILD_DIR}/${node}/${node}"
            echo "Please build the project first:"
            echo "  cd ${SCRIPT_DIR}"
            echo "  mkdir -p build && cd build"
            echo "  cmake .. -DMOSS_ROOT=${MOSS_ROOT}"
            echo "  cmake --build ."
            exit 1
        fi
    done
}

# ============================================================================
# Start with mexem
# ============================================================================
start_mexem() {
    check_prerequisites

    if [ ! -f "${MEXEM_BIN}" ]; then
        echo "Warning: mexem not found at ${MEXEM_BIN}"
        echo "Falling back to manual start..."
        start_manual
        return
    fi

    echo "==========================================="
    echo "  MOSS-Drive - Starting with mexem"
    echo "==========================================="
    echo "Config: ${CONFIG_FILE}"
    echo ""

    "${MEXEM_BIN}" start "${CONFIG_FILE}"
}

# ============================================================================
# Stop with mexem
# ============================================================================
stop_mexem() {
    if [ ! -f "${MEXEM_BIN}" ]; then
        echo "Warning: mexem not found, using manual stop..."
        stop_manual
        return
    fi

    echo "Stopping all nodes via mexem..."
    "${MEXEM_BIN}" stop
}

# ============================================================================
# Status with mexem
# ============================================================================
status_mexem() {
    if [ ! -f "${MEXEM_BIN}" ]; then
        echo "Warning: mexem not found, using manual status..."
        status_manual
        return
    fi

    "${MEXEM_BIN}" status
}

# ============================================================================
# Manual start (fallback)
# ============================================================================
start_manual() {
    check_prerequisites

    echo "==========================================="
    echo "  MOSS-Drive - Starting manually"
    echo "==========================================="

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
# Manual stop (fallback)
# ============================================================================
stop_manual() {
    echo "Stopping all MOSS-Drive nodes..."

    for node in $NODES; do
        pids=$(pgrep -f "${node}" 2>/dev/null || true)
        if [ -n "$pids" ]; then
            echo "  Killing $node (PIDs: $pids)"
            pkill -9 -f "$node" 2>/dev/null || true
        fi
    done

    sleep 1

    remaining=$(pgrep -f "${NODES}" 2>/dev/null || true)
    if [ -n "$remaining" ]; then
        echo "Warning: Some processes still running: $remaining"
    else
        echo "All nodes stopped"
    fi
}

# ============================================================================
# Manual status (fallback)
# ============================================================================
status_manual() {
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
# Main
# ============================================================================
case "${1:-start}" in
    start)
        start_mexem
        ;;
    stop)
        stop_mexem
        ;;
    status)
        status_mexem
        ;;
    check)
        if [ ! -f "${MEXEM_BIN}" ]; then
            echo "Error: mexem not found at ${MEXEM_BIN}"
            exit 1
        fi
        "${MEXEM_BIN}" check "${CONFIG_FILE}"
        ;;
    topo)
        if [ ! -f "${MEXEM_BIN}" ]; then
            echo "Error: mexem not found at ${MEXEM_BIN}"
            exit 1
        fi
        "${MEXEM_BIN}" topo "${CONFIG_FILE}"
        ;;
    groups)
        if [ ! -f "${MEXEM_BIN}" ]; then
            echo "Error: mexem not found at ${MEXEM_BIN}"
            exit 1
        fi
        "${MEXEM_BIN}" groups "${CONFIG_FILE}"
        ;;
    *)
        echo "Usage: $0 {start|stop|status|check|topo|groups}"
        echo ""
        echo "Commands:"
        echo "  start   Start all nodes (default)"
        echo "  stop    Stop all running nodes"
        echo "  status  Show status of all nodes"
        echo "  check   Validate the launch config"
        echo "  topo    Show dependency topology"
        echo "  groups  List functional groups"
        exit 1
        ;;
esac
