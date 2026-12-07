cmake_minimum_required(VERSION 3.16)
project(JogoSerpenteFacial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# OpenCV 5 do MSYS2 UCRT64 (sem CascadeClassifier).
find_package(OpenCV 5 REQUIRED COMPONENTS core imgproc imgcodecs objdetect dnn highgui videoio)

set(MODELO "${CMAKE_SOURCE_DIR}/assets/modelos/face_detection_yunet_2026may.onnx")
# O arquivo e pequeno (~224 KB). A primeira configuracao requer internet.
set(LINKS_MODELO
    "https://github.com/opencv/opencv_zoo/raw/refs/heads/main/models/face_detection_yunet/face_detection_yunet_2026may.onnx"
    "https://huggingface.co/opencv/opencv_zoo/resolve/main/models/face_detection_yunet/face_detection_yunet_2026may.onnx"
)
set(MODELO_OK FALSE)
if(EXISTS "${MODELO}")
    file(SIZE "${MODELO}" TAMANHO_MODELO)
    if(TAMANHO_MODELO GREATER 50000)
        set(MODELO_OK TRUE)
    endif()
endif()
if(NOT MODELO_OK)
    message(STATUS "Baixando modelo facial YuNet (~224 KB) ...")
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/assets/modelos")
    foreach(LINK IN LISTS LINKS_MODELO)
        file(DOWNLOAD "${LINK}" "${MODELO}" STATUS ESTADO_DOWNLOAD
             TIMEOUT 45 INACTIVITY_TIMEOUT 18 TLS_VERIFY ON)
        list(GET ESTADO_DOWNLOAD 0 CODIGO_DOWNLOAD)
        if(CODIGO_DOWNLOAD EQUAL 0 AND EXISTS "${MODELO}")
            file(SIZE "${MODELO}" TAMANHO_MODELO)
            if(TAMANHO_MODELO GREATER 50000)
                set(MODELO_OK TRUE)
                break()
            endif()
        endif()
    endforeach()
endif()
if(NOT MODELO_OK)
    file(REMOVE "${MODELO}")
    message(FATAL_ERROR
        "Nao consegui baixar o modelo facial. Abra este link no navegador:\n"
        "https://github.com/opencv/opencv_zoo/blob/main/models/face_detection_yunet/face_detection_yunet_2026may.onnx\n"
        "Use Download raw file e salve em assets/modelos/face_detection_yunet_2026may.onnx. "
        "Depois execute cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release novamente.")
endif()

add_executable(JogoSerpenteFacial
    src/main.cpp
    src/Jogo.cpp
    src/DetectorFace.cpp
    src/Comida.cpp
    src/Recorde.cpp
)
target_include_directories(JogoSerpenteFacial PRIVATE ${OpenCV_INCLUDE_DIRS} src)
target_link_libraries(JogoSerpenteFacial PRIVATE ${OpenCV_LIBS})
if(WIN32)
    target_link_libraries(JogoSerpenteFacial PRIVATE winmm)
endif()

add_custom_command(TARGET JogoSerpenteFacial POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:JogoSerpenteFacial>/assets"
    COMMENT "Copiando frutas, sons e modelo facial"
)
