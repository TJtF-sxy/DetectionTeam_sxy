#pragma once

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

// Linux 版 GalaxySDK 只提供 C 接口（inc/GxIAPI.h），没有 Windows 的 C++ 封装。
#include <GxIAPI.h>

struct CameraConfig {
    std::string sn;                      // 相机序列号，为空则自动枚举第一台
    double exposure_time_us = 2000.0;    // 曝光时间（微秒）
    double gain_db = 0.0;                // 增益（dB）
    int width = 0;                       // ROI 宽度，0 表示不设置
    int height = 0;                      // ROI 高度，0 表示不设置
    int offset_x = 0;
    int offset_y = 0;
    bool trigger_off = true;             // 连续采集模式下通常关闭触发
    bool balance_white_auto = false;     // 自动白平衡
    double balance_white_red;   // 白平衡红通道增益
    double balance_white_blue;  // 白平衡蓝通道增益
    double balance_white_green; // 白平衡绿通道增益
};

// 一帧图像的深拷贝，按 8bit 单通道像素解释，可直接交给 cv::Mat 引用
class CImageData {
public:
    uint8_t* GetImageAddr() { return data_.data(); }
    int GetWidth() const { return width_; }
    int GetHeight() const { return height_; }
    uint64_t GetFrameId() const { return frame_id_; }

    void assign(const void* src, size_t size, int width, int height, uint64_t frame_id) {
        width_ = width;
        height_ = height;
        frame_id_ = frame_id;
        data_.resize(size);
        if (src != nullptr && size > 0) {
            std::memcpy(data_.data(), src, size);
        }
        const size_t expected = static_cast<size_t>(width_) * static_cast<size_t>(height_);
        if (data_.size() < expected) {
            data_.resize(expected, 0);
        }
    }

private:
    std::vector<uint8_t> data_;
    int width_ = 0;
    int height_ = 0;
    uint64_t frame_id_ = 0;
};

using CImageDataPointer = std::shared_ptr<CImageData>;

class CameraCapture {
public:
    CameraCapture() = default;
    ~CameraCapture();

    // 加载 YAML 配置
    bool loadConfig(const std::string& yaml_path);

    // 初始化 SDK、打开相机并应用配置
    bool open();
    bool start();

    // 连续采集：阻塞取一帧，成功返回 true
    bool grab(CImageDataPointer& image, int timeout_ms = 1000);

    // 停止采集并释放资源
    void stop();
    void close();

    const CameraConfig& config() const { return config_; }

private:
    bool applyConfig();

    CameraConfig config_;
    GX_DEV_HANDLE device_ = nullptr;
    bool opened_ = false;
    bool started_ = false;
};