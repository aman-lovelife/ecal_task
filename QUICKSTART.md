# eCAL Task Mini - 快速上手指南

## 🎯 5分钟快速理解

### 核心原理图

```
客户端 (TaskClient)                        服务器 (TaskServer)
     |                                            |
     | 1. Service Call                            |
     |    "execute_task"                          |
     |  (task_type|task_data|client_id)          |
     |============================================>| 
     |                                            | 2. 加入任务队列
     |                                            | 3. 工作线程执行任务
     |                                            |    
     | <============================================|
     |    4. Publish "feedback"                   |
     |    (task_id|client_id|feedback)            |
     |                                            |
     | <============================================|
     |    5. Publish "result"                     |
     |    (task_id|client_id|status|result)       |
     |                                            |
     | 6. 调用用户回调                             |
```

## 📚 核心概念

### 1. 三种通信方式

| 方式 | 用途 | 特点 |
|------|------|------|
| **Service** | 任务请求 | 同步，需要立即响应 |
| **Publisher** (反馈) | 任务进度 | 异步，可多次发送 |
| **Publisher** (结果) | 任务结果 | 异步，一次性发送 |

### 2. 任务执行流程

1. **客户端**: 调用 `SendTask()` → Service Call → 获得 task_id
2. **服务器**: Service回调 → 生成task_id → 加入队列 → 返回task_id
3. **工作线程**: 从队列取任务 → 调用用户函数
4. **任务函数**: 通过 `TaskHandle` 发送反馈和结果
5. **客户端**: Subscriber接收 → 调用用户回调

## 🔍 代码导读

### 服务器端 (5个关键点)

```cpp
// 1. 创建服务器
TaskServer server("service_name");

// 2. 注册任务处理函数
server.RegisterTask("task_type", [](const std::string& data, std::shared_ptr<TaskHandle> handle) {
    // 3. 发送反馈 (可选，可多次)
    handle->SendFeedback("正在处理...");
    
    // 处理任务...
    
    // 4. 发送结果 (必须，一次)
    handle->SendResult(TaskStatus::SUCCEEDED, "result_data");
});

// 5. 启动服务
server.Start();
```

### 客户端 (3个关键点)

```cpp
// 1. 创建客户端
TaskClient client("service_name");
client.Start();

// 2. 发送任务
client.SendTask("task_type", "task_data",
    // 结果回调
    [](TaskStatus status, const std::string& result) {
        std::cout << "结果: " << result << std::endl;
    },
    // 反馈回调 (可选)
    [](const std::string& feedback) {
        std::cout << "反馈: " << feedback << std::endl;
    }
);

// 3. 等待完成 (eCAL消息在后台处理)
```

## 🎓 学习路径

### 第1步: 运行示例 (5分钟)
```bash
# 终端1
cd /home/agv/workspace/ecal_task_mini/build
./server_demo

# 终端2
./client_demo
```

观察输出，理解交互过程。

### 第2步: 阅读源码 (30分钟)

**推荐顺序:**
1. `include/task_types.h` (5分钟) - 基础类型
2. `examples/server_demo.cpp` (5分钟) - 如何使用服务器
3. `examples/client_demo.cpp` (5分钟) - 如何使用客户端
4. `include/task_server.h` (5分钟) - 服务器接口
5. `include/task_client.h` (5分钟) - 客户端接口
6. `src/task_server.cpp` (重点，15分钟) - 服务器实现
7. `src/task_client.cpp` (10分钟) - 客户端实现

### 第3步: 实践练习 (1小时)

#### 练习1: 添加新任务类型
创建一个计算阶乘的任务:
```cpp
void FactorialTask(const std::string& task_data, std::shared_ptr<TaskHandle> handle) {
    int n = std::stoi(task_data);
    handle->SendFeedback("开始计算阶乘");
    
    long long result = 1;
    for (int i = 1; i <= n; i++) {
        result *= i;
        if (i % 10 == 0) {
            handle->SendFeedback("计算进度: " + std::to_string(i) + "/" + std::to_string(n));
        }
    }
    
    handle->SendResult(TaskStatus::SUCCEEDED, std::to_string(result));
}

// 在 server_demo.cpp 中注册
server.RegisterTask("factorial", FactorialTask);
```

#### 练习2: 添加进度百分比
修改 ComputeSquare 任务，显示进度:
```cpp
void ComputeSquare(const std::string& task_data, std::shared_ptr<TaskHandle> handle) {
    handle->SendFeedback("进度: 0%");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    handle->SendFeedback("进度: 50%");
    int number = std::stoi(task_data);
    int result = number * number;
    
    handle->SendFeedback("进度: 100%");
    handle->SendResult(TaskStatus::SUCCEEDED, std::to_string(result));
}
```

#### 练习3: 错误处理
添加一个会失败的任务:
```cpp
void DivideTask(const std::string& task_data, std::shared_ptr<TaskHandle> handle) {
    // task_data 格式: "10/2"
    size_t pos = task_data.find('/');
    if (pos == std::string::npos) {
        handle->SendResult(TaskStatus::FAILED, "Invalid format");
        return;
    }
    
    int a = std::stoi(task_data.substr(0, pos));
    int b = std::stoi(task_data.substr(pos + 1));
    
    if (b == 0) {
        handle->SendResult(TaskStatus::FAILED, "Division by zero");
        return;
    }
    
    int result = a / b;
    handle->SendResult(TaskStatus::SUCCEEDED, std::to_string(result));
}
```

## 🔧 调试技巧

### 1. 查看 eCAL 通信
```bash
# 查看所有 topic
ecal_mon_cli -t

# 查看所有 service
ecal_mon_cli -s
```

### 2. 添加详细日志
在关键位置添加 `std::cout`:
- Service 回调收到请求时
- 任务加入队列时
- 任务开始执行时
- 发送反馈/结果时
- Subscriber 收到消息时

### 3. 检查 client_id
确保客户端能正确过滤消息:
```cpp
std::cout << "[DEBUG] My client_id: " << client_id_ << std::endl;
std::cout << "[DEBUG] Message client_id: " << client_id << std::endl;
```

## 📖 常见问题

### Q1: 为什么收不到反馈/结果？
A: 检查以下几点:
1. client_id 是否匹配
2. Subscriber 是否正确创建
3. 服务器是否真的在发送
4. 等待时间是否足够

### Q2: 任务为什么没有执行？
A: 检查:
1. 任务类型是否注册
2. Service 调用是否成功
3. 工作线程是否运行
4. 任务是否加入队列

### Q3: 如何支持并发任务？
A: 启动多个工作线程:
```cpp
// 在 task_server.h 的构造函数中添加线程数参数
TaskServer(const std::string& service_name, int num_threads = 1);

// 启动多个工作线程
for (int i = 0; i < num_threads; i++) {
    worker_threads_.push_back(std::thread([this]() { WorkerThread(); }));
}
```

## 🎯 与完整版的对比

| 特性 | Mini 版 | 完整版 |
|------|---------|--------|
| 通信协议 | 简单字符串 | Protobuf |
| 任务取消 | ❌ | ✅ |
| 超时处理 | ❌ | ✅ |
| 错误恢复 | ❌ | ✅ |
| 日志系统 | ❌ | ✅ VnUtils |
| 代码行数 | ~500 | ~3000 |
| 理解难度 | ⭐ | ⭐⭐⭐⭐ |

## 🚀 下一步

理解了 Mini 版后，可以:
1. 查看完整版代码，理解 Protobuf 如何使用
2. 理解任务取消机制
3. 理解超时和错误恢复
4. 理解连接监控
5. 学习如何集成到实际项目

**Happy Coding! 🎉**
