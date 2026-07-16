cmake_minimum_required(VERSION 3.20)
project(KameraTakipProjesi)

set(CMAKE_CXX_STANDARD 17)

# OpenCV ve SQLite'ı bul (Daha önce yaptığımız ayarlar)
find_package(OpenCV REQUIRED)
find_package(SQLite3 REQUIRED)

# Dosyaları belirt (CentroidTracker.hpp'yi ekledik)
add_executable(KameraTakipProjesi main.cpp CentroidTracker.hpp)

target_link_libraries(KameraTakipProjesi
        ${OpenCV_LIBS}
        sqlite3
)