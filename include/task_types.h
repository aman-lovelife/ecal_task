#pragma once
#include <string>
#include <functional>
#include <memory>

namespace ecal_task_mini {

// 任务状态
enum class TaskStatus {
    PENDING,
    RUNNING,
    SUCCEEDED,
    FAILED
};

// 任务句柄 - 用于在任务执行中发送反馈和结果
class TaskHandle {
public:
    virtual ~TaskHandle() = default;
    virtual void SendFeedback(const std::string& feedback) = 0;
    virtual void SendResult(TaskStatus status, const std::string& result) = 0;
    virtual std::string GetTaskId() const = 0;
};

// 任务执行函数类型
using TaskFunction = std::function<void(const std::string& task_data, std::shared_ptr<TaskHandle> handle)>;

// 回调函数类型
using ResultCallback = std::function<void(TaskStatus status, const std::string& result)>;
using FeedbackCallback = std::function<void(const std::string& feedback)>;

} // namespace ecal_task_mini
