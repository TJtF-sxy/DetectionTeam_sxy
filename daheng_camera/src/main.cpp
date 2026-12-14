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
        uint8_t* raw = static_cast<uint8_t*>(image->GetImageAddr());
        int h = image->GetHeight();
        int w = image->GetWidth();
        cv::Mat bayer(h, w, CV_8UC1, raw);
        cv::Mat mat;
        cv::cvtColor(bayer, mat, cv::COLOR_BayerBG2BGR);

        //cv::imshow("Daheng Capture", mat);
        //if (cv::waitKey(1) == 'q') break;
        // 注释掉这两行
        static int frame_idx = 0;
        if (++frame_idx % 30 == 0) {   // 每 30 帧存一张，避免刷盘太快
            cv::imwrite("capture_" + std::to_string(frame_idx) + ".png", mat);
            std::cout << "saved frame " << frame_idx << std::endl;
        }
    }

    cam.stop();
    cam.close();
    //cv::destroyAllWindows();
    return 0;
}