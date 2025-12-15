#pragma once
#include "task_types.h"
#include <ecal/ecal.h>
#include <ecal/service/client.h>
#include <ecal/msg/subscriber.h>
#include <memory>
#include <string>
#include <map>
#include <mutex>

namespace ecal_task_mini {

class TaskClient {
public:
    TaskClient(const std::string& service_name);
    ~TaskClient();
    
    // 启动客户端
    bool Start();
    
    // 停止客户端
    void Stop();
    
    // 发送任务
    std::string SendTask(const std::string& task_type, 
                        const std::string& task_data,
                        ResultCallback result_callback,
                        FeedbackCallback feedback_callback = nullptr);

private:
    // 任务信息
    struct TaskInfo {
        std::string task_id;
        ResultCallback result_callback;
        FeedbackCallback feedback_callback;
    };
    
    // 反馈回调
    void OnFeedback(const eCAL::STopicId& topic_id, const eCAL::SDataTypeInformation& data_type_info, 
                    const eCAL::SReceiveCallbackData& data);
    
    // 结果回调
    void OnResult(const eCAL::STopicId& topic_id, const eCAL::SDataTypeInformation& data_type_info,
                  const eCAL::SReceiveCallbackData& data);
    
    std::string GenerateTaskId();

private:
    std::string service_name_;
    std::string client_id_;
    
    std::unique_ptr<eCAL::CServiceClient> service_client_;
    std::unique_ptr<eCAL::CSubscriber> feedback_subscriber_;
    std::unique_ptr<eCAL::CSubscriber> result_subscriber_;
    
    std::map<std::string, std::shared_ptr<TaskInfo>> pending_tasks_;
    std::mutex tasks_mutex_;
    
    int task_counter_ = 0;
};

} // namespace ecal_task_mini
