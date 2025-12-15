# eCAL Task Mini - 精简版任务框架

这是一个精简版的 eCAL 任务分发框架，用于快速理解 ecal_task 的核心原理。

## 📁 项目结构

```
ecal_task_mini/
├── CMakeLists.txt          # 构建配置
├── include/                # 头文件
│   ├── task_types.h       # 类型定义
│   ├── task_server.h      # 服务器接口
│   └── task_client.h      # 客户端接口
├── src/                    # 实现文件
│   ├── task_server.cpp    # 服务器实现
│   └── task_client.cpp    # 客户端实现
└── examples/               # 示例程序
    ├── server_demo.cpp    # 服务器示例
    └── client_demo.cpp    # 客户端示例
```

## 🎯 核心概念

### 1. **任务服务器 (TaskServer)**
- 接收客户端的任务请求（通过 eCAL Service）
- 在工作线程中执行任务
- 通过 Publisher 发送反馈和结果

### 2. **任务客户端 (TaskClient)**
- 通过 Service Client 发送任务
- 通过 Subscriber 接收反馈和结果
- 管理待处理任务列表

### 3. **通信机制**
- **任务请求**: Service (同步请求/响应)
- **反馈**: Publisher/Subscriber (异步)
- **结果**: Publisher/Subscriber (异步)

### 4. **简化的协议**
使用简单的字符串协议（用 `|` 分隔字段）：
- 任务请求: `task_type|task_data|client_id`
- 反馈消息: `task_id|client_id|feedback`
- 结果消息: `task_id|client_id|status|result`

## 🚀 编译和运行

### 编译
```bash
cd ecal_task_mini
mkdir build && cd build
cmake ..
make -j4
```

### 运行

**终端1 - 启动服务器:**
```bash
./server_demo
```

**终端2 - 启动客户端:**
```bash
./client_demo
```

## 📖 核心流程

### 服务器端流程:
1. 创建 Service Server 监听任务请求
2. 创建 Publisher 用于发送反馈和结果
3. 在 Service 回调中接收任务，生成任务ID，加入队列
4. 工作线程从队列取任务并执行
5. 执行过程中通过 TaskHandle 发送反馈和结果

### 客户端流程:
1. 创建 Service Client 用于发送任务请求
2. 创建 Subscriber 订阅反馈和结果
3. 发送任务时调用 Service，获取任务ID
4. 保存任务信息和回调函数
5. 在 Subscriber 回调中匹配任务ID，调用用户回调

## 🔑 关键设计点

### 1. **为什么任务请求用 Service？**
- 需要立即返回任务ID（同步）
- 客户端需要知道任务是否被接受

### 2. **为什么反馈/结果用 Pub/Sub？**
- 异步执行，不阻塞
- 支持多个反馈消息
- 解耦服务器和客户端

### 3. **client_id 的作用？**
- 区分不同客户端（多客户端场景）
- 确保消息发送给正确的客户端

### 4. **工作线程的作用？**
- 异步执行任务，不阻塞 Service 回调
- 支持任务排队和并发控制

## 💡 与完整版的差异

**简化的地方:**
- ❌ 没有 Protobuf（使用简单字符串协议）
- ❌ 没有任务取消
- ❌ 没有超时处理
- ❌ 没有错误恢复
- ❌ 没有日志系统
- ❌ 没有完整的错误处理

**保留的核心:**
- ✅ Service + Pub/Sub 混合架构
- ✅ 异步任务执行
- ✅ 反馈机制
- ✅ 任务句柄抽象
- ✅ 多任务类型支持

## 🎓 学习建议

1. **先运行示例**，观察输出，理解交互流程
2. **阅读 task_types.h**，理解基本类型定义
3. **阅读 server_demo.cpp**，看如何注册和处理任务
4. **阅读 client_demo.cpp**，看如何发送任务和接收结果
5. **阅读 task_server.cpp**，理解服务器实现细节
6. **阅读 task_client.cpp**，理解客户端实现细节
7. **修改代码**，添加自己的任务类型

## 🔧 扩展练习

1. 添加一个新的任务类型（如字符串反转）
2. 在反馈中添加进度百分比
3. 添加任务执行时间统计
4. 支持任务优先级
5. 添加任务取消功能
