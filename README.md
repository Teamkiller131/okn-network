# okn-network (OmniKillerNexus Network Module)

`okn-network` 聚焦低延迟/高可靠，支持 TCP/UDP/QUIC、多播，自定义二进制帧（认证/加密在应用层），按需压缩占位。提供零拷贝/就地解析、应用层可靠性（序号/重排/重传/ACK/NACK）、心跳/超时/重连、优先级发送、流控与背压；独立 session 模块（登录/鉴权/续期/踢出/重放保护/连接复用/多路复用）；网关/代理占位、跨机房/链路管理，热升级/无损重启占位；指标与钩子、时间同步占位；与 okn 全家桶对接；提供测试/录制/回放与 CLI 工具。

## 功能概览
- 传输：TCP/UDP/QUIC，占位多播；自定义帧；压缩占位；批处理发送默认禁用（追求实时）。
- 可靠性：序号窗口、乱序重排、重传、ACK/NACK；心跳、超时、重连。
- 优先级与流控：优先级发送，背压/水位/策略可扩展。
- 会话：登录/鉴权/续期/踢出/重放保护，连接复用，多路复用；由 session 模块承担，协议层保持独立。
- 路由与升级：网关/代理占位，跨机房/链路切换，热升级/无损重启占位。
- 消息模型：RPC、Pub/Sub、Stream、快照+增量；自定义头+体+负载。
- 序列化：零拷贝/就地解析；格式由业务自定义；校验/端序可扩展。
- 指标与钩子：延迟/吞吐/丢包/重传/队列/连接等；Tracing/OTel 占位。
- 时间：time_sync 占位（NTP/PTP/时戳策略）。
- 配置：config_center 热更新；特性开关。
- 集成：okn-asset/render/audio/ecs/script/physics/platform/ui/editor 钩子。
- 测试与回放：fault inject（丢包/乱序/延迟/抖动）、录制/回放；压测/连通性 CLI。
- CLI：ping/echo、带宽/延迟测试、协议校验/占位。

## 目录概要
- `include/okn/network/`：传输、缓冲、协议、可靠性、心跳/重连、QoS、流控、路由、热升级、消息模型、序列化、会话、指标、时间同步、配置、集成桥、测试工具、CLI、utils。
- `src/`：对应实现。
- `samples/`：TCP/UDP/QUIC、多播、PubSub、Stream、录制/回放、CLI 示例。
- `tests/`：可靠性/优先级/流控/会话/多路复用/故障注入/回放/CLI 等占位。
- `CMakeLists.txt`：主 + samples/tests。

## CMake 选项
- `BUILD_SAMPLES` / `BUILD_TESTS`
- `OKN_NET_ENABLE_TCP` / `_UDP` / `_QUIC`
- `OKN_NET_ENABLE_MULTICAST`
- `OKN_NET_ENABLE_COMPRESS`
- `OKN_NET_ENABLE_SESSION`
- `OKN_NET_ENABLE_MUX`
- `OKN_NET_ENABLE_METRICS`
- `OKN_NET_ENABLE_TIME_SYNC`
- `OKN_NET_ENABLE_GATEWAY`
- `OKN_NET_ENABLE_HOT_UPGRADE`
- `OKN_NET_ENABLE_CLI`

## 构建
```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
cmake --build . -j
```

## 集成要点
- 传输与协议解耦，认证/加密在应用层；帧格式与压缩由业务自定义。
- 优先级发送 + 背压；零拷贝/链式 buffer；IO 线程模型可结合 okn-platform。
- Session 独立：登录/鉴权/续期/踢出/重放保护/复用/多路复用，不污染基础协议。
- 路由/网关/跨机房占位；热升级/无损重启预留双连接切换思路。
- 测试与回放：fault inject + recorder/replayer 便于压测与回归。