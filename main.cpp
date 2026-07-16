#include <iostream>
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <sqlite3.h>
#include <vector>
#include <string>
#include <set>
#include "CentroidTracker.hpp" // Senin oluşturduğun header dosyası

// COCO Veri seti sınıf isimleri
const std::vector<std::string> classNames = {
    "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck", "boat", "traffic light",
    "fire hydrant", "stop sign", "parking meter", "bench", "bird", "cat", "dog", "horse", "sheep", "cow",
    "elephant", "bear", "zebra", "giraffe", "backpack", "umbrella", "handbag", "tie", "suitcase", "frisbee",
    "skis", "snowboard", "sports ball", "kite", "baseball bat", "baseball glove", "skateboard", "surfboard", "tennis racket", "bottle",
    "wine glass", "cup", "fork", "knife", "spoon", "bowl", "banana", "apple", "sandwich", "orange",
    "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair", "couch", "potted plant", "bed",
    "dining table", "toilet", "tv", "laptop", "mouse", "remote", "keyboard", "cell phone", "microwave", "oven",
    "toaster", "sink", "refrigerator", "book", "clock", "vase", "scissors", "teddy bear", "hair drier", "toothbrush"
};

void saveToDatabase(sqlite3* db, const std::string& label, int track_id) {
    char* zErrMsg = 0;
    // label (nesne ismi) artık dinamik geliyor
    std::string sql = "INSERT INTO detections (object_name, track_id, detected_at) VALUES ('" + label + "', " + std::to_string(track_id) + ", datetime('now'));";
    sqlite3_exec(db, sql.c_str(), 0, 0, &zErrMsg);
}

int main() {
    // 1. SQL ve Tracker Başlat
    sqlite3* db;
    sqlite3_open("tespitler.db", &db);
    sqlite3_exec(db, "CREATE TABLE IF NOT EXISTS detections (id INTEGER PRIMARY KEY, object_name TEXT, track_id INTEGER, detected_at TEXT);", 0, 0, 0);

    CentroidTracker tracker;
    std::set<int> logged_ids; // Spam önleyici

    // 2. Model ve Kamera
    cv::dnn::Net net = cv::dnn::readNetFromONNX("yolov8m.onnx");
    cv::VideoCapture cap(0);
    if (!cap.isOpened()) return -1;

    cv::Mat frame, blob;
    while (true) {
        cap >> frame;
        if (frame.empty()) break;

        float x_factor = frame.cols / 640.0;
        float y_factor = frame.rows / 640.0;

        cv::dnn::blobFromImage(frame, blob, 1/255.0, cv::Size(640, 640), cv::Scalar(0,0,0), true, false);
        net.setInput(blob);

        std::vector<cv::Mat> outputs;
        net.forward(outputs, net.getUnconnectedOutLayersNames());

        cv::Mat output = outputs[0].reshape(1, 84);
        cv::transpose(output, output);

        std::vector<cv::Rect> boxes;
        std::vector<float> confidences;
        std::vector<int> classIds;

        for (int i = 0; i < output.rows; i++) {
            float* data = output.ptr<float>(i);
            float* scores = data + 4;
            cv::Mat scoresMat(1, 80, CV_32F, scores);
            cv::Point classIdPoint;
            double maxScore;
            cv::minMaxLoc(scoresMat, 0, &maxScore, 0, &classIdPoint);

            if (maxScore > 0.5) {
                int centerX = (int)(data[0] * x_factor);
                int centerY = (int)(data[1] * y_factor);
                int width = (int)(data[2] * x_factor);
                int height = (int)(data[3] * y_factor);
                boxes.push_back(cv::Rect(centerX - width/2, centerY - height/2, width, height));
                confidences.push_back((float)maxScore);
                classIds.push_back(classIdPoint.x);
            }
        }

        std::vector<int> indices;
        cv::dnn::NMSBoxes(boxes, confidences, 0.5, 0.4, indices);

        // -- TAKİP BAŞLANGICI --
        std::vector<cv::Rect> finalBoxes;
        std::vector<std::string> finalLabels;

        for (int idx : indices) {
            finalBoxes.push_back(boxes[idx]);
            finalLabels.push_back(classNames[classIds[idx]]); // İsimleri burada eşliyoruz
        }

        tracker.update(finalBoxes, finalLabels); // İsmi ve yeri tracker'a gönder

        // 1. Tespitleri Çiz (Kırmızı)
        for (int idx : indices) {
            cv::rectangle(frame, boxes[idx], cv::Scalar(0, 0, 255), 2);
        }

        // 2. Takip noktalarını ve isimleri çiz (Mavi)
        for (auto const& [id, obj] : tracker.objects) {
            std::string idLabel = obj.label + " (ID:" + std::to_string(id) + ")";
            cv::circle(frame, obj.center, 5, cv::Scalar(255, 0, 0), -1);
            cv::putText(frame, idLabel, obj.center, cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 0, 0), 2);

            // SADECE DOĞRULANMIŞ (en az 20 kare görünen) VE YENİ OLANLARI KAYDET
            if (obj.hits >= 20 && logged_ids.find(id) == logged_ids.end()) {
                saveToDatabase(db, obj.label, id); // Artık gerçek label gidiyor!
                logged_ids.insert(id);
                std::cout << "Yeni nesne: " << obj.label << " (ID " << id << ")" << std::endl;
            }
        }

        cv::imshow("Akilli Takip", frame);
        if (cv::waitKey(1) == 'q') break;
    }
    sqlite3_close(db);
    return 0;
}