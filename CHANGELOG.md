# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [2.0.0] - 2023-10-05

### Added
- 完善的文件操作异常处理机制
- 增强的内存管理与异常防护
- 并行计算安全机制修复
- 运行时监控与错误恢复功能
- 输入验证与配置管理系统
- 系统兼容性与资源适配
- 渲染过程稳定性增强
- JSON格式场景配置文件支持
- 命令行参数配置功能
- 渐进式渲染策略
- 抗锯齿技术
- 边界盒优化
- 详细的错误日志系统
- 断点恢复渲染功能
- 内存使用监控
- 跨平台文件路径处理
- 动态线程数量调整
- 低内存环境适配

### Changed
- 重写了主程序结构，采用模块化设计
- 改进了向量运算的数值稳定性
- 优化了并行计算的负载均衡
- 增强了光线追踪递归过程的稳定性
- 改进了反射/折射计算的数值精度
- 更新了CMake构建配置
- 扩展了README.md文档
- 更新了.gitignore文件

### Fixed
- OpenMP并行渲染资源竞争问题
- 内存访问越界问题
- 数值计算溢出问题
- 文件写入数据完整性问题
- 配置参数无效值问题
- 跨平台兼容性问题

## [1.0.0] - 2023-01-01

### Added
- 基本的光线追踪功能
- 球体渲染支持
- 反射、折射、漫反射效果
- OpenMP并行渲染
- PPM图像输出
- 简单的场景配置

[2.0.0]: https://github.com/your-username/tinyraytracer/compare/v1.0.0...v2.0.0
[1.0.0]: https://github.com/your-username/tinyraytracer/releases/tag/v1.0.0