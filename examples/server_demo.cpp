#include "task_server.h"
#include <ecal/ecal.h>
#include <iostream>
#include <thread>
#include <chrono>

using namespace ecal_task_mini;

// 简单的计算任务: 计算平方
void ComputeSquare(const std::string& task_data, std::shared_ptr<TaskHandle> handle) {
    std::cout << "[Task] Computing square of: " << task_data << std::endl;
    
    try {
        // 发送反馈
        handle->SendFeedback("开始计算...");
        
        // 模拟计算
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        int number = std::stoi(task_data);
        int result = number * number;
        
        handle->SendFeedback("计算完成!");
        
        // 发送结果
        handle->SendResult(TaskStatus::SUCCEEDED, std::to_string(result));
        
    } catch (const std::exception& e) {
        handle->SendResult(TaskStatus::FAILED, std::string("Error: ") + e.what());
    }
}

// 字符串处理任务: 转大写
void ConvertToUpper(const std::string& task_data, std::shared_ptr<TaskHandle> handle) {
    std::cout << "[Task] Converting to uppercase: " << task_data << std::endl;
    
    handle->SendFeedback("开始转换...");
    
    std::string result = task_data;
    for (char& c : result) {
        c = std::toupper(c);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    handle->SendFeedback("转换完成!");
    handle->SendResult(TaskStatus::SUCCEEDED, result);
}

int main(int argc, char** argv) {
    // 初始化 eCAL
    eCAL::Initialize("ecal_task_server_demo");
    
    std::cout << "=== eCAL Task Server Demo ===" << std::endl;
    
    // 创建任务服务器
    TaskServer server("demo_service");
    
    // 注册任务类型
    server.RegisterTask("square", ComputeSquare);
    server.RegisterTask("upper", ConvertToUpper);
    
    // 启动服务器
    if (!server.Start()) {
        std::cerr << "Failed to start server!" << std::endl;
        return -1;
    }
    
    std::cout << "\n服务器已启动，等待任务请求..." << std::endl;
    std::cout << "按 Ctrl+C 退出\n" << std::endl;
    
    // 保持运行
    while (eCAL::Ok()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // 清理
    server.Stop();
    eCAL::Finalize();
    
    return 0;
}
