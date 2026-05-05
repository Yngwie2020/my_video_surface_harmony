/**
 * ============================================================================
 * FilterChain.cpp - 滤镜链处理器实现
 * ============================================================================
 */

#include "filter_chain.h"
#include <chrono>
#include <cstring>

namespace camera_stream {
namespace processor {

// ============================================================================
// 日志宏
// ============================================================================
#define LOG_TAG "FilterChain"
#define LOGI(...) printf("[I][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")
#define LOGE(...) printf("[E][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")
#define LOGW(...) printf("[W][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")

// ============================================================================
// 工厂方法
// ============================================================================
std::shared_ptr<FilterChain> FilterChain::Create(const FilterChainConfig& config) {
    return std::shared_ptr<FilterChain>(new FilterChain(config));
}

// ============================================================================
// 构造函数
// ============================================================================
FilterChain::FilterChain(const FilterChainConfig& config)
    : config_(config)
    , tempBufferSize_(0) {
    LOGI("FilterChain created");
}

// ============================================================================
// 滤镜管理
// ============================================================================
void FilterChain::AddFilter(FilterPtr filter) {
    if (!filter) {
        LOGE("Cannot add null filter");
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);

    // 检查是否已存在同名滤镜
    const std::string name = filter->GetName();
    auto it = filterIndex_.find(name);
    if (it != filterIndex_.end()) {
        LOGW("Filter '%s' already exists, replacing", name.c_str());
        filters_[it->second] = filter;
    } else {
        filterIndex_[name] = filters_.size();
        filters_.push_back(filter);
    }

    LOGI("Filter added: %s (total: %zu)", name.c_str(), filters_.size());
}

bool FilterChain::RemoveFilter(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = filterIndex_.find(name);
    if (it == filterIndex_.end()) {
        LOGW("Filter not found: %s", name.c_str());
        return false;
    }

    size_t index = it->second;
    filters_.erase(filters_.begin() + index);

    // 重建索引
    filterIndex_.clear();
    for (size_t i = 0; i < filters_.size(); ++i) {
        filterIndex_[filters_[i]->GetName()] = i;
    }

    LOGI("Filter removed: %s (remaining: %zu)", name.c_str(), filters_.size());
    return true;
}

FilterPtr FilterChain::GetFilter(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = filterIndex_.find(name);
    if (it == filterIndex_.end()) {
        return nullptr;
    }

    return filters_[it->second];
}

void FilterChain::Clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    filters_.clear();
    filterIndex_.clear();

    LOGI("All filters cleared");
}

// =========================================================================
// 启用/禁用控制
// =========================================================================
bool FilterChain::SetFilterEnabled(const std::string& name, bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = filterIndex_.find(name);
    if (it == filterIndex_.end()) {
        LOGW("Filter not found: %s", name.c_str());
        return false;
    }

    filters_[it->second]->SetEnabled(enabled);
    LOGI("Filter '%s' %s", name.c_str(), enabled ? "enabled" : "disabled");
    return true;
}

bool FilterChain::IsFilterEnabled(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = filterIndex_.find(name);
    if (it == filterIndex_.end()) {
        return false;
    }

    return filters_[it->second]->IsEnabled();
}

void FilterChain::EnableAllFilters() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& filter : filters_) {
        filter->SetEnabled(true);
    }

    LOGI("All filters enabled");
}

void FilterChain::DisableAllFilters() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& filter : filters_) {
        filter->SetEnabled(false);
    }

    LOGI("All filters disabled");
}

// ============================================================================
// IFrameProcessor 实现
// ============================================================================
ProcessResult FilterChain::Process(const FrameData& input, uint8_t* output) {
    if (!input.IsValid()) {
        LOGE("Invalid input data");
        return ProcessResult::kInvalidData;
    }

    if (output == nullptr) {
        LOGE("Output buffer is null");
        return ProcessResult::kInvalidData;
    }

    // 如果没有滤镜，直接拷贝
    if (filters_.empty()) {
        const size_t dataSize = input.GetDataSize();
        std::memcpy(output, input.data, dataSize);
        return ProcessResult::kSuccess;
    }

    auto startTime = std::chrono::high_resolution_clock::now();

    // 确保临时缓冲区足够大
    const size_t requiredSize = input.GetDataSize();
    if (tempBufferSize_ < requiredSize) {
        tempBuffer_.reset(new uint8_t[requiredSize]);
        tempBufferSize_ = requiredSize;
    }

    // 当前输入和输出指针
    const uint8_t* currentInput = input.data;
    uint8_t* currentOutput = (filters_.size() > 1) ? tempBuffer_.get() : output;

    // 逐个执行滤镜
    size_t filterIndex = 0;
    for (const auto& filter : filters_) {
        // 检查是否启用
        if (!filter->IsEnabled()) {
            if (config_.skipDisabled) {
                continue;
            }
        }

        // 执行滤镜
        ProcessResult result = filter->Process(
            FrameData(currentInput, input.width, input.height, input.stride),
            currentOutput
        );

        if (result != ProcessResult::kSuccess) {
            LOGE("Filter '%s' failed: %d", filter->GetName().c_str(),
                 static_cast<int>(result));

            if (config_.stopOnError) {
                return result;
            }
            // 继续处理，但使用上一次的输出作为输入
        }

        // 交换输入输出（最后一个滤镜直接输出到目标缓冲区）
        if (filterIndex < filters_.size() - 1) {
            // 不是最后一个滤镜，交换缓冲区
            std::swap(const_cast<uint8_t*&>(currentInput), currentOutput);

            // 如果当前输出是目标缓冲区，需要切换到临时缓冲区
            if (currentOutput == output) {
                currentOutput = tempBuffer_.get();
            }
        } else {
            // 最后一个滤镜，确保输出到目标缓冲区
            if (currentOutput != output) {
                std::memcpy(output, currentOutput, requiredSize);
            }
        }

        filterIndex++;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
        endTime - startTime).count();

    totalProcessingTimeUs_ += duration;
    processedFrameCount_++;

    return ProcessResult::kSuccess;
}

std::string FilterChain::GetDescription() const {
    std::lock_guard<std::mutex> lock(mutex_);

    char buffer[512];
    snprintf(buffer, sizeof(buffer),
             "FilterChain: %zu filters, skipDisabled=%s, stopOnError=%s",
             filters_.size(),
             config_.skipDisabled ? "yes" : "no",
             config_.stopOnError ? "yes" : "no");

    std::string desc = buffer;

    // 添加滤镜列表
    if (!filters_.empty()) {
        desc += " [";
        for (size_t i = 0; i < filters_.size(); ++i) {
            if (i > 0) desc += ", ";
            desc += filters_[i]->GetName();
            if (!filters_[i]->IsEnabled()) {
                desc += "(disabled)";
            }
        }
        desc += "]";
    }

    return desc;
}

// ============================================================================
// 性能监控
// ============================================================================
void FilterChain::ResetPerformanceStats() {
    totalProcessingTimeUs_ = 0;
    processedFrameCount_ = 0;
}

} // namespace processor
} // namespace camera_stream
