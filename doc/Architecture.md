# MOSS-Drive: 自动驾驶中间件应用示例

> 版本: v1.1
> 日期: 2026-04-03
> 描述: 基于 MOSS 中间件的自动驾驶系统演示

---

## 一、实现状态

### 当前状态：Simulation Mode ✅

系统当前以 **Simulation Mode** 运行，所有 6 个节点成功启动并运行：

```
perception_node      - 发布目标检测和车道线数据 (20Hz)
localization_node    - 发布车辆定位数据 (100Hz)
planning_node        - 发布路径规划数据 (10Hz)
control_node         - 发布车辆控制指令 (50Hz)
safety_monitor_node  - 发布安全状态 (50Hz)
visualization_node   - 监控所有数据流
```

### 快速启动

```bash
# 构建 (simulation mode)
cd moss-drive/build
cmake .. -DSIMULATION_MODE=ON
cmake --build .

# 启动所有节点
cd moss-drive
./run_nodes.sh
```

### MOSS 集成状态

| 组件 | 状态 | 说明 |
|------|------|------|
| CMake 配置 | ✅ 完成 | 使用 MOSS_ROOT 引用 MOSS 库 |
| Proto 编译 | ✅ 完成 | moss_drive.proto 编译正常 |
| 节点构建 | ✅ 完成 | 所有 6 个节点编译成功 |
| Simulation 运行 | ✅ 完成 | 节点运行正常，产生模拟数据 |
| MOSS Pub/Sub | ⏳ 待完成 | 需要 mdds 基础设施 |

### 完整 MOSS 集成路线图

要实现真正的 MOSS Pub/Sub 通信，需要：

1. **mdds 发现服务** - mdds 需要作为发现服务器运行
2. **节点集成** - 将节点从 simulation 模式迁移到使用 mcom::Node
3. **启动编排** - 使用 mlaunch/em 统一管理节点生命周期

详见本文档"第九节：MOSS 集成指南"

---

## 二、系统架构

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                           MOSS-Drive 自动驾驶系统                              │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐  │
│  │  Camera 1   │    │  Camera 2   │    │   Lidar     │    │   Radar     │  │
│  │  (前置)     │    │  (环视)      │    │   (前向)     │    │   (前向)    │  │
│  └──────┬──────┘    └──────┬──────┘    └──────┬──────┘    └──────┬──────┘  │
│         │                   │                   │                   │          │
│         └───────────────────┼───────────────────┼───────────────────┘          │
│                             ▼                                                               │
│                    ┌─────────────────┐                                                  │
│                    │  Perception     │ 感知节点                                      │
│                    │    Node         │ 负责目标检测、车道线、障碍物                      │
│                    │  (mcom node)   │                                                  │
│                    └────────┬────────┘                                                  │
│                             │                                                             │
│         ┌───────────────────┼───────────────────┐                                    │
│         ▼                   ▼                   ▼                                    │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐                          │
│  │ Localization│    │   Planning   │    │   Safety    │                          │
│  │    Node     │    │    Node      │    │   Monitor   │                          │
│  │ (定位融合)  │    │  (路径规划)  │    │   (监控)    │                          │
│  └──────┬──────┘    └──────┬──────┘    └──────┬──────┘                          │
│         │                   │                   │                                   │
│         │                   ▼                   │                                   │
│         │           ┌─────────────┐             │                                   │
│         │           │   Control   │             │                                   │
│         │           │    Node     │◄────────────┘                                   │
│         │           │  (车辆控制)  │                                               │
│         │           └──────┬──────┘                                                │
│         │                  │                                                        │
│         │                  ▼                                                        │
│         │          ┌─────────────┐                                                │
│         └─────────►│  Vehicle    │                                                  │
│                     │   CAN Bus   │                                                  │
│                     └─────────────┘                                                  │
│                                                                                      │
│  ┌─────────────────────────────────────────────────────────────────────────────┐   │
│  │                          MOSS 中间件栈                                       │   │
│  │  ┌──────────────────────────────────────────────────────────────────────┐  │   │
│  │  │ mcom (Topic/Service/Action)  │  mdds (发现服务)  │  mshm (共享内存) │  │   │
│  │  └──────────────────────────────────────────────────────────────────────┘  │   │
│  └─────────────────────────────────────────────────────────────────────────────┘   │
│                                                                                      │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 二、节点设计

### 2.1 节点列表

| 节点 | 职责 | 发布 Topic | 订阅 Topic | 依赖 |
|------|------|-----------|-----------|------|
| **perception_node** | 感知融合 | `/perception/objects`, `/perception/lanes` | - | mcom, mlog |
| **localization_node** | 定位融合 | `/localization/pose` | - | mcom, mlog |
| **planning_node** | 路径规划 | `/planning/trajectory` | `/perception/*`, `/localization/*` | mcom, mlog |
| **control_node** | 车辆控制 | `/control/cmd` | `/planning/trajectory` | mcom, mlog |
| **safety_monitor_node** | 安全监控 | `/safety/status` | 所有关键 Topic | mcom, mlog, msafety |
| **visualization_node** | 数据可视化 | - | 所有 Topic | mcom, mlog, mvisual |
| **config_server** | 配置管理 | - | - | 独立服务 |

### 2.2 Topic 通信矩阵

```
                    Publisher → Subscriber
                    
perception_node    ─────────────────────────────────────────────────────────────
    /perception/objects    →  planning_node, safety_monitor_node, visualization_node
    /perception/lanes      →  planning_node, visualization_node
    
localization_node  ─────────────────────────────────────────────────────────────
    /localization/pose     →  planning_node, visualization_node
    
planning_node      ─────────────────────────────────────────────────────────────
    /planning/trajectory    →  control_node, safety_monitor_node, visualization_node
    
control_node       ─────────────────────────────────────────────────────────────
    /control/cmd            →  safety_monitor_node, visualization_node
    
safety_monitor_node─────────────────────────────────────────────────────────────
    /safety/status          →  visualization_node
    
visualization_node ← all topics (subscribes to all)
```

### 2.3 Service 通信（同步调用）

| Caller | Callee | Service | 用途 |
|--------|--------|---------|------|
| planning_node | config_server | `/config/get` | 获取地图配置 |
| control_node | config_server | `/config/get` | 获取控制参数 |
| safety_monitor_node | config_server | `/config/get` | 获取安全阈值 |

### 2.4 Action 通信（长时间任务）

| Client | Server | Action | 用途 |
|--------|--------|--------|------|
| planning_node | config_server | `/config/reload` | 重载配置 |

---

## 三、数据类型

### 3.1 Topic 消息

```protobuf
// /perception/objects
message DetectedObjects {
    Header header
    Object[] objects
    float32 detection_confidence
}

// /perception/lanes  
message LaneMarkings {
    Header header
    LaneLine[] left_lane
    LaneLine[] right_lane
    float32 lane_confidence
}

// /localization/pose
message VehiclePose {
    Header header
    float64 x, y, z
    float32 roll, pitch, yaw
    float32 velocity
    float64 timestamp
}

// /planning/trajectory
message Trajectory {
    Header header
    Waypoint[] waypoints
    TrajectoryType type
}

// /control/cmd
message ControlCommand {
    Header header
    float32 throttle    # 0.0 ~ 1.0
    float32 brake        # 0.0 ~ 1.0
    float32 steering     # -1.0 ~ 1.0 (左负右正)
    uint8  gear         # 1=P, 2=R, 3=N, 4=D
}

// /safety/status
message SafetyStatus {
    Header header
    bool  emergency_brake
    bool  collision_warning
    float32 time_to_collision
    float32 distance_to_obstacle
}
```

### 3.2 配置服务

```yaml
# config_server.yaml
map:
  resolution: 0.1  # meters
  origin_x: 0.0
  origin_y: 0.0
  
control:
  max_throttle: 0.8
  max_brake: 1.0
  max_steering: 0.5
  steering_ratio: 15.0
  
safety:
  min_safe_distance: 5.0  # meters
  max_speed: 50.0  # km/h
  emergency_brake_threshold: 2.0  # seconds TTC
```

---

## 四、启动流程

```
┌─────────────────────────────────────────────────────────────────┐
│                        mlaunch 启动管理                          │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│  1. 启动 config_server (独立进程)                                 │
│     └── 等待就绪                                                  │
│                                                                  │
│  2. 启动基础服务 (并行)                                            │
│     ├── mlog                                                    │
│     ├── msafety                                                 │
│     └── mdds (发现服务)                                          │
│                                                                  │
│  3. 启动核心节点 (按依赖顺序)                                      │
│     ├── localization_node  ─┐                                   │
│     ├── perception_node     ─┼─ (并行)                          │
│     └── safety_monitor_node ─┘                                   │
│                                                                  │
│  4. 启动高级功能 (并行)                                            │
│     ├── planning_node                                           │
│     ├── control_node                                            │
│     └── visualization_node                                       │
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
```

---

## 五、目录结构

```
moss-drive/
├── src/                          # 节点源码
│   ├── perception_node/
│   │   ├── CMakeLists.txt
│   │   ├── node_main.cpp
│   │   └── perception.cpp
│   │
│   ├── localization_node/
│   │   ├── CMakeLists.txt
│   │   ├── node_main.cpp
│   │   └── localization.cpp
│   │
│   ├── planning_node/
│   │   ├── CMakeLists.txt
│   │   ├── node_main.cpp
│   │   └── planning.cpp
│   │
│   ├── control_node/
│   │   ├── CMakeLists.txt
│   │   ├── node_main.cpp
│   │   └── control.cpp
│   │
│   ├── safety_monitor_node/
│   │   ├── CMakeLists.txt
│   │   ├── node_main.cpp
│   │   └── safety_monitor.cpp
│   │
│   └── visualization_node/
│       ├── CMakeLists.txt
│       ├── node_main.cpp
│       └── visualizer.cpp
│
├── proto/                        # Protobuf 消息定义
│   ├── CMakeLists.txt
│   ├── moss_drive.proto
│   └── header.proto
│
├── config/                       # 配置文件
│   ├── config_server.yaml
│   ├── perception.yaml
│   ├── localization.yaml
│   ├── planning.yaml
│   ├── control.yaml
│   └── safety.yaml
│
├── launch/                       # 启动文件
│   ├── moss_drive.launch        # 主启动文件
│   └── individual/
│       ├── perception.launch
│       ├── localization.launch
│       └── ...
│
├── doc/
│   ├── Architecture.md          # 本文档
│   └── SequenceDiagrams.md     # 时序图
│
├── build/                        # 构建目录
└── moss.yaml                    # MOSS 构建配置
```

---

## 六、验收标准

- [ ] 所有 6 个节点成功启动
- [ ] Topic 通信正常工作
- [ ] Service 调用成功
- [ ] Safety Monitor 能检测异常并发布告警
- [ ] Visualization 能显示所有数据
- [ ] `moss-build build -c moss.yaml` 能构建整个项目
- [ ] `mlaunch -c launch/moss_drive.launch` 能一键启动

---

## 七、后续扩展

1. **V2X 通信** - 通过 msomeip/mrouting 支持车间通信
2. **云端同步** - config_server MQTT 云端同步
3. **数据记录** - mlog 扩展支持 ROS bag 格式
4. **仿真对接** - 通过 mvisual 对接 CARLA/Apollo 仿真器

---

## 八、验收标准

- [x] 所有 6 个节点成功启动 ✅ (Simulation Mode)
- [ ] Topic 通信正常工作 - 需要 MOSS 集成
- [ ] Service 调用成功 - 需要 MOSS 集成
- [ ] Safety Monitor 能检测异常并发布告警 - 需要 MOSS 集成
- [ ] Visualization 能显示所有数据 - 需要 MOSS 集成
- [ ] `mlaunch -c launch/moss_drive.json` 能一键启动 ✅

---

## 九、MOSS 集成指南

### 9.1 当前架构

```
当前 Simulation Mode:
┌──────────────────────────────────────────────────────────────┐
│  perception_node  ──►  (独立运行，生成模拟数据)              │
│  localization_node  ──►  (独立运行，生成模拟数据)            │
│  planning_node      ──►  (独立运行，生成模拟数据)            │
│  control_node       ──►  (独立运行，生成模拟数据)            │
│  safety_monitor     ──►  (独立运行，生成模拟数据)            │
│  visualization      ──►  (独立运行，监控所有数据)            │
└──────────────────────────────────────────────────────────────┘
```

### 9.2 目标架构 (MOSS Integration)

```
目标 MOSS Mode:
┌──────────────────────────────────────────────────────────────┐
│                         mdds (发现服务)                       │
│    ┌─────────────────────────────────────────────────────┐   │
│    │                   mcom::Node                          │   │
│    │  ┌──────────┐  ┌──────────┐  ┌──────────┐          │   │
│    │  │perception│  │localize  │  │ planning │  ...      │   │
│    │  │  _node   │  │  _node   │  │  _node   │          │   │
│    │  └────┬─────┘  └────┬─────┘  └────┬─────┘          │   │
│    │       │             │             │                  │   │
│    │       ▼             ▼             ▼                  │   │
│    │  /perception/obj  /local/pose  /plan/traj           │   │
│    └─────────────────────────────────────────────────────┘   │
└──────────────────────────────────────────────────────────────┘
```

### 9.3 集成步骤

1. **启用 MOSS Mode**
   ```bash
   cmake .. -DSIMULATION_MODE=OFF
   ```

2. **启动 mdds 发现服务器**
   ```bash
   # mdds 需要作为服务运行
   mdds --config config/mdds.yaml
   ```

3. **节点使用 mcom::Node**
   ```cpp
   #include <mcom/mcom.h>

   auto node = moss::mcom::Node::create("perception_node");
   auto pub = node->create_publisher<moss_drive::DetectedObjects>("/perception/objects");

   moss_drive::DetectedObjects msg;
   msg.mutable_header()->set_timestamp_ns(timestamp);
   pub->publish(msg);

   node->spin();
   ```

4. **使用 mlaunch 启动**
   ```bash
   mlaunch launch moss_drive.json
   ```

### 9.4 关键文件

- `launch/moss_drive.json` - mlaunch 启动配置
- `run_nodes.sh` - 手动启动脚本 (Simulation Mode)
- `src/common/node_base_moss.h` - MOSS 节点基类模板
- `include/shared_data.h` - Simulation Mode 共享数据结构

### 9.5 已发现的问题

**MOSS mdds 模块编译问题**:

在 `mdds/include/mdds/qos.h` 中存在类型错误：
- `QoSConfig::durability` 字段类型为 `QoSFlags`
- 但实际使用的是 `QoSDurabilityFlags::VOLATILE` 和 `TRANSIENT_LOCAL`

这导致当编译使用 mcom/mdds 的代码时会报错。

**影响**:
- Simulation Mode: 正常工作（不依赖 mcom/mdds）
- MOSS Mode: 无法编译，需要修复 qos.h

**修复方法**:
1. 将 `QoSConfig::durability` 类型改为 `QoSDurabilityFlags`
2. 或者添加隐式转换运算符
