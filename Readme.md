# TinyRayTracer - 增强版光线追踪器

This repository is an enhanced version of the original tinyraytracer, featuring improved runtime stability, error handling, and additional functionality. It is distributed under the [DO WHAT THE FUCK YOU WANT TO PUBLIC LICENSE](https://en.wikipedia.org/wiki/WTFPL).

**Original project by [ssloy](https://github.com/ssloy/tinyraytracer). Check [the original wiki](https://github.com/ssloy/tinyraytracer/wiki) for the basic raytracing concepts.**

## 功能特性

### 核心渲染功能
- 支持球体、平面等基本几何体的渲染
- 实现反射、折射、漫反射等光照效果
- 支持抗锯齿（AA）技术
- 实现边界盒优化，提高渲染性能
- 支持并行计算，利用多核CPU加速渲染

### 稳定性增强
- **完善的文件操作异常处理**：对输出图像文件的创建、写入过程增加完整的异常捕获机制
- **增强的内存管理**：为动态内存分配添加边界检查与溢出防护
- **数值稳定性处理**：对向量运算增加数值稳定性处理，避免因除零、数值溢出导致的程序崩溃
- **并行计算安全**：修复OpenMP并行渲染可能导致的资源竞争问题
- **运行时监控**：实现渲染进度监控、异常捕获与自动恢复机制
- **输入验证**：对所有输入参数进行严格的合法性校验

### 配置管理
- 支持JSON格式的场景配置文件
- 支持通过命令行参数配置渲染参数
- 动态调整并行线程数量
- 低内存环境适配策略

## 增强功能演示

The enhanced raytracer provides improved stability and additional features while maintaining the original simplicity. Key improvements include:
- Error handling and recovery mechanisms
- Runtime monitoring and progress tracking
- Configuration file support
- Memory management optimizations
- Cross-platform compatibility

## 安装与构建

### 依赖项
- CMake 2.8或更高版本
- C++17编译器
- OpenMP（可选，用于并行渲染）
- jsoncpp（用于JSON配置文件解析）

### 构建步骤

1. 克隆项目到本地：
```bash
git clone <repository-url>
cd tinyraytracer
```

2. 创建构建目录：
```bash
mkdir build
cd build
```

3. 生成构建文件：
```bash
cmake ..
```

4. 编译项目：
```bash
make
```

## 使用方法

### 基本用法

```bash
./tinyraytracer [options]
```

### 命令行参数

| 参数 | 描述 | 示例 |
|------|------|------|
| `-c, --config <path>` | 指定场景配置文件路径 | `-c scene.json` |
| `-o, --output <path>` | 指定输出图像文件路径 | `-o output.ppm` |
| `-w, --width <int>` | 设置输出图像宽度 | `-w 1920` |
| `-h, --height <int>` | 设置输出图像高度 | `-h 1080` |
| `-f, --fov <float>` | 设置相机视场角（度） | `-f 75.0` |
| `-a, --antialias <int>` | 设置抗锯齿采样数（0表示禁用） | `-a 4` |
| `-d, --depth <int>` | 设置最大递归深度 | `-d 8` |
| `-t, --threads <int>` | 设置并行线程数（0表示自动检测） | `-t 8` |
| `-p, --progressive` | 启用渐进式渲染 | `-p` |
| `-r, --resume` | 从断点恢复渲染 | `-r` |
| `-v, --verbose` | 启用详细日志输出 | `-v` |
| `-h, --help` | 显示帮助信息 | `-h` |

### 配置文件格式

配置文件使用JSON格式，包含以下主要部分：

```json
{
  "resolution": {
    "width": 800,
    "height": 600
  },
  "camera": {
    "fov": 60.0
  },
  "antialiasing": {
    "enabled": true,
    "samples": 4
  },
  "max_recursion_depth": 5,
  "output_path": "out.ppm",
  "spheres": [
    {
      "center": [0, -1, 3],
      "radius": 1.0,
      "material": {
        "type": "ivory",
        "albedo": [0.6, 0.3, 0.1, 0.0],
        "diffuse_color": [0.4, 0.4, 0.3],
        "specular_exponent": 50.0,
        "refractive_index": 1.0
      }
    }
  ],
  "lights": [
    {
      "position": [0, 2, 1],
      "intensity": [0.8, 0.8, 0.8]
    }
  ]
}
```

## 运行时监控

程序提供详细的运行时监控信息，包括：
- 渲染进度百分比
- 预计剩余时间
- 内存使用情况
- 线程状态
- 错误日志

## 错误处理与恢复

### 异常处理
- 文件操作异常（磁盘空间不足、权限不足、路径不存在等）
- 内存分配异常
- 数值计算异常（除零、溢出等）
- 配置文件解析错误

### 错误恢复
- 支持从断点恢复渲染
- 单个像素渲染出错时不影响整体进程
- 内存不足时自动降低渲染分辨率
- 异常发生时保存当前进度

## 性能优化

- **边界盒优化**：减少无效的相交检测
- **并行计算**：利用多核CPU加速渲染
- **负载均衡**：优化任务分配，避免线程空闲
- **渐进式渲染**：在内存不足时自动启用
- **内存监控**：实时监控内存使用情况

## 系统兼容性

- 支持Windows、Linux、macOS等操作系统
- 自动适配不同的文件路径格式
- 根据系统CPU核心数动态调整并行线程数量
- 低内存环境自动适配

## 日志系统

程序生成详细的日志文件（`render.log`），包含：
- 时间戳
- 日志级别（INFO、WARNING、ERROR）
- 错误位置
- 上下文数据
- 堆栈跟踪（异常时）

## 许可证

MIT License

## 贡献

欢迎提交Issue和Pull Request来改进这个项目。


