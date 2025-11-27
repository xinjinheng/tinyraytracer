#include <tuple>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sstream>
#include <chrono>
#include <memory>
#include <cstring>
#include <omp.h>
#include <limits>
#include <filesystem>
#include <json/json.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>

// 错误日志系统
class ErrorLogger {
public:
    enum class LogLevel { INFO, WARNING, ERROR, CRITICAL };
    
    static ErrorLogger& getInstance() {
        static ErrorLogger instance;
        return instance;
    }
    
    void log(LogLevel level, const std::string& message, const std::string& file = "", int line = -1) {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        char timeStr[26];
        ctime_s(timeStr, sizeof(timeStr), &time);
        timeStr[strlen(timeStr) - 1] = '\0'; // 移除换行符
        
        std::string levelStr;
        switch(level) {
            case LogLevel::INFO: levelStr = "INFO";
            case LogLevel::WARNING: levelStr = "WARNING";
            case LogLevel::ERROR: levelStr = "ERROR";
            case LogLevel::CRITICAL: levelStr = "CRITICAL";
        }
        
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "[" << timeStr << "] [" << levelStr << "] ";
        if (!file.empty() && line != -1) {
            std::cout << "[" << file << ":" << line << "] ";
        }
        std::cout << message << std::endl;
        
        // 也可以写入文件
        if (logFile_.is_open()) {
            logFile_ << "[" << timeStr << "] [" << levelStr << "] ";
            if (!file.empty() && line != -1) {
                logFile_ << "[" << file << ":" << line << "] ";
            }
            logFile_ << message << std::endl;
        }
    }
    
    void setLogFile(const std::string& path) {
        std::lock_guard<std::mutex> lock(mutex_);
        logFile_.open(path, std::ios::app);
        if (!logFile_.is_open()) {
            log(LogLevel::WARNING, "Failed to open log file: " + path);
        }
    }
    
    ~ErrorLogger() {
        if (logFile_.is_open()) {
            logFile_.close();
        }
    }
    
private:
    ErrorLogger() = default;
    ErrorLogger(const ErrorLogger&) = delete;
    ErrorLogger& operator=(const ErrorLogger&) = delete;
    
    std::ofstream logFile_;
    std::mutex mutex_;
};

#define LOG_INFO(msg) ErrorLogger::getInstance().log(ErrorLogger::LogLevel::INFO, msg, __FILE__, __LINE__)
#define LOG_WARNING(msg) ErrorLogger::getInstance().log(ErrorLogger::LogLevel::WARNING, msg, __FILE__, __LINE__)
#define LOG_ERROR(msg) ErrorLogger::getInstance().log(ErrorLogger::LogLevel::ERROR, msg, __FILE__, __LINE__)
#define LOG_CRITICAL(msg) ErrorLogger::getInstance().log(ErrorLogger::LogLevel::CRITICAL, msg, __FILE__, __LINE__)

// 增强的向量类，带数值稳定性处理
struct vec3 {
    float x=0, y=0, z=0;
    
    vec3() = default;
    vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    
    float& operator[](const int i) {
        if (i < 0 || i > 2) {
            LOG_ERROR("Vector index out of bounds: " + std::to_string(i));
            throw std::out_of_range("Vector index out of bounds");
        }
        return i == 0 ? x : (i == 1 ? y : z);
    }
    
    const float& operator[](const int i) const {
        if (i < 0 || i > 2) {
            LOG_ERROR("Vector index out of bounds: " + std::to_string(i));
            throw std::out_of_range("Vector index out of bounds");
        }
        return i == 0 ? x : (i == 1 ? y : z);
    }
    
    vec3 operator*(const float v) const {
        if (std::isnan(v) || std::isinf(v)) {
            LOG_WARNING("Multiplying vector by invalid float value: " + std::to_string(v));
            return {0, 0, 0};
        }
        return {x*v, y*v, z*v};
    }
    
    float operator*(const vec3& v) const {
        float result = x*v.x + y*v.y + z*v.z;
        if (std::isnan(result) || std::isinf(result)) {
            LOG_WARNING("Dot product resulted in invalid value: " + std::to_string(result));
            return 0;
        }
        return result;
    }
    
    vec3 operator+(const vec3& v) const {
        vec3 result = {x+v.x, y+v.y, z+v.z};
        if (std::isnan(result.x) || std::isinf(result.x) ||
            std::isnan(result.y) || std::isinf(result.y) ||
            std::isnan(result.z) || std::isinf(result.z)) {
            LOG_WARNING("Vector addition resulted in invalid values");
            return {0, 0, 0};
        }
        return result;
    }
    
    vec3 operator-(const vec3& v) const {
        vec3 result = {x-v.x, y-v.y, z-v.z};
        if (std::isnan(result.x) || std::isinf(result.x) ||
            std::isnan(result.y) || std::isinf(result.y) ||
            std::isnan(result.z) || std::isinf(result.z)) {
            LOG_WARNING("Vector subtraction resulted in invalid values");
            return {0, 0, 0};
        }
        return result;
    }
    
    vec3 operator-() const {
        return {-x, -y, -z};
    }
    
    float norm() const {
        float result = std::sqrt(x*x + y*y + z*z);
        if (std::isnan(result) || std::isinf(result)) {
            LOG_WARNING("Vector norm resulted in invalid value: " + std::to_string(result));
            return 0;
        }
        return result;
    }
    
    vec3 normalized() const {
        float n = norm();
        if (n < 1e-8) {
            LOG_WARNING("Normalizing zero-length vector");
            return {0, 0, 0};
        }
        return (*this)*(1.f/n);
    }
};

vec3 cross(const vec3 v1, const vec3 v2) {
    vec3 result = { 
        v1.y*v2.z - v1.z*v2.y, 
        v1.z*v2.x - v1.x*v2.z, 
        v1.x*v2.y - v1.y*v2.x 
    };
    
    if (std::isnan(result.x) || std::isinf(result.x) ||
        std::isnan(result.y) || std::isinf(result.y) ||
        std::isnan(result.z) || std::isinf(result.z)) {
        LOG_WARNING("Cross product resulted in invalid values");
        return {0, 0, 0};
    }
    
    return result;
}

struct Material {
    float refractive_index = 1.0f;
    float albedo[4] = {2.0f, 0.0f, 0.0f, 0.0f};
    vec3 diffuse_color = {0.0f, 0.0f, 0.0f};
    float specular_exponent = 0.0f;
};

struct Sphere {
    vec3 center;
    float radius = 0.0f;
    Material material;
    
    // 边界盒
    vec3 min_bounds;
    vec3 max_bounds;
    
    void update_bounds() {
        min_bounds = center - vec3{radius, radius, radius};
        max_bounds = center + vec3{radius, radius, radius};
    }
};

struct Light {
    vec3 position;
    float intensity = 1.0f;
};

struct SceneConfig {
    int width = 1024;
    int height = 768;
    float fov = 1.05f; // 60 degrees in radians
    int max_recursion_depth = 4;
    int anti_aliasing_level = 1;
    std::vector<Sphere> spheres;
    std::vector<Light> lights;
};

// 配置管理类
class ConfigManager {
public:
    static SceneConfig loadConfig(const std::string& path) {
        SceneConfig config;
        
        if (path.empty()) {
            LOG_INFO("Using default scene configuration");
            return getDefaultConfig();
        }
        
        std::ifstream file(path);
        if (!file.is_open()) {
            LOG_WARNING("Failed to open config file: " + path + ", using default config");
            return getDefaultConfig();
        }
        
        try {
            Json::Value root;
            file >> root;
            
            // 解析图像参数
            if (root.isMember("width")) {
                config.width = root["width"].asInt();
                validateParameter("width", config.width, 1, 8192);
            }
            
            if (root.isMember("height")) {
                config.height = root["height"].asInt();
                validateParameter("height", config.height, 1, 8192);
            }
            
            if (root.isMember("fov")) {
                config.fov = root["fov"].asFloat();
                validateParameter("fov", config.fov, 0.1f, 3.14f);
            }
            
            if (root.isMember("max_recursion_depth")) {
                config.max_recursion_depth = root["max_recursion_depth"].asInt();
                validateParameter("max_recursion_depth", config.max_recursion_depth, 1, 10);
            }
            
            if (root.isMember("anti_aliasing_level")) {
                config.anti_aliasing_level = root["anti_aliasing_level"].asInt();
                validateParameter("anti_aliasing_level", config.anti_aliasing_level, 1, 8);
            }
            
            // 解析球体
            if (root.isMember("spheres")) {
                const Json::Value& spheres = root["spheres"];
                for (const auto& sphere : spheres) {
                    Sphere s;
                    
                    if (sphere.isMember("center")) {
                        const Json::Value& center = sphere["center"];
                        s.center = vec3(center[0].asFloat(), center[1].asFloat(), center[2].asFloat());
                    }
                    
                    if (sphere.isMember("radius")) {
                        s.radius = sphere["radius"].asFloat();
                        validateParameter("sphere radius", s.radius, 0.1f, 100.0f);
                    }
                    
                    if (sphere.isMember("material")) {
                        const Json::Value& material = sphere["material"];
                        if (material.isMember("refractive_index")) {
                            s.material.refractive_index = material["refractive_index"].asFloat();
                            validateParameter("refractive index", s.material.refractive_index, 0.1f, 3.0f);
                        }
                        
                        if (material.isMember("albedo")) {
                            const Json::Value& albedo = material["albedo"];
                            for (int i = 0; i < 4 && i < albedo.size(); i++) {
                                s.material.albedo[i] = albedo[i].asFloat();
                                validateParameter("albedo[" + std::to_string(i) + "]", s.material.albedo[i], 0.0f, 20.0f);
                            }
                        }
                        
                        if (material.isMember("diffuse_color")) {
                            const Json::Value& color = material["diffuse_color"];
                            s.material.diffuse_color = vec3(color[0].asFloat(), color[1].asFloat(), color[2].asFloat());
                            validateParameter("diffuse color r", s.material.diffuse_color.x, 0.0f, 1.0f);
                            validateParameter("diffuse color g", s.material.diffuse_color.y, 0.0f, 1.0f);
                            validateParameter("diffuse color b", s.material.diffuse_color.z, 0.0f, 1.0f);
                        }
                        
                        if (material.isMember("specular_exponent")) {
                            s.material.specular_exponent = material["specular_exponent"].asFloat();
                            validateParameter("specular exponent", s.material.specular_exponent, 0.0f, 2000.0f);
                        }
                    }
                    
                    s.update_bounds();
                    config.spheres.push_back(s);
                }
            }
            
            // 解析光源
            if (root.isMember("lights")) {
                const Json::Value& lights = root["lights"];
                for (const auto& light : lights) {
                    Light l;
                    
                    if (light.isMember("position")) {
                        const Json::Value& position = light["position"];
                        l.position = vec3(position[0].asFloat(), position[1].asFloat(), position[2].asFloat());
                    }
                    
                    if (light.isMember("intensity")) {
                        l.intensity = light["intensity"].asFloat();
                        validateParameter("light intensity", l.intensity, 0.1f, 10.0f);
                    }
                    
                    config.lights.push_back(l);
                }
            }
            
            // 如果没有加载到球体或光源，使用默认值
            if (config.spheres.empty()) {
                LOG_WARNING("No spheres found in config, using default spheres");
                config.spheres = getDefaultConfig().spheres;
            }
            
            if (config.lights.empty()) {
                LOG_WARNING("No lights found in config, using default lights");
                config.lights = getDefaultConfig().lights;
            }
            
            LOG_INFO("Successfully loaded scene configuration from: " + path);
            
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to parse config file: " + std::string(e.what()) + ", using default config");
            config = getDefaultConfig();
        }
        
        return config;
    }
    
private:
    template<typename T>
    static void validateParameter(const std::string& name, T& value, T min, T max) {
        if (value < min || value > max) {
            LOG_WARNING("Parameter " + name + " out of range (" + std::to_string(value) + "), clamping to [" + std::to_string(min) + ", " + std::to_string(max) + "]");
            value = std::clamp(value, min, max);
        }
    }
    
    static SceneConfig getDefaultConfig() {
        SceneConfig config;
        
        // 默认材质
        Material ivory = {1.0f, {0.9f, 0.5f, 0.1f, 0.0f}, {0.4f, 0.4f, 0.3f}, 50.0f};
        Material glass = {1.5f, {0.0f, 0.9f, 0.1f, 0.8f}, {0.6f, 0.7f, 0.8f}, 125.0f};
        Material red_rubber = {1.0f, {1.4f, 0.3f, 0.0f, 0.0f}, {0.3f, 0.1f, 0.1f}, 10.0f};
        Material mirror = {1.0f, {0.0f, 16.0f, 0.8f, 0.0f}, {1.0f, 1.0f, 1.0f}, 1425.0f};
        
        // 默认球体
        config.spheres = {
            {{-3.0f, 0.0f, -16.0f}, 2.0f, ivory, vec3{-5.0f, -2.0f, -18.0f}, vec3{-1.0f, 2.0f, -14.0f}},
            {{-1.0f, -1.5f, -12.0f}, 2.0f, glass, vec3{-3.0f, -3.5f, -14.0f}, vec3{1.0f, 0.5f, -10.0f}},
            {{1.5f, -0.5f, -18.0f}, 3.0f, red_rubber, vec3{-1.5f, -3.5f, -21.0f}, vec3{4.5f, 2.5f, -15.0f}},
            {{7.0f, 5.0f, -18.0f}, 4.0f, mirror, vec3{3.0f, 1.0f, -22.0f}, vec3{11.0f, 9.0f, -14.0f}}
        };
        
        // 默认光源
        config.lights = {
            {{-20.0f, 20.0f, 20.0f}, 1.0f},
            {{30.0f, 50.0f, -25.0f}, 1.0f},
            {{30.0f, 20.0f, 30.0f}, 1.0f}
        };
        
        return config;
    }
};

// 内存监控类
class MemoryMonitor {
public:
    static MemoryMonitor& getInstance() {
        static MemoryMonitor instance;
        return instance;
    }
    
    float getMemoryUsagePercentage() {
        struct sysinfo info;
        if (sysinfo(&info) != 0) {
            LOG_ERROR("Failed to get system memory info");
            return 0.0f;
        }
        
        unsigned long long totalMemory = info.totalram;
        unsigned long long freeMemory = info.freeram + info.bufferram + info.sharedram;
        unsigned long long usedMemory = totalMemory - freeMemory;
        
        return static_cast<float>(usedMemory) / static_cast<float>(totalMemory) * 100.0f;
    }
    
    bool isMemoryLow() {
        return getMemoryUsagePercentage() > 80.0f;
    }
    
    size_t getAvailableMemory() {
        struct sysinfo info;
        if (sysinfo(&info) != 0) {
            LOG_ERROR("Failed to get system memory info");
            return 0;
        }
        
        return info.freeram + info.bufferram + info.sharedram;
    }
    
private:
    MemoryMonitor() = default;
    MemoryMonitor(const MemoryMonitor&) = delete;
    MemoryMonitor& operator=(const MemoryMonitor&) = delete;
};

// 文件操作工具类
class FileUtils {
public:
    static bool isValidPath(const std::string& path) {
        try {
            std::filesystem::path fsPath(path);
            
            // 检查路径是否有效
            if (fsPath.empty() || !fsPath.is_absolute() && !fsPath.is_relative()) {
                return false;
            }
            
            // 检查父目录是否存在
            if (!fsPath.has_parent_path()) {
                return true; // 当前目录
            }
            
            return std::filesystem::exists(fsPath.parent_path());
            
        } catch (const std::exception& e) {
            LOG_ERROR("Invalid path: " + path + ", error: " + e.what());
            return false;
        }
    }
    
    static bool createDirectory(const std::string& path) {
        try {
            return std::filesystem::create_directories(path);
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to create directory: " + path + ", error: " + e.what());
            return false;
        }
    }
    
    static bool hasWritePermission(const std::string& path) {
        try {
            std::filesystem::path fsPath(path);
            
            // 如果文件存在，检查是否可写
            if (std::filesystem::exists(fsPath)) {
                return std::filesystem::is_regular_file(fsPath) && 
                       (std::filesystem::status(fsPath).permissions() & std::filesystem::perms::owner_write) != std::filesystem::perms::none;
            }
            
            // 如果文件不存在，检查父目录是否可写
            if (!fsPath.has_parent_path()) {
                return true; // 当前目录
            }
            
            return std::filesystem::exists(fsPath.parent_path()) &&
                   std::filesystem::is_directory(fsPath.parent_path()) &&
                   (std::filesystem::status(fsPath.parent_path()).permissions() & std::filesystem::perms::owner_write) != std::filesystem::perms::none;
                   
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to check write permission for: " + path + ", error: " + e.what());
            return false;
        }
    }
    
    static bool isDiskSpaceAvailable(const std::string& path, size_t requiredSize) {
        try {
            std::filesystem::path fsPath(path);
            std::filesystem::space_info space = std::filesystem::space(fsPath);
            
            return space.available >= requiredSize;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to check disk space for: " + path + ", error: " + e.what());
            return false;
        }
    }
};

// 渲染器类
class Renderer {
public:
    Renderer(const SceneConfig& config) : config_(config) {
        // 根据CPU核心数调整线程数
        int numCores = omp_get_num_procs();
        omp_set_num_threads(numCores);
        LOG_INFO("Using " + std::to_string(numCores) + " CPU cores for rendering");
        
        // 初始化帧缓冲区
        resizeFramebuffer(config.width, config.height);
    }
    
    bool resizeFramebuffer(int width, int height) {
        try {
            // 检查内存是否足够
            size_t requiredMemory = width * height * sizeof(vec3);
            if (MemoryMonitor::getInstance().getAvailableMemory() < requiredMemory * 2) { // 留一倍缓冲
                LOG_WARNING("Insufficient memory for framebuffer, reducing resolution");
                
                // 自动降低分辨率
                while (width > 128 && height > 128) {
                    width /= 2;
                    height /= 2;
                    requiredMemory = width * height * sizeof(vec3);
                    if (MemoryMonitor::getInstance().getAvailableMemory() >= requiredMemory * 2) {
                        break;
                    }
                }
                
                LOG_INFO("Reduced resolution to " + std::to_string(width) + "x" + std::to_string(height));
            }
            
            framebuffer_.resize(width * height);
            width_ = width;
            height_ = height;
            
            return true;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to resize framebuffer: " + std::string(e.what()));
            return false;
        }
    }
    
    bool saveProgress(const std::string& progressPath) {
        try {
            std::ofstream file(progressPath, std::ios::binary);
            if (!file.is_open()) {
                LOG_ERROR("Failed to open progress file: " + progressPath);
                return false;
            }
            
            // 写入分辨率
            file.write(reinterpret_cast<const char*>(&width_), sizeof(width_));
            file.write(reinterpret_cast<const char*>(&height_), sizeof(height_));
            
            // 写入帧缓冲区
            file.write(reinterpret_cast<const char*>(framebuffer_.data()), framebuffer_.size() * sizeof(vec3));
            
            file.close();
            LOG_INFO("Progress saved to: " + progressPath);
            return true;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to save progress: " + std::string(e.what()));
            return false;
        }
    }
    
    bool loadProgress(const std::string& progressPath) {
        try {
            std::ifstream file(progressPath, std::ios::binary);
            if (!file.is_open()) {
                LOG_ERROR("Failed to open progress file: " + progressPath);
                return false;
            }
            
            // 读取分辨率
            int width, height;
            file.read(reinterpret_cast<char*>(&width), sizeof(width));
            file.read(reinterpret_cast<char*>(&height), sizeof(height));
            
            // 调整帧缓冲区大小
            if (!resizeFramebuffer(width, height)) {
                LOG_ERROR("Failed to resize framebuffer for progress loading");
                return false;
            }
            
            // 读取帧缓冲区
            file.read(reinterpret_cast<char*>(framebuffer_.data()), framebuffer_.size() * sizeof(vec3));
            
            file.close();
            LOG_INFO("Progress loaded from: " + progressPath);
            return true;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to load progress: " + std::string(e.what()));
            return false;
        }
    }
    
    bool render() {
        try {
            LOG_INFO("Starting rendering process");
            auto startTime = std::chrono::high_resolution_clock::now();
            
            // 检查内存使用情况
            if (MemoryMonitor::getInstance().isMemoryLow()) {
                LOG_WARNING("High memory usage detected, enabling progressive rendering");
                return renderProgressive();
            }
            
            // 正常渲染
            #pragma omp parallel for schedule(dynamic, 10) // 动态任务分配，负载均衡
            for (int pix = 0; pix < width_ * height_; pix++) {
                try {
                    vec3 color(0, 0, 0);
                    int samples = config_.anti_aliasing_level * config_.anti_aliasing_level;
                    
                    // 抗锯齿采样
                    for (int dx = 0; dx < config_.anti_aliasing_level; dx++) {
                        for (int dy = 0; dy < config_.anti_aliasing_level; dy++) {
                            float u = (pix % width_ + (dx + 0.5f)/config_.anti_aliasing_level) - width_/2.0f;
                            float v = -(pix / width_ + (dy + 0.5f)/config_.anti_aliasing_level) + height_/2.0f;
                            float w = -height_/(2.0f * tan(config_.fov/2.0f));
                            
                            vec3 dir = vec3{u, v, w}.normalized();
                            color = color + castRay(vec3{0, 0, 0}, dir, 0);
                        }
                    }
                    
                    framebuffer_[pix] = color * (1.0f / samples);
                    
                    // 进度报告
                    #pragma omp critical
                    {
                        progress_++;
                        if (progress_ % (width_ * height_ / 10) == 0) {
                            float percent = static_cast<float>(progress_) / (width_ * height_) * 100.0f;
                            LOG_INFO("Rendering progress: " + std::to_string(static_cast<int>(percent)) + "%");
                        }
                    }
                    
                    // 每渲染1000个像素保存一次进度
                    if (pix % 1000 == 0) {
                        static int lastSavedPix = -1;
                        if (pix - lastSavedPix >= 1000) {
                            std::string progressPath = "./render_progress.progress";
                            saveProgress(progressPath);
                            lastSavedPix = pix;
                        }
                    }
                    
                } catch (const std::exception& e) {
                    LOG_ERROR("Error rendering pixel " + std::to_string(pix) + ": " + e.what());
                    framebuffer_[pix] = vec3{1.0f, 0.0f, 0.0f}; // 错误像素显示为红色
                }
            }
            
            auto endTime = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime).count();
            LOG_INFO("Rendering completed in " + std::to_string(duration) + " seconds");
            
            // 保存最终进度
            std::string progressPath = "./render_progress.progress";
            saveProgress(progressPath);
            
            return true;
            
        } catch (const std::exception& e) {
            LOG_CRITICAL("Critical error during rendering: " + std::string(e.what()));
            return false;
        }
    }
    
    bool renderProgressive() {
        try {
            LOG_INFO("Starting progressive rendering");
            auto startTime = std::chrono::high_resolution_clock::now();
            
            // 渐进式渲染：先渲染低分辨率，再逐步提高
            int currentWidth = width_ / 4;
            int currentHeight = height_ / 4;
            
            while (currentWidth <= width_ && currentHeight <= height_) {
                if (!resizeFramebuffer(currentWidth, currentHeight)) {
                    break;
                }
                
                LOG_INFO("Rendering at resolution: " + std::to_string(currentWidth) + "x" + std::to_string(currentHeight));
                
                #pragma omp parallel for schedule(dynamic, 10)
                for (int pix = 0; pix < currentWidth * currentHeight; pix++) {
                    try {
                        float u = (pix % currentWidth + 0.5f) - currentWidth/2.0f;
                        float v = -(pix / currentWidth + 0.5f) + currentHeight/2.0f;
                        float w = -currentHeight/(2.0f * tan(config_.fov/2.0f));
                        
                        vec3 dir = vec3{u, v, w}.normalized();
                        framebuffer_[pix] = castRay(vec3{0, 0, 0}, dir, 0);
                        
                        // 每渲染1000个像素保存一次进度
                        if (pix % 1000 == 0) {
                            static int lastSavedPix = -1;
                            if (pix - lastSavedPix >= 1000) {
                                std::string progressPath = "./render_progress.progress";
                                saveProgress(progressPath);
                                lastSavedPix = pix;
                            }
                        }
                        
                    } catch (const std::exception& e) {
                        LOG_ERROR("Error rendering pixel " + std::to_string(pix) + " in progressive mode: " + e.what());
                        framebuffer_[pix] = vec3{1.0f, 0.0f, 0.0f};
                    }
                }
                
                // 如果是最终分辨率，停止渐进
                if (currentWidth == width_ && currentHeight == height_) {
                    break;
                }
                
                // 检查内存是否允许提高分辨率
                if (MemoryMonitor::getInstance().isMemoryLow()) {
                    LOG_WARNING("Memory still low, stopping at current resolution");
                    break;
                }
                
                // 提高分辨率
                currentWidth = std::min(currentWidth * 2, width_);
                currentHeight = std::min(currentHeight * 2, height_);
            }
            
            auto endTime = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime).count();
            LOG_INFO("Progressive rendering completed in " + std::to_string(duration) + " seconds");
            
            // 保存最终进度
            std::string progressPath = "./render_progress.progress";
            saveProgress(progressPath);
            
            return true;
            
        } catch (const std::exception& e) {
            LOG_CRITICAL("Critical error during progressive rendering: " + std::string(e.what()));
            return false;
        }
    }
    
    bool saveImage(const std::string& path) {
        try {
            // 验证路径
            if (!FileUtils::isValidPath(path)) {
                LOG_ERROR("Invalid output path: " + path);
                return false;
            }
            
            // 检查父目录是否存在，如果不存在则创建
            std::filesystem::path fsPath(path);
            if (fsPath.has_parent_path() && !std::filesystem::exists(fsPath.parent_path())) {
                if (!FileUtils::createDirectory(fsPath.parent_path().string())) {
                    LOG_ERROR("Failed to create output directory: " + fsPath.parent_path().string());
                    return false;
                }
            }
            
            // 检查写权限
            if (!FileUtils::hasWritePermission(path)) {
                LOG_ERROR("No write permission for path: " + path);
                return false;
            }
            
            // 检查磁盘空间
            size_t requiredSize = width_ * height_ * 3 + 100; // 3 bytes per pixel + header
            if (!FileUtils::isDiskSpaceAvailable(path, requiredSize)) {
                LOG_ERROR("Insufficient disk space for output file: " + path);
                return false;
            }
            
            // 打开文件
            std::ofstream ofs(path, std::ios::binary);
            if (!ofs.is_open()) {
                LOG_ERROR("Failed to open output file: " + path);
                return false;
            }
            
            // 写入PPM头
            ofs << "P6\n" << width_ << " " << height_ << "\n255\n";
            if (!ofs.good()) {
                LOG_ERROR("Failed to write PPM header to file: " + path);
                return false;
            }
            
            // 写入像素数据
            for (const vec3& color : framebuffer_) {
                // 色调映射和伽马校正
                vec3 clampedColor = clampColor(color);
                vec3 gammaCorrected = gammaCorrect(clampedColor);
                
                // 转换为8位整数
                unsigned char r = static_cast<unsigned char>(gammaCorrected.x * 255.0f);
                unsigned char g = static_cast<unsigned char>(gammaCorrected.y * 255.0f);
                unsigned char b = static_cast<unsigned char>(gammaCorrected.z * 255.0f);
                
                // 写入文件
                ofs << r << g << b;
                if (!ofs.good()) {
                    LOG_ERROR("Failed to write pixel data to file: " + path);
                    return false;
                }
            }
            
            // 刷新并关闭文件
            ofs.flush();
            ofs.close();
            
            // 验证文件完整性
            if (!verifyImageFile(path)) {
                LOG_ERROR("Image file verification failed: " + path);
                return false;
            }
            
            LOG_INFO("Successfully saved image to: " + path);
            return true;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error saving image: " + std::string(e.what()));
            return false;
        }
    }
    
private:
    vec3 castRay(const vec3& orig, const vec3& dir, int depth) {
        // 递归深度限制
        if (depth > config_.max_recursion_depth) {
            return vec3{0.2f, 0.7f, 0.8f}; // 背景色
        }
        
        try {
            auto [hit, point, N, material] = sceneIntersect(orig, dir);
            
            if (!hit) {
                return vec3{0.2f, 0.7f, 0.8f}; // 背景色
            }
            
            vec3 reflect_dir = reflect(dir, N).normalized();
            vec3 refract_dir = refract(dir, N, material.refractive_index).normalized();
            
            // 反射和折射光线（带重试机制）
            vec3 reflect_color(0, 0, 0);
            vec3 refract_color(0, 0, 0);
            
            for (int retry = 0; retry < 3; retry++) {
                try {
                    reflect_color = castRay(point + N * 1e-3f, reflect_dir, depth + 1);
                    break;
                } catch (const std::exception& e) {
                    LOG_WARNING("Reflection ray failed, retry " + std::to_string(retry + 1) + ": " + e.what());
                    if (retry == 2) {
                        reflect_color = vec3{0, 0, 0};
                    }
                }
            }
            
            for (int retry = 0; retry < 3; retry++) {
                try {
                    refract_color = castRay(point - N * 1e-3f, refract_dir, depth + 1);
                    break;
                } catch (const std::exception& e) {
                    LOG_WARNING("Refraction ray failed, retry " + std::to_string(retry + 1) + ": " + e.what());
                    if (retry == 2) {
                        refract_color = vec3{0, 0, 0};
                    }
                }
            }
            
            float diffuse_light_intensity = 0.0f;
            float specular_light_intensity = 0.0f;
            
            for (const Light& light : config_.lights) {
                vec3 light_dir = (light.position - point).normalized();
                
                // 阴影检查
                auto [shadow_hit, shadow_pt, shadow_N, shadow_mat] = sceneIntersect(point + N * 1e-3f, light_dir);
                
                if (!shadow_hit || (shadow_pt - point).norm() > (light.position - point).norm()) {
                    diffuse_light_intensity += std::max(0.0f, light_dir * N) * light.intensity;
                    
                    vec3 reflect_light_dir = reflect(-light_dir, N).normalized();
                    specular_light_intensity += std::pow(
                        std::max(0.0f, -reflect_light_dir * dir), 
                        material.specular_exponent
                    ) * light.intensity;
                }
            }
            
            vec3 result = 
                material.diffuse_color * diffuse_light_intensity * material.albedo[0] +
                vec3{1.0f, 1.0f, 1.0f} * specular_light_intensity * material.albedo[1] +
                reflect_color * material.albedo[2] +
                refract_color * material.albedo[3];
            
            return clampColor(result);
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error in ray casting (depth " + std::to_string(depth) + "): " + e.what());
            return vec3{0.5f, 0.5f, 0.5f}; // 错误时返回灰色
        }
    }
    
    std::tuple<bool, vec3, vec3, Material> sceneIntersect(const vec3& orig, const vec3& dir) {
        vec3 pt, N;
        Material material;
        float nearest_dist = std::numeric_limits<float>::max();
        
        try {
            // 检查与棋盘平面的交点
            if (std::abs(dir.y) > 1e-3f) {
                float d = -(orig.y + 4.0f) / dir.y; // 棋盘平面 y = -4
                vec3 p = orig + dir * d;
                
                if (d > 1e-3f && d < nearest_dist && 
                    std::abs(p.x) < 10.0f && p.z < -10.0f && p.z > -30.0f) {
                    nearest_dist = d;
                    pt = p;
                    N = vec3{0, 1, 0};
                    material.diffuse_color = ((int)(0.5f * pt.x + 1000.0f) + (int)(0.5f * pt.z)) & 1 ? 
                        vec3{0.3f, 0.3f, 0.3f} : vec3{0.3f, 0.2f, 0.1f};
                    material.albedo[0] = 0.9f;
                    material.albedo[1] = 0.1f;
                    material.albedo[2] = 0.0f;
                    material.albedo[3] = 0.0f;
                }
            }
            
            // 检查与球体的交点
            for (const Sphere& s : config_.spheres) {
                // 边界盒检查，减少无效计算
                if (!rayAABBIntersect(orig, dir, s.min_bounds, s.max_bounds)) {
                    continue;
                }
                
                auto [intersection, d] = raySphereIntersect(orig, dir, s);
                
                if (intersection && d > 1e-3f && d < nearest_dist) {
                    nearest_dist = d;
                    pt = orig + dir * nearest_dist;
                    N = (pt - s.center).normalized();
                    material = s.material;
                }
            }
            
            return {nearest_dist < 1000.0f, pt, N, material};
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error in scene intersection: " + std::to_string(e.what()));
            return {false, vec3{0, 0, 0}, vec3{0, 0, 0}, Material{}};
        }
    }
    
    std::tuple<bool, float> raySphereIntersect(const vec3& orig, const vec3& dir, const Sphere& s) {
        try {
            vec3 L = s.center - orig;
            float tca = L * dir;
            float d2 = L * L - tca * tca;
            
            if (d2 > s.radius * s.radius) {
                return {false, 0.0f};
            }
            
            float thc = std::sqrt(s.radius * s.radius - d2);
            float t0 = tca - thc;
            float t1 = tca + thc;
            
            if (t0 > 1e-3f) {
                return {true, t0};
            }
            
            if (t1 > 1e-3f) {
                return {true, t1};
            }
            
            return {false, 0.0f};
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error in sphere intersection: " + std::string(e.what()));
            return {false, 0.0f};
        }
    }
    
    bool rayAABBIntersect(const vec3& orig, const vec3& dir, const vec3& min_bounds, const vec3& max_bounds) {
        try {
            float tmin = (min_bounds.x - orig.x) / dir.x;
            float tmax = (max_bounds.x - orig.x) / dir.x;
            
            if (tmin > tmax) {
                std::swap(tmin, tmax);
            }
            
            float tymin = (min_bounds.y - orig.y) / dir.y;
            float tymax = (max_bounds.y - orig.y) / dir.y;
            
            if (tymin > tymax) {
                std::swap(tymin, tymax);
            }
            
            if ((tmin > tymax) || (tymin > tmax)) {
                return false;
            }
            
            if (tymin > tmin) {
                tmin = tymin;
            }
            
            if (tymax < tmax) {
                tmax = tymax;
            }
            
            float tzmin = (min_bounds.z - orig.z) / dir.z;
            float tzmax = (max_bounds.z - orig.z) / dir.z;
            
            if (tzmin > tzmax) {
                std::swap(tzmin, tzmax);
            }
            
            if ((tmin > tzmax) || (tzmin > tmax)) {
                return false;
            }
            
            return true;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error in AABB intersection: " + std::string(e.what()));
            return false;
        }
    }
    
    vec3 reflect(const vec3& I, const vec3& N) {
        try {
            vec3 result = I - N * 2.0f * (I * N);
            return result.normalized();
        } catch (const std::exception& e) {
            LOG_ERROR("Error in reflection calculation: " + std::string(e.what()));
            return vec3{0, 0, 0};
        }
    }
    
    vec3 refract(const vec3& I, const vec3& N, const float eta_t, const float eta_i = 1.0f) {
        try {
            float cosi = -std::max(-1.0f, std::min(1.0f, I * N));
            
            if (cosi < 0.0f) {
                return refract(I, -N, eta_i, eta_t); // 从物体内部射出
            }
            
            float eta = eta_i / eta_t;
            float k = 1.0f - eta * eta * (1.0f - cosi * cosi);
            
            if (k < 0.0f) {
                return vec3{0, 0, 0}; // 全反射
            }
            
            vec3 result = I * eta + N * (eta * cosi - std::sqrt(k));
            return result.normalized();
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error in refraction calculation: " + std::string(e.what()));
            return vec3{0, 0, 0};
        }
    }
    
    vec3 clampColor(const vec3& color) {
        return vec3{
            std::max(0.0f, std::min(1.0f, color.x)),
            std::max(0.0f, std::min(1.0f, color.y)),
            std::max(0.0f, std::min(1.0f, color.z))
        };
    }
    
    vec3 gammaCorrect(const vec3& color) {
        const float gamma = 2.2f;
        return vec3{
            std::pow(color.x, 1.0f / gamma),
            std::pow(color.y, 1.0f / gamma),
            std::pow(color.z, 1.0f / gamma)
        };
    }
    
    bool verifyImageFile(const std::string& path) {
        try {
            std::ifstream ifs(path, std::ios::binary);
            if (!ifs.is_open()) {
                return false;
            }
            
            // 检查文件大小
            ifs.seekg(0, std::ios::end);
            size_t fileSize = ifs.tellg();
            ifs.seekg(0, std::ios::beg);
            
            size_t expectedSize = width_ * height_ * 3 + 100; // 估算的最小大小
            if (fileSize < expectedSize) {
                return false;
            }
            
            // 检查PPM头
            std::string magic;
            ifs >> magic;
            if (magic != "P6") {
                return false;
            }
            
            int width, height, maxVal;
            ifs >> width >> height >> maxVal;
            if (width != width_ || height != height_ || maxVal != 255) {
                return false;
            }
            
            // 检查是否有足够的像素数据
            ifs.seekg(0, std::ios::end);
            size_t pixelDataSize = fileSize - ifs.tellg();
            if (pixelDataSize < width_ * height_ * 3) {
                return false;
            }
            
            return true;
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error verifying image file: " + std::string(e.what()));
            return false;
        }
    }
    
    SceneConfig config_;
    std::vector<vec3> framebuffer_;
    int width_ = 0;
    int height_ = 0;
    int progress_ = 0;
};

// 命令行参数解析
struct CommandLineArgs {
    std::string outputPath = "./out.ppm";
    std::string configPath;
    int width = -1;
    int height = -1;
    float fov = -1.0f;
    int antiAliasing = -1;
    std::string logPath;
    bool resume = false;
    bool progressive = false;
};

CommandLineArgs parseCommandLine(int argc, char* argv[]) {
    CommandLineArgs args;
    
    for (int i = 1; i < argc; i++) {
        std::string arg(argv[i]);
        
        if (arg == "--output" || arg == "-o") {
            if (i + 1 < argc) {
                args.outputPath = argv[++i];
            } else {
                LOG_WARNING("Missing output path argument");
            }
        } else if (arg == "--config" || arg == "-c") {
            if (i + 1 < argc) {
                args.configPath = argv[++i];
            } else {
                LOG_WARNING("Missing config path argument");
            }
        } else if (arg == "--width" || arg == "-w") {
            if (i + 1 < argc) {
                try {
                    args.width = std::stoi(argv[++i]);
                } catch (...) {
                    LOG_WARNING("Invalid width argument: " + std::string(argv[i]));
                }
            } else {
                LOG_WARNING("Missing width value");
            }
        } else if (arg == "--height" || arg == "-h") {
            if (i + 1 < argc) {
                try {
                    args.height = std::stoi(argv[++i]);
                } catch (...) {
                    LOG_WARNING("Invalid height argument: " + std::string(argv[i]));
                }
            } else {
                LOG_WARNING("Missing height value");
            }
        } else if (arg == "--fov" || arg == "-f") {
            if (i + 1 < argc) {
                try {
                    args.fov = std::stof(argv[++i]);
                } catch (...) {
                    LOG_WARNING("Invalid FOV argument: " + std::string(argv[i]));
                }
            } else {
                LOG_WARNING("Missing FOV value");
            }
        } else if (arg == "--anti-aliasing" || arg == "-a") {
            if (i + 1 < argc) {
                try {
                    args.antiAliasing = std::stoi(argv[++i]);
                } catch (...) {
                    LOG_WARNING("Invalid anti-aliasing argument: " + std::string(argv[i]));
                }
            } else {
                LOG_WARNING("Missing anti-aliasing value");
            }
        } else if (arg == "--log" || arg == "-l") {
            if (i + 1 < argc) {
                args.logPath = argv[++i];
            } else {
                LOG_WARNING("Missing log path argument");
            }
        } else if (arg == "--resume" || arg == "-r") {
            args.resume = true;
        } else if (arg == "--progressive" || arg == "-p") {
            args.progressive = true;
        } else {
            LOG_WARNING("Unknown command line argument: " + arg);
        }
    }
    
    return args;
}

int main(int argc, char* argv[]) {
    try {
        // 解析命令行参数
        CommandLineArgs args = parseCommandLine(argc, argv);
        
        // 配置日志
        if (!args.logPath.empty()) {
            ErrorLogger::getInstance().setLogFile(args.logPath);
        }
        
        LOG_INFO("Starting TinyRayTracer with enhanced stability");
        
        // 加载场景配置
        SceneConfig config = ConfigManager::loadConfig(args.configPath);
        
        // 应用命令行参数覆盖配置
        if (args.width > 0) {
            config.width = args.width;
        }
        if (args.height > 0) {
            config.height = args.height;
        }
        if (args.fov > 0.0f) {
            config.fov = args.fov;
        }
        if (args.antiAliasing > 0) {
            config.anti_aliasing_level = args.antiAliasing;
        }
        
        // 验证最终配置
        if (config.width <= 0 || config.height <= 0) {
            LOG_CRITICAL("Invalid image dimensions: " + std::to_string(config.width) + "x" + std::to_string(config.height));
            return 1;
        }
        
        // 创建渲染器
        Renderer renderer(config);
        
        // 处理断点恢复
        if (args.resume) {
            std::string progressPath = args.outputPath + ".progress";
            if (!renderer.loadProgress(progressPath)) {
                LOG_WARNING("Failed to load progress, starting fresh");
            }
        }
        
        // 执行渲染
        bool renderSuccess;
        if (args.progressive) {
            renderSuccess = renderer.renderProgressive();
        } else {
            renderSuccess = renderer.render();
        }
        
        if (!renderSuccess) {
            LOG_CRITICAL("Rendering failed");
            return 1;
        }
        
        // 保存图像
        if (!renderer.saveImage(args.outputPath)) {
            LOG_CRITICAL("Failed to save image");
            return 1;
        }
        
        LOG_INFO("Rendering process completed successfully");
        return 0;
        
    } catch (const std::exception& e) {
        LOG_CRITICAL("Unhandled exception in main: " + std::string(e.what()));
        return 1;
    } catch (...) {
        LOG_CRITICAL("Unhandled unknown exception in main");
        return 1;
    }
}
