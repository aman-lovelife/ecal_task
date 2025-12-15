#include "task_client.h"
#include <ecal/ecal.h>
#include <iostream>
#include <thread>
#include <chrono>
#include <atomic>

using namespace ecal_task_mini;

int main(int argc, char** argv) {
    // 初始化 eCAL
    eCAL::Initialize("ecal_task_client_demo");
    
    std::cout << "=== eCAL Task Client Demo ===" << std::endl;
    
    // 创建任务客户端
    TaskClient client("demo_service");
    
    if (!client.Start()) {
        std::cerr << "Failed to start client!" << std::endl;
        return -1;
    }
    
    // 等待连接建立
    std::cout << "等待服务器连接..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    std::atomic<int> completed_tasks{0};
    
    // 测试1: 计算平方
    std::cout << "\n[测试1] 发送计算任务: 5 的平方" << std::endl;
    client.SendTask("square", "5",
        [&](TaskStatus status, const std::string& result) {
            std::cout << "  ✓ 结果: " << result << std::endl;
            completed_tasks++;
        },
        [](const std::string& feedback) {
            std::cout << "  → 反馈: " << feedback << std::endl;
        });
    
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    // 测试2: 字符串转大写
    std::cout << "\n[测试2] 发送字符串转换任务: hello" << std::endl;
    client.SendTask("upper", "hello",
        [&](TaskStatus status, const std::string& result) {
            std::cout << "  ✓ 结果: " << result << std::endl;
            completed_tasks++;
        },
        [](const std::string& feedback) {
            std::cout << "  → 反馈: " << feedback << std::endl;
        });
    
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 测试3: 多个任务并发
    std::cout << "\n[测试3] 并发发送多个任务" << std::endl;
    for (int i = 1; i <= 3; i++) {
        std::string task_data = std::to_string(i);
        client.SendTask("square", task_data,
            [&, i](TaskStatus status, const std::string& result) {
                std::cout << "  ✓ 任务" << i << " 结果: " << result << std::endl;
                completed_tasks++;
            },
            [i](const std::string& feedback) {
                std::cout << "  → 任务" << i << " 反馈: " << feedback << std::endl;
            });
    }
    
    // 等待所有任务完成
    std::cout << "\n等待所有任务完成..." << std::endl;
    while (completed_tasks < 5 && eCAL::Ok()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    std::cout << "\n=== 所有任务完成 ===" << std::endl;
    std::cout << "完成任务数: " << completed_tasks.load() << std::endl;
    
    // 清理
    client.Stop();
    eCAL::Finalize();
    
    return 0;
}
