#ifndef CENTROID_TRACKER_HPP
#define CENTROID_TRACKER_HPP

#include <vector>
#include <map>
#include <set>
#include <string>
#include <algorithm>
#include <opencv2/opencv.hpp>

// Nesnenin hem yerini hem de ismini tutan yapı
struct TrackedObject {
    cv::Point center;
    std::string label;
    int hits = 1; // Kaç karedir takip ediliyor (doğrulama için)
};

class CentroidTracker {
private:
    int nextObjectID = 0;
    int maxDistance = 150;      // Eşleşme için maksimum piksel mesafesi
    int maxDisappeared = 40;    // Nesne kaç kare görünmezse silinsin (~1-2 sn)
    std::map<int, int> disappeared; // ID -> kaç karedir kayıp

public:
    std::map<int, TrackedObject> objects; // ID -> {center, label}

    void update(const std::vector<cv::Rect>& rects, const std::vector<std::string>& labels) {
        // Tespit yoksa: herkesi silme, sadece kayıp sayacını artır
        if (rects.empty()) {
            for (auto it = disappeared.begin(); it != disappeared.end();) {
                if (++(it->second) > maxDisappeared) {
                    objects.erase(it->first);
                    it = disappeared.erase(it);
                } else ++it;
            }
            return;
        }

        std::vector<cv::Point> centroids;
        for (const auto& r : rects)
            centroids.emplace_back(r.x + r.width / 2, r.y + r.height / 2);

        // Mevcut nesnelerle tespitler arasındaki tüm aday eşleşmeleri topla
        struct Cand { double dist; int id; size_t det; };
        std::vector<Cand> cands;
        for (const auto& [id, obj] : objects) {
            for (size_t j = 0; j < centroids.size(); ++j) {
                if (obj.label != labels[j]) continue; // farklı sınıfları eşleştirme
                double d = cv::norm(centroids[j] - obj.center);
                if (d < maxDistance) cands.push_back({d, id, j});
            }
        }
        // En yakın mesafeden başlayarak eşle (her ID ve her tespit 1 kez)
        std::sort(cands.begin(), cands.end(),
                  [](const Cand& a, const Cand& b) { return a.dist < b.dist; });

        std::set<int> matchedIDs;
        std::vector<bool> matchedDet(centroids.size(), false);
        for (const auto& c : cands) {
            if (matchedIDs.count(c.id) || matchedDet[c.det]) continue;
            objects[c.id] = {centroids[c.det], labels[c.det], objects[c.id].hits + 1};
            disappeared[c.id] = 0;
            matchedIDs.insert(c.id);
            matchedDet[c.det] = true;
        }

        // Eşleşmeyen mevcut nesneler: kayıp sayacını artır, limiti aşanı sil
        for (auto it = objects.begin(); it != objects.end();) {
            int id = it->first;
            if (!matchedIDs.count(id) && ++disappeared[id] > maxDisappeared) {
                disappeared.erase(id);
                it = objects.erase(it);
            } else ++it;
        }

        // Eşleşmeyen tespitler: gerçekten yeni nesne
        for (size_t j = 0; j < centroids.size(); ++j) {
            if (!matchedDet[j]) {
                objects[nextObjectID] = {centroids[j], labels[j]};
                disappeared[nextObjectID] = 0;
                ++nextObjectID;
            }
        }
    }
};

#endif