/**
 * ============================================================================
 * FrameBuffer.cpp - 帧缓冲区管理器实现
 * ============================================================================
 */

#include "frame_buffer.h"
#include <cstring>

namespace camera_stream {
namespace core {

// ============================================================================
// 日志宏
// ============================================================================
#define LOG_TAG "FrameBuffer"
#define LOGI(...) printf("[I][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")
#define LOGE(...) printf("[E][%s] ", LOG_TAG); printf(__VA_ARGS__); printf("\n")

// ============================================================================
// FrameBuffer 实现
// ============================================================================
std::shared_ptr<FrameBuffer> FrameBuffer::Create(int width, int height, int bytesPerPixel) {
    return std::shared_ptr<FrameBuffer>(new FrameBuffer(width, height, bytesPerPixel));
}

FrameBuffer::FrameBuffer(int width, int height, int bytesPerPixel)
    : size_(static_cast<size_t>(width) * height * bytesPerPixel)
    , width_(width)
    , height_(height)
    , refCount_(1) {

    data_.reset(new uint8_t[size_]);
    LOGI("FrameBuffer created: %dx%d, size=%zu", width, height, size_);
}

// ============================================================================
// DoubleBuffer 实现
// ============================================================================
std::shared_ptr<DoubleBuffer> DoubleBuffer::Create(int width, int height, int bytesPerPixel) {
    return std::shared_ptr<DoubleBuffer>(new DoubleBuffer(width, height, bytesPerPixel));
}

DoubleBuffer::DoubleBuffer(int width, int height, int bytesPerPixel)
    : width_(width)
    , height_(height)
    , bufferSize_(static_cast<size_t>(width) * height * bytesPerPixel) {

    // 创建两个缓冲区
    writeBuffer_ = FrameBuffer::Create(width, height, bytesPerPixel);
    readBuffer_ = FrameBuffer::Create(width, height, bytesPerPixel);

    LOGI("DoubleBuffer created: %dx%d, buffer_size=%zu", width, height, bufferSize_);
}

std::shared_ptr<FrameBuffer> DoubleBuffer::GetWriteBuffer() {
    std::lock_guard<std::mutex> lock(mutex_);
    return writeBuffer_;
}

std::shared_ptr<FrameBuffer> DoubleBuffer::GetReadBuffer() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return readBuffer_;
}

void DoubleBuffer::Swap() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::swap(writeBuffer_, readBuffer_);
}

} // namespace core
} // namespace camera_stream
