#pragma once
#include "task_types.h"
#include <ecal/ecal.h>
#include <ecal/service/server.h>
#include <ecal/msg/publisher.h>
#include <memory>
#include <string>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <map>

namespace ecal_task_mini {

class TaskServer {
public:
    TaskServer(const std::string& service_name);
    ~TaskServer();
    
    // 注册任务处理函数
    void RegisterTask(const std::string& task_type, TaskFunction func);
    
    // 启动服务
    bool Start();
    
    // 停止服务
    void Stop();

private:
    // 任务项
    struct TaskItem {
        std::string task_id;
        std::string task_type;
        std::string task_data;
        std::string client_id;
    };
    
    // 任务句柄实现
    class TaskHandleImpl : public TaskHandle {
    public:
        TaskHandleImpl(const std::string& task_id, TaskServer* server, const std::string& client_id);
        void SendFeedback(const std::string& feedback) override;
        void SendResult(TaskStatus status, const std::string& result) override;
        std::string GetTaskId() const override { return task_id_; }
        
    private:
        std::string task_id_;
        std::string client_id_;
        TaskServer* server_;
        bool completed_ = false;
    };
    
    // Service 回调 - 接收任务请求
    int OnTaskRequest(const eCAL::SServiceMethodInformation& method_info,
                      const std::string& request, std::string& response);
    
    // 工作线程
    void WorkerThread();
    
    // 执行任务
    void ExecuteTask(std::shared_ptr<TaskItem> task_item);
    
    // 发送反馈
    void SendFeedbackInternal(const std::string& task_id, const std::string& client_id, const std::string& feedback);
    
    // 发送结果
    void SendResultInternal(const std::string& task_id, const std::string& client_id, 
                           TaskStatus status, const std::string& result);

private:
    std::string service_name_;
    std::unique_ptr<eCAL::CServiceServer> service_server_;
    std::unique_ptr<eCAL::CPublisher> feedback_publisher_;
    std::unique_ptr<eCAL::CPublisher> result_publisher_;
    
    std::map<std::string, TaskFunction> task_functions_;
    
    std::queue<std::shared_ptr<TaskItem>> task_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_cv_;
    
    std::thread worker_thread_;
    bool running_ = false;
};

} // namespace ecal_task_mini
