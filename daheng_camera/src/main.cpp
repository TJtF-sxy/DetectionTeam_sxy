#include "camera_capture.h"
#include <opencv2/opencv.hpp>
#include <iostream>

int main(int argc, char** argv) {
    std::string yaml_path = (argc > 1) ? argv[1] : "camera_config.yaml";

    CameraCapture cam;
    if (!cam.loadConfig(yaml_path)) {
        return -1;
    }
    if (!cam.open()) {
        return -1;
    }
    if (!cam.start()) {
        return -1;
    }

    std::cout << "开始连续采集，按 q 退出..." << std::endl;

    while (true) {
        CImageDataPointer image;
        if (!cam.grab(image, 1000)) {
            std::cerr << "取图超时或失败" << std::endl;
            if (cv::waitKey(1) == 'q') break;
            continue;
        }

        // 将 CImageDataPointer 转为 cv::Mat 仅作演示
        // 实际项目中建议结合 PixelFormat 做 Bayer→BGR 转换
        uint8_t* raw = static_cast<uint8_t*>(image->GetImageAddr());
        int h = image->GetHeight();
        int w = image->GetWidth();
        cv::Mat mat(h, w, CV_8UC1, raw);   // 假设 Mono8；彩色需按 Bayer 转换

        cv::imshow("Daheng Capture", mat);
        if (cv::waitKey(1) == 'q') break;
    }

    cam.stop();
    cam.close();
    cv::destroyAllWindows();
    return 0;
}