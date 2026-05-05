/**
 * ============================================================================
 * FrameBuffer.h - 帧缓冲区管理器
 * ============================================================================
 *
 * 【设计原则：单一职责原则 SRP】
 * - 只负责帧缓冲区的内存管理
 * - 不包含处理逻辑
 *
 * 【设计原则：RAII（Resource Acquisition Is Initialization）】
 * - 构造时分配内存
 * - 析构时释放内存
 * - 自动管理生命周期
 *
 * 【设计原则：依赖倒置原则 DIP】
 * - 提供抽象接口
 * - 不依赖具体的处理逻辑
 *
 * 【功能】
 * - 双缓冲机制
 * - 内存池管理
 * - 引用计数
 *
 * ============================================================================
 */

#ifndef CAMERA_STREAM_FRAME_BUFFER_H
#define CAMERA_STREAM_FRAME_BUFFER_H

#include <cstdint>
#include <memory>
#include <atomic>
#include <mutex>

namespace camera_stream {
namespace core {

// ============================================================================
// 帧缓冲区接口
// ============================================================================
/**
 * @brief 帧缓冲区接口
 *
 * 【设计模式：工厂模式 + RAII】
 * - 封装缓冲区生命周期
 * - 自动内存管理
 */
class IFrameBuffer {
public:
    virtual ~IFrameBuffer() = default;

    /**
     * @brief 获取数据指针
     */
    virtual uint8_t* GetData() = 0;

    /**
     * @brief 获取数据指针（常量）
     */
    virtual const uint8_t* GetData() const = 0;

    /**
     * @brief 获取缓冲区大小
     */
    virtual size_t GetSize() const = 0;

    /**
     * @brief 获取宽度
     */
    virtual int GetWidth() const = 0;

    /**
     * @brief 获取高度
     */
    virtual int GetHeight() const = 0;

    /**
     * @brief 获取引用计数
     */
    virtual int GetRefCount() const = 0;

    /**
     * @brief 增加引用计数
     */
    virtual void AddRef() = 0;

    /**
     * @brief 减少引用计数
     */
    virtual void Release() = 0;
};

// ============================================================================
// 帧缓冲区实现
// ============================================================================
/**
 * @brief 帧缓冲区实现
 *
 * 【设计模式：引用计数模式】
 * - 多个组件可以共享同一个缓冲区
 * - 引用计数归零时自动释放
 */
class FrameBuffer : public IFrameBuffer {
public:
    /**
     * @brief 创建帧缓冲区
     *
     * @param width 宽度
     * @param height 高度
     * @param format 像素格式（bytes per pixel）
     * @return 缓冲区智能指针
     */
    static std::shared_ptr<FrameBuffer> Create(int width, int height, int bytesPerPixel = 4);

    // =========================================================================
    // IFrameBuffer 实现
    // =========================================================================
    uint8_t* GetData() override {
        return data_.get();
    }

    const uint8_t* GetData() const override {
        return data_.get();
    }

    size_t GetSize() const override {
        return size_;
    }

    int GetWidth() const override {
        return width_;
    }

    int GetHeight() const override {
        return height_;
    }

    int GetRefCount() const override {
        return refCount_.load();
    }

    void AddRef() override {
        refCount_.fetch_add(1);
    }

    void Release() override {
        if (refCount_.fetch_sub(1) == 1) {
            // 最后一个引用，释放资源
            // 但由于使用 shared_ptr，这里不需要做任何事
        }
    }

    // =========================================================================
    // 析构函数
    // =========================================================================
    ~FrameBuffer() override = default;

protected:
    /**
     * @brief 构造函数
     */
    FrameBuffer(int width, int height, int bytesPerPixel);

private:
    /** 数据指针 */
    std::unique_ptr<uint8_t[]> data_;

    /** 缓冲区大小 */
    size_t size_;

    /** 宽度 */
    int width_;

    /** 高度 */
    int height_;

    /** 引用计数 */
    std::atomic<int> refCount_;
};

// ============================================================================
// 双缓冲管理器
// ============================================================================
/**
 * @brief 双缓冲管理器
 *
 * 【设计模式：双缓冲模式 Double Buffering】
 * - 前台缓冲区：用于读取
 * - 后台缓冲区：用于写入
 * - 避免读写冲突
 */
class DoubleBuffer {
public:
    /**
     * @brief 创建双缓冲管理器
     *
     * @param width 宽度
     * @param height 高度
     * @param bytesPerPixel 每像素字节数
     * @return 管理器智能指针
     */
    static std::shared_ptr<DoubleBuffer> Create(int width, int height, int bytesPerPixel = 4);

    /**
     * @brief 获取写入缓冲区
     */
    std::shared_ptr<FrameBuffer> GetWriteBuffer();

    /**
     * @brief 获取读取缓冲区
     */
    std::shared_ptr<FrameBuffer> GetReadBuffer() const;

    /**
     * @brief 交换缓冲区
     *
     * 【调用时机】
     * - 写入完成后
     * - 准备读取新数据时
     */
    void Swap();

    /**
     * @brief 获取宽度
     */
    int GetWidth() const { return width_; }

    /**
     * @brief 获取高度
     */
    int GetHeight() const { return height_; }

    /**
     * @brief 获取缓冲区大小
     */
    size_t GetBufferSize() const { return bufferSize_; }

private:
    /**
     * @brief 构造函数
     */
    DoubleBuffer(int width, int height, int bytesPerPixel);

    /** 写入缓冲区 */
    std::shared_ptr<FrameBuffer> writeBuffer_;

    /** 读取缓冲区 */
    std::shared_ptr<FrameBuffer> readBuffer_;

    /** 宽度 */
    int width_;

    /** 高度 */
    int height_;

    /** 缓冲区大小 */
    size_t bufferSize_;

    /** 互斥锁 */
    mutable std::mutex mutex_;
};

// ============================================================================
// 智能指针类型别名
// ============================================================================
using FrameBufferPtr = std::shared_ptr<IFrameBuffer>;
using DoubleBufferPtr = std::shared_ptr<DoubleBuffer>;

} // namespace core
} // namespace camera_stream

#endif // CAMERA_STREAM_FRAME_BUFFER_H
