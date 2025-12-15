#include "task_server.h"
#include <iostream>
#include <sstream>
#include <chrono>

namespace ecal_task_mini {

TaskServer::TaskServer(const std::string& service_name) 
    : service_name_(service_name) {
}

TaskServer::~TaskServer() {
    Stop();
}

void TaskServer::RegisterTask(const std::string& task_type, TaskFunction func) {
    task_functions_[task_type] = func;
    std::cout << "[Server] Registered task type: " << task_type << std::endl;
}

bool TaskServer::Start() {
    // 创建 Service Server
    service_server_ = std::make_unique<eCAL::CServiceServer>(service_name_);
    
    // 注册 execute_task 方法
    eCAL::SServiceMethodInformation method_info;
    method_info.method_name = "execute_task";
    method_info.request_type.name = "string";
    method_info.response_type.name = "string";
    
    service_server_->SetMethodCallback(method_info,
        [this](const eCAL::SServiceMethodInformation& method_info,
               const std::string& request, std::string& response) -> int {
            return OnTaskRequest(method_info, request, response);
        });
    
    // 创建反馈和结果发布者
    feedback_publisher_ = std::make_unique<eCAL::CPublisher>(service_name_ + "_feedback");
    result_publisher_ = std::make_unique<eCAL::CPublisher>(service_name_ + "_result");
    
    // 启动工作线程
    running_ = true;
    worker_thread_ = std::thread([this]() { WorkerThread(); });
    
    std::cout << "[Server] Started on service: " << service_name_ << std::endl;
    return true;
}

void TaskServer::Stop() {
    running_ = false;
    queue_cv_.notify_all();
    if (worker_thread_.joinable()) {
        worker_thread_.join();
    }
    std::cout << "[Server] Stopped" << std::endl;
}

int TaskServer::OnTaskRequest(const eCAL::SServiceMethodInformation& method_info,
                              const std::string& request, std::string& response) {
    // 简单的字符串协议: task_type|task_data|client_id
    std::istringstream iss(request);
    std::string task_type, task_data, client_id;
    std::getline(iss, task_type, '|');
    std::getline(iss, task_data, '|');
    std::getline(iss, client_id, '|');
    
    // 生成任务ID
    auto now = std::chrono::system_clock::now().time_since_epoch();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    std::string task_id = "task_" + std::to_string(ms);
    
    // 创建任务项
    auto task_item = std::make_shared<TaskItem>();
    task_item->task_id = task_id;
    task_item->task_type = task_type;
    task_item->task_data = task_data;
    task_item->client_id = client_id;
    
    // 加入队列
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        task_queue_.push(task_item);
        queue_cv_.notify_one();
    }
    
    std::cout << "[Server] Task queued: " << task_id << " (type: " << task_type << ")" << std::endl;
    
    // 返回任务ID
    response = task_id;
    return 0;
}

void TaskServer::WorkerThread() {
    while (running_) {
        std::shared_ptr<TaskItem> task_item;
        
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            queue_cv_.wait(lock, [this]() { return !task_queue_.empty() || !running_; });
            
            if (!running_) break;
            
            if (!task_queue_.empty()) {
                task_item = task_queue_.front();
                task_queue_.pop();
            }
        }
        
        if (task_item) {
            ExecuteTask(task_item);
        }
    }
}

void TaskServer::ExecuteTask(std::shared_ptr<TaskItem> task_item) {
    std::cout << "[Server] Executing task: " << task_item->task_id << std::endl;
    
    // 查找任务函数
    auto it = task_functions_.find(task_item->task_type);
    if (it == task_functions_.end()) {
        std::cerr << "[Server] Unknown task type: " << task_item->task_type << std::endl;
        SendResultInternal(task_item->task_id, task_item->client_id, TaskStatus::FAILED, "Unknown task type");
        return;
    }
    
    // 创建任务句柄
    auto handle = std::make_shared<TaskHandleImpl>(task_item->task_id, this, task_item->client_id);
    
    // 执行任务
    try {
        it->second(task_item->task_data, handle);
    } catch (const std::exception& e) {
        std::cerr << "[Server] Task execution failed: " << e.what() << std::endl;
        SendResultInternal(task_item->task_id, task_item->client_id, TaskStatus::FAILED, e.what());
    }
}

void TaskServer::SendFeedbackInternal(const std::string& task_id, const std::string& client_id, 
                                      const std::string& feedback) {
    // 简单协议: task_id|client_id|feedback
    std::string msg = task_id + "|" + client_id + "|" + feedback;
    feedback_publisher_->Send(msg);
    std::cout << "[Server] Feedback sent for task: " << task_id << std::endl;
}

void TaskServer::SendResultInternal(const std::string& task_id, const std::string& client_id,
                                   TaskStatus status, const std::string& result) {
    // 简单协议: task_id|client_id|status|result
    std::string status_str = (status == TaskStatus::SUCCEEDED) ? "SUCCEEDED" : "FAILED";
    std::string msg = task_id + "|" + client_id + "|" + status_str + "|" + result;
    result_publisher_->Send(msg);
    std::cout << "[Server] Result sent for task: " << task_id << " (" << status_str << ")" << std::endl;
}

// TaskHandleImpl 实现
TaskServer::TaskHandleImpl::TaskHandleImpl(const std::string& task_id, TaskServer* server, 
                                           const std::string& client_id)
    : task_id_(task_id), server_(server), client_id_(client_id) {
}

void TaskServer::TaskHandleImpl::SendFeedback(const std::string& feedback) {
    if (server_ && !completed_) {
        server_->SendFeedbackInternal(task_id_, client_id_, feedback);
    }
}

void TaskServer::TaskHandleImpl::SendResult(TaskStatus status, const std::string& result) {
    if (server_ && !completed_) {
        server_->SendResultInternal(task_id_, client_id_, status, result);
        completed_ = true;
    }
}

} // namespace ecal_task_mini
