# Smart Tracking (KameraTakipProjesi)

Webcam görüntüsü üzerinde YOLOv8 ile gerçek zamanlı nesne tespiti yapan ve tespit edilen nesneleri basit bir centroid (merkez nokta) tabanlı algoritma ile takip eden bir C++ uygulaması. Tespitler zaman damgasıyla birlikte yerel bir SQLite veritabanına loglanır.

## Özellikler

- OpenCV `VideoCapture` ile webcam üzerinden canlı görüntü alma
- YOLOv8m (ONNX formatında) ile nesne tespiti
- `CentroidTracker` ile tespit edilen nesnelerin kareler arasında takibi
- Tespitlerin SQLite veritabanına (`tespitler.db`) kaydedilmesi

## Gereksinimler

- CMake >= 3.20
- C++17 destekleyen bir derleyici
- [OpenCV](https://opencv.org/)
- [SQLite3](https://www.sqlite.org/)

## Model Dosyası

Bu proje `yolov8m.onnx` model dosyasını kullanır. Dosya boyutu (~99 MB) nedeniyle bu repoya dahil edilmemiştir. Kullanmadan önce:

1. Modeli [Ultralytics assets sayfasından](https://github.com/ultralytics/assets/releases) veya [Ultralytics resmi deposundan](https://github.com/ultralytics/ultralytics) indirin (`yolov8m.pt` indirip ONNX formatına export edebilir ya da doğrudan ONNX sürümünü bulabilirsiniz).
2. İndirdiğiniz `yolov8m.onnx` dosyasını proje kök dizinine (`main.cpp` ile aynı klasöre) yerleştirin.

## Derleme

```bash
cmake -B cmake-build-debug -S .
cmake --build cmake-build-debug
```

## Çalıştırma

```bash
./cmake-build-debug/KameraTakipProjesi
```

Program webcam'i açar, tespit edilen nesneleri takip eder ve sonuçları `tespitler.db` dosyasına kaydeder.

## Lisans

Bu proje [MIT Lisansı](LICENSE) ile lisanslanmıştır.
