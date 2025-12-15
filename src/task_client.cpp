#include "task_client.h"
#include <iostream>
#include <sstream>
#include <chrono>

namespace ecal_task_mini {

TaskClient::TaskClient(const std::string& service_name) 
    : service_name_(service_name) {
    // 生成客户端ID
    auto now = std::chrono::system_clock::now().time_since_epoch();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    client_id_ = "client_" + std::to_string(ms);
}

TaskClient::~TaskClient() {
    Stop();
}

bool TaskClient::Start() {
    // 创建 Service Client
    eCAL::ServiceMethodInformationSetT methods;
    eCAL::SServiceMethodInformation method_info;
    method_info.method_name = "execute_task";
    method_info.request_type.name = "string";
    method_info.response_type.name = "string";
    methods.insert(method_info);
    
    service_client_ = std::make_unique<eCAL::CServiceClient>(service_name_, methods);
    
    // 创建反馈订阅者
    feedback_subscriber_ = std::make_unique<eCAL::CSubscriber>(service_name_ + "_feedback");
    feedback_subscriber_->SetReceiveCallback(
        [this](const eCAL::STopicId& topic_id, const eCAL::SDataTypeInformation& data_type_info,
               const eCAL::SReceiveCallbackData& data) {
            OnFeedback(topic_id, data_type_info, data);
        });
    
    // 创建结果订阅者
    result_subscriber_ = std::make_unique<eCAL::CSubscriber>(service_name_ + "_result");
    result_subscriber_->SetReceiveCallback(
        [this](const eCAL::STopicId& topic_id, const eCAL::SDataTypeInformation& data_type_info,
               const eCAL::SReceiveCallbackData& data) {
            OnResult(topic_id, data_type_info, data);
        });
    
    std::cout << "[Client] Started with ID: " << client_id_ << std::endl;
    return true;
}

void TaskClient::Stop() {
    service_client_.reset();
    feedback_subscriber_.reset();
    result_subscriber_.reset();
    std::cout << "[Client] Stopped" << std::endl;
}

std::string TaskClient::SendTask(const std::string& task_type, 
                                 const std::string& task_data,
                                 ResultCallback result_callback,
                                 FeedbackCallback feedback_callback) {
    // 简单协议: task_type|task_data|client_id
    std::string request = task_type + "|" + task_data + "|" + client_id_;
    
    // 调用服务
    eCAL::ServiceResponseVecT response_vec;
    bool success = service_client_->CallWithResponse("execute_task", request, response_vec, 1000);
    
    if (!success || response_vec.empty()) {
        std::cerr << "[Client] Failed to send task" << std::endl;
        return "";
    }
    
    std::string task_id = response_vec[0].response;
    
    // 保存任务信息
    auto task_info = std::make_shared<TaskInfo>();
    task_info->task_id = task_id;
    task_info->result_callback = result_callback;
    task_info->feedback_callback = feedback_callback;
    
    {
        std::lock_guard<std::mutex> lock(tasks_mutex_);
        pending_tasks_[task_id] = task_info;
    }
    
    std::cout << "[Client] Task sent: " << task_id << std::endl;
    return task_id;
}

void TaskClient::OnFeedback(const eCAL::STopicId& topic_id, const eCAL::SDataTypeInformation& data_type_info,
                           const eCAL::SReceiveCallbackData& data) {
    // 获取消息内容
    std::string msg(static_cast<const char*>(data.buffer), data.buffer_size);
    
    // 解析: task_id|client_id|feedback
    std::istringstream iss(msg);
    std::string task_id_str, client_id, feedback;
    std::getline(iss, task_id_str, '|');
    std::getline(iss, client_id, '|');
    std::getline(iss, feedback, '|');
    
    // 检查是否是发给此客户端的
    if (client_id != client_id_) return;
    
    std::lock_guard<std::mutex> lock(tasks_mutex_);
    auto it = pending_tasks_.find(task_id_str);
    if (it != pending_tasks_.end() && it->second->feedback_callback) {
        std::cout << "[Client] Feedback received for task: " << task_id_str << std::endl;
        it->second->feedback_callback(feedback);
    }
}

void TaskClient::OnResult(const eCAL::STopicId& topic_id, const eCAL::SDataTypeInformation& data_type_info,
                         const eCAL::SReceiveCallbackData& data) {
    // 获取消息内容
    std::string msg(static_cast<const char*>(data.buffer), data.buffer_size);
    
    // 解析: task_id|client_id|status|result
    std::istringstream iss(msg);
    std::string task_id_str, client_id, status_str, result;
    std::getline(iss, task_id_str, '|');
    std::getline(iss, client_id, '|');
    std::getline(iss, status_str, '|');
    std::getline(iss, result, '|');
    
    // 检查是否是发给此客户端的
    if (client_id != client_id_) return;
    
    TaskStatus status = (status_str == "SUCCEEDED") ? TaskStatus::SUCCEEDED : TaskStatus::FAILED;
    
    std::lock_guard<std::mutex> lock(tasks_mutex_);
    auto it = pending_tasks_.find(task_id_str);
    if (it != pending_tasks_.end()) {
        std::cout << "[Client] Result received for task: " << task_id_str 
                  << " (" << status_str << ")" << std::endl;
        if (it->second->result_callback) {
            it->second->result_callback(status, result);
        }
        pending_tasks_.erase(it);
    }
}

} // namespace ecal_task_mini
