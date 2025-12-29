# YOLOv8手语识别FPGA实现

基于YOLOv8的实时手语识别系统，采用纯C语言在FPGA嵌入式硬件上实现。

## 项目概述

本项目实现了一个完整的手语识别系统，能够识别32个手语类别（a-z字母及ch、ng、sh、zh、you、me），输入320x320像素图像，输出对应的整数类别标识（0-31）。

### 主要特性

- **纯C实现**: 无需外部深度学习框架依赖
- **FPGA优化**: 针对FPGA硬件特点进行优化
- **实时推理**: 推理延迟小于100毫秒
- **低功耗**: 功耗控制在5W以下
- **模块化设计**: 便于维护和扩展

### 技术架构

- **图像预处理**: 尺寸调整、归一化、格式转换
- **YOLOv8推理引擎**: 卷积、批归一化、C2f模块、SPPF模块
- **分类头**: 全局平均池化 + 全连接层
- **后处理**: Softmax + Argmax + 类别映射
- **内存管理**: 双缓冲机制，内存重用优化

## 快速开始

### 环境要求

- **硬件**: Xilinx Zynq-7000系列FPGA或更高
- **软件**: Vivado 2020.1+, Vitis, ARM GCC工具链
- **内存**: 最少512MB DDR3
- **存储**: 最少256MB用于程序和数据

### 编译构建

```bash
# 克隆项目
git clone <repository-url>
cd yolo_sign_recognition

# 标准编译（仿真环境）
make

# FPGA平台编译
make fpga

# 调试版本
make debug

# 发布版本
make release
```

### 运行测试

```bash
# 运行完整测试套件
make test

# 运行性能基准测试
./yolo_sign_recognition

# 内存检查（需要Valgrind）
make memcheck
```

## 文件结构

```
yolo_sign_recognition/
├── yolo_engine.h              # 主要接口定义
├── yolo_engine.c              # 推理引擎实现
├── yolo_inference.c           # YOLO网络推理核心
├── image_preprocessing.c      # 图像预处理模块
├── postprocessing.c          # 后处理和结果输出
├── memory_management.c       # 内存管理模块
├── utils.c                   # 工具函数
├── nn_layers.c              # 神经网络层实现
├── main_integrated.c        # 集成主程序
├── Makefile                 # 构建配置
├── deployment_guide.md      # 详细部署指南
├── architecture_design.md   # 架构设计文档
├── code_analysis.md         # 代码分析报告
└── todo.md                  # 项目待办事项
```

## API使用示例

```c
#include "yolo_engine.h"

int main() {
    // 初始化引擎
    yolo_engine_t engine;
    yolo_config_t config = {
        .input_width = 320,
        .input_height = 320,
        .num_classes = 32,
        .confidence_threshold = 0.5f,
        .use_optimization = 1
    };

    yolo_engine_init(&engine, &config);

    // 执行推理
    unsigned char* image_data = load_image("hand_sign.jpg");
    int result_class;

    int ret = yolo_engine_inference(&engine, image_data, &result_class);
    if (ret == YOLO_SUCCESS) {
        printf("识别结果: 类别 %d\n", result_class);
    }

    // 清理资源
    yolo_engine_cleanup(&engine);
    return 0;
}
```

## 手语类别映射

| 类别ID | 手语  | 类别ID | 手语  | 类别ID | 手语  | 类别ID | 手语  |
| ---- | --- | ---- | --- | ---- | --- | ---- | --- |
| 0    | a   | 8    | h   | 16   | o   | 24   | v   |
| 1    | b   | 9    | i   | 17   | p   | 25   | w   |
| 2    | c   | 10   | j   | 18   | q   | 26   | x   |
| 3    | ch  | 11   | k   | 19   | r   | 27   | y   |
| 4    | d   | 12   | l   | 20   | s   | 28   | z   |
| 5    | e   | 13   | m   | 21   | sh  | 29   | zh  |
| 6    | f   | 14   | n   | 22   | t   | 30   | you |
| 7    | g   | 15   | ng  | 23   | u   | 31   | me  |

## 性能指标

- **推理延迟**: < 100ms
- **识别准确率**: > 90%
- **内存占用**: < 256MB
- **功耗**: < 5W
- **支持帧率**: > 10 FPS

## 部署指南

详细的部署指南请参考 [deployment_guide.md](deployment_guide.md)，包含：

- 环境配置与依赖安装
- 代码编译与构建
- 硬件部署实施
- 软件部署配置
- 测试方案与验证
- 性能基准测试
- 故障排除与维护

## 开发指南

### 代码规范

- 使用C99标准
- 函数命名采用下划线分隔
- 结构体使用_t后缀
- 宏定义使用大写字母

### 调试技巧

```bash
# 启用详细日志
export YOLO_DEBUG=1

# 使用GDB调试
gdb ./yolo_sign_recognition
(gdb) run

# 内存泄漏检测
valgrind --leak-check=full ./yolo_sign_recognition
```

### 性能优化

- 启用编译器优化 (-O3)
- 使用内存对齐访问
- 优化循环和内存访问模式
- 考虑使用NEON指令集

## 贡献指南

1. Fork项目仓库
2. 创建功能分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 创建Pull Request

 

**注意**: 本项目仅供学习和研究使用，实际部署前请进行充分的测试验证。
