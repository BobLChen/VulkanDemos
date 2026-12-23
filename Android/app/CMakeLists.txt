cmake_minimum_required(VERSION 3.22)
project(VulkanDemosAndroid LANGUAGES C CXX)

get_filename_component(ROOT "../.." ABSOLUTE)
set(ENGINE "${ROOT}/Engine/Monkey")
set(EXAMPLES "${ROOT}/examples")
set(GLUE "${ANDROID_NDK}/sources/android/native_app_glue")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_compile_definitions(PLATFORM_ANDROID=1 NOMINMAX=1)
add_compile_definitions("$<$<CONFIG:Debug>:MONKEY_DEBUG=1>" "$<$<NOT:$<CONFIG:Debug>>:MONKEY_DEBUG=0>")
include_directories(
    "${ENGINE}" "${GLUE}"
    "${ROOT}/external/imgui" "${ROOT}/external/SPIRV-Cross"
    "${CMAKE_CURRENT_BINARY_DIR}/assimp/include" "${ROOT}/external/assimp/include"
)

add_subdirectory("${ROOT}/external/imgui" imgui EXCLUDE_FROM_ALL)
add_subdirectory("${ROOT}/external/SPIRV-Cross" spirv-cross EXCLUDE_FROM_ALL)
add_subdirectory("${ROOT}/external/assimp" assimp EXCLUDE_FROM_ALL)
add_subdirectory("${ROOT}/Engine" engine EXCLUDE_FROM_ALL)
add_library(native_app_glue STATIC "${GLUE}/android_native_app_glue.c")

target_sources(Monkey PRIVATE "${ENGINE}/Vulkan/Android/AndroidPresentation.cpp")
add_library(vulkan_demos SHARED
    "${ENGINE}/Launch/LaunchAndroid.cpp"
    "${EXAMPLES}/common/RayTracingScene.cpp"
    "${EXAMPLES}/common/modern/Lab.cpp"
    "${EXAMPLES}/common/modern/Resources.cpp"
    src/main/cpp/DeviceCaps.cpp
    src/main/cpp/RayQueryDemo.cpp
    src/main/cpp/RayScene.cpp
)
set_target_properties(vulkan_demos PROPERTIES DEBUG_POSTFIX "")
target_include_directories(vulkan_demos PRIVATE src/main/cpp "${EXAMPLES}/common" "${CMAKE_CURRENT_BINARY_DIR}")
target_link_options(vulkan_demos PRIVATE "-Wl,-u,ANativeActivity_onCreate")
target_link_libraries(vulkan_demos PRIVATE
    Monkey imgui assimp spirv-cross-glsl spirv-cross-core native_app_glue
    android vulkan log dl z
)

# Each desktop example owns a factory. Give its symbols a private name in this single APK.
set(catalog "${CMAKE_CURRENT_SOURCE_DIR}/src/main/assets/samples.tsv")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${catalog}")
file(STRINGS "${catalog}" samples ENCODING UTF-8)
set(registry "")
set(modern_registry "")
foreach(row IN LISTS samples)
    string(REGEX MATCH "^[0-9]+_[a-zA-Z0-9_]+" name "${row}")
    string(REGEX MATCH "^[0-9]+" id "${name}")
    set(dir "${EXAMPLES}/${name}")
    if(NOT IS_DIRECTORY "${dir}" OR NOT id OR DEFINED registered_${id})
        message(FATAL_ERROR "Invalid or duplicate sample in samples.tsv: ${row}")
    endif()
    set(registered_${id} TRUE)
    string(APPEND registry "DEMO(${id}, ${name})\n")
    if(id GREATER_EQUAL 73)
        string(APPEND modern_registry "DEMO(${id}, ${name})\n")
    endif()
    if(id GREATER_EQUAL 62 AND id LESS_EQUAL 68)
        # These factories share an Android ray-query backend instead of the desktop NV pipeline.
        continue()
    endif()
    file(GLOB sources CONFIGURE_DEPENDS "${dir}/*.cpp")
    set_source_files_properties(${sources} PROPERTIES COMPILE_DEFINITIONS
        "CreateAppMode=CreateDemo${id};TriangleModule=TriangleModule${id};SkinInTextureDemo=SkinInTextureDemo${id};ModelViewProjectionBlock=ModelViewProjectionBlock${id}")
    target_sources(vulkan_demos PRIVATE ${sources})
endforeach()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/DemoRegistry.inc" CONTENT "${registry}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ModernRegistry.inc" CONTENT "${modern_registry}")
