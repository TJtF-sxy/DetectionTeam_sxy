#include "camera_capture.h"
#include <yaml-cpp/yaml.h>
#include <iostream>

namespace {

void check(const char* what, GX_STATUS status) {
    if (status != GX_STATUS_SUCCESS) {
        std::cerr << "[WARN] " << what << " failed, status=" << status << std::endl;
    }
}

}  // namespace

CameraCapture::~CameraCapture() {
    stop();
    close();
}

bool CameraCapture::loadConfig(const std::string& yaml_path) {
    try {
        YAML::Node root = YAML::LoadFile(yaml_path);
        auto cam = root["camera"];
        if (!cam) {
            std::cerr << "YAML 缺少 camera 节点" << std::endl;
            return false;
        }

        config_.sn              = cam["sn"].as<std::string>("");
        config_.exposure_time_us = cam["exposure_time_us"].as<double>(2000.0);
        config_.gain_db          = cam["gain_db"].as<double>(0.0);
        config_.width            = cam["width"].as<int>(0);
        config_.height           = cam["height"].as<int>(0);
        config_.offset_x         = cam["offset_x"].as<int>(0);
        config_.offset_y         = cam["offset_y"].as<int>(0);
        config_.trigger_off      = cam["trigger_off"].as<bool>(true);
        config_.balance_white_auto = cam["balance_white_auto"].as<bool>(false);
        config_.balance_white_red = cam["balance_white_red"].as<double>(1.6992);
        config_.balance_white_blue = cam["balance_white_blue"].as<double>(1.6992);
        config_.balance_white_green = cam["balance_white_green"].as<double>(1.6992);
        return true;
    } catch (const std::exception& e) {
        std::cerr << "加载 YAML 失败: " << e.what() << std::endl;
        return false;
    }
}

bool CameraCapture::open() {
    GX_STATUS status = GXInitLib();
    if (status != GX_STATUS_SUCCESS) {
        std::cerr << "初始化 GalaxySDK 失败, status=" << status << std::endl;
        return false;
    }

    uint32_t device_num = 0;
    status = GXUpdateAllDeviceList(&device_num, 1000);
    if (status != GX_STATUS_SUCCESS) {
        std::cerr << "枚举相机失败, status=" << status << std::endl;
        GXCloseLib();
        return false;
    }
    if (device_num == 0) {
        std::cerr << "未检测到大恒相机，请检查连接与 udev 权限" << std::endl;
        GXCloseLib();
        return false;
    }

    if (config_.sn.empty()) {
        status = GXOpenDeviceByIndex(1, &device_);
    } else {
        GX_OPEN_PARAM open_param;
        open_param.openMode = GX_OPEN_SN;
        open_param.accessMode = GX_ACCESS_EXCLUSIVE;
        open_param.pszContent = const_cast<char*>(config_.sn.c_str());
        status = GXOpenDevice(&open_param, &device_);
    }
    if (status != GX_STATUS_SUCCESS || device_ == nullptr) {
        std::cerr << "打开相机失败, status=" << status
                  << (config_.sn.empty() ? "" : ", SN=" + config_.sn) << std::endl;
        device_ = nullptr;
        GXCloseLib();
        return false;
    }
    opened_ = true;

    check("AcquisitionMode",
          GXSetEnumValueByString(device_, "AcquisitionMode", "Continuous"));

    // 参数配置必须在采集开始前完成
    if (!applyConfig()) {
        close();
        return false;
    }

    uint64_t buffer_num = 5;
    check("AcquisitionBufferNumber", GXSetAcqusitionBufferNumber(device_, buffer_num));
    return true;
}

bool CameraCapture::applyConfig() {
    // 关闭自动曝光/自动增益，才能手动设置
    check("ExposureAuto OFF", GXSetEnumValueByString(device_, "ExposureAuto", "Off"));
    check("GainAuto OFF", GXSetEnumValueByString(device_, "GainAuto", "Off"));

    // 触发模式：连续采集通常关闭触发，否则显式开启
    if (config_.trigger_off) {
        check("TriggerMode OFF", GXSetEnumValueByString(device_, "TriggerMode", "Off"));
    } else {
        check("TriggerMode ON", GXSetEnumValueByString(device_, "TriggerMode", "On"));
    }

    // 曝光时间（微秒）
    if (config_.exposure_time_us > 0) {
        check("ExposureTime",
              GXSetFloatValue(device_, "ExposureTime", config_.exposure_time_us));
    }

    // 增益（dB）
    if (config_.gain_db >= 0) {
        check("Gain", GXSetFloatValue(device_, "Gain", config_.gain_db));
    }

    // ROI：先复位 Offset，再设 Width/Height，最后设目标 Offset，避免超出范围
    if (config_.width > 0 && config_.height > 0) {
        check("OffsetX reset", GXSetIntValue(device_, "OffsetX", 0));
        check("OffsetY reset", GXSetIntValue(device_, "OffsetY", 0));
        check("Width", GXSetIntValue(device_, "Width", config_.width));
        check("Height", GXSetIntValue(device_, "Height", config_.height));
        if (config_.offset_x > 0) {
            check("OffsetX", GXSetIntValue(device_, "OffsetX", config_.offset_x));
        }
        if (config_.offset_y > 0) {
            check("OffsetY", GXSetIntValue(device_, "OffsetY", config_.offset_y));
        }
    }

    // 可选：设置像素格式，例如 BayerRG8
    // check("PixelFormat", GXSetEnumValueByString(device_, "PixelFormat", "BayerRG8"));

    return true;
}

bool CameraCapture::start() {
    if (!opened_ || started_) return opened_;

    GX_STATUS status = GXStreamOn(device_);
    if (status != GX_STATUS_SUCCESS) {
        std::cerr << "开启采集流失败, status=" << status << std::endl;
        return false;
    }
    started_ = true;
    return true;
}

bool CameraCapture::grab(CImageDataPointer& image, int timeout_ms) {
    if (!started_) return false;

    PGX_FRAME_DATA_EX frame = nullptr;
    GX_STATUS status = GXDQBufEx(device_, &frame, static_cast<uint32_t>(timeout_ms));
    if (status == GX_STATUS_TIMEOUT) {
        return false;
    }
    if (status != GX_STATUS_SUCCESS || frame == nullptr) {
        std::cerr << "取图失败, status=" << status << std::endl;
        return false;
    }

    const bool valid = (frame->nStatus == GX_FRAME_STATUS_SUCCESS);
    if (valid) {
        auto out = std::make_shared<CImageData>();
        out->assign(reinterpret_cast<const void*>(static_cast<uintptr_t>(frame->pImgBuf)),
                    static_cast<size_t>(frame->nImgSize),
                    frame->nWidth, frame->nHeight, frame->nFrameID);
        image = std::move(out);
    }

    check("QueueBuffer", GXQBufEx(device_, frame));
    return valid;
}

void CameraCapture::stop() {
    if (!started_) return;

    check("StreamOff", GXStreamOff(device_));
    started_ = false;
}

void CameraCapture::close() {
    stop();

    if (device_ != nullptr) {
        check("CloseDevice", GXCloseDevice(device_));
        device_ = nullptr;
    }
    if (opened_) {
        check("CloseLib", GXCloseLib());
        opened_ = false;
    }
}
