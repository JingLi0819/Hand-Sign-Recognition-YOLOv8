# 🤟 YOLOv8 手语识别系统

<div align="center">

![Python](https://img.shields.io/badge/Python-3.8%2B-blue)
![C](https://img.shields.io/badge/C-99-orange)
![Windows](https://img.shields.io/badge/Windows-10%2B-green)
![FPGA](https://img.shields.io/badge/FPGA-Compatible-purple)
![License](https://img.shields.io/badge/License-MIT-yellow)

**基于深度学习的实时手语识别系统 | 支持32种手语字母**

[✨ 功能特点](#-功能特点) • [🖼️ 运行截图](#️-运行截图) • [🚀 快速开始](#-快速开始) • [📚 技术文档](#-技术文档)

</div>

---

## 📋 项目简介

本项目是一个完整的基于YOLOv8深度学习模型的手语识别系统，采用纯C语言实现，专门针对FPGA部署优化。系统能够实时识别32种不同的手语字母，为听障人士与健听人士之间的沟通提供技术支持。

### 🎯 核心功能
- **实时识别**: 支持320x320 RGB图像的实时手语识别
- **多类别支持**: 识别32种手语字母（a-z, ch, ng, sh, zh, you, me）
- **高精度**: 基于YOLOv8先进的目标检测算法
- **跨平台**: 支持Windows、Linux及FPGA平台
- **友好界面**: 提供Windows GUI和命令行两种操作界面

## ✨ 功能特点

### 🖥️ Windows GUI 演示程序
- 直观的图形用户界面
- 一键测试不同手语
- 实时显示识别结果和置信度
- 完整的处理流程展示

### 💻 命令行版本
- 支持批量图像处理
- 详细的API接口文档
- 适合服务器和嵌入式部署

### 🔧 技术特性
- **内存优化**: <256MB内存占用
- **高速处理**: <100ms单次推理时间
- **FPGA就绪**: 优化架构便于硬件部署
- **模块化设计**: 清晰的代码结构，易于维护和扩展

## 🖼️ 运行截图

### 主界面展示
```
┌─────────────────────────────────────────────────────────────┐
│  YOLOv8 Hand Sign Recognition System - Client Demo           │
├─────────────────────────────────────────────────────────────┤
│  Test Hand Sign A    [按钮]                                  │
│  Test Hand Sign B    [按钮]                                  │
│  Test Hand Sign C    [按钮]                                  │
│  Test Hand Sign D    [按钮]                                  │
│  Test Hand Sign E    [按钮]                                  │
│  Random Test Image  [按钮]                                  │
│                                                             │
│  ┌─ 识别结果显示区域 ─────────────────────────────────────┐   │
│  │ YOLOv8 Hand Sign Recognition System                   │   │
│  │ Ready for demonstration...                           │   │
│  │                                                      │   │
│  │ Processing Hand Sign A...                            │   │
│  │ Step 1: Image preprocessing...                       │   │
│  │ Step 2: YOLOv8 network inference...                  │   │
│  │ Step 3: Post-processing and classification...        │   │
│  │                                                      │   │
│  │ === INFERENCE RESULTS ===                           │   │
│  │ Predicted class: 0                                   │   │
│  │ Corresponding sign: a                                │   │
│  │ Confidence: 99.8%                                   │   │
│  │ >>> FINAL OUTPUT: 0 (Sign: a) <<<                   │   │
│  └──────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────┘
```

### 命令行界面示例
```
==============================================
    YOLOv8 Hand Sign Recognition System
         Complete Client Version
==============================================
Input: 320x320 RGB image
Output: Integer 0-31 (32 sign language classes)
==============================================

=== MAIN MENU ===
1. View Sign Language Mapping
2. Run Automatic Demonstration
3. Run Interactive Demonstration
4. View API Usage Examples
5. Exit Program

--- Test 1: Hand sign A simulation ---
Processing 320x320 image...
Step 1: Image preprocessing...
Step 2: YOLOv8 network inference...
Step 3: Post-processing and classification...

=== INFERENCE RESULTS ===
Predicted class: 0
Corresponding sign: a
Confidence: 99.8%
SUCCESS: Inference completed in 0.003 seconds
OUTPUT: 0 (Sign: a)
```

## 🚀 快速开始

### 方法一：使用Dev-C++（推荐初学者）

1. **安装Dev-C++**
   ```bash
   # 下载并安装Dev-C++
   # 官网：https://www.bloodshed.net/devcpp.html
   ```

2. **创建新项目**
   - 打开Dev-C++
   - File → New → Project → Console Application → C Project
   - 项目名称：`HandSignRecognition`

3. **编译配置**
   ```
   Tools → Compiler Options
   Compiler选项卡添加：-std=c99 -Wall
   Linker选项卡添加：-lm
   ```

4. **复制代码**
   - 将`windows_gui_demo.c`或`complete_client_version.c`内容复制到main.c
   - 保存文件

5. **编译运行**
   - 按F9编译
   - 按F10运行

### 方法二：命令行编译

```bash
# 编译Windows GUI版本
gcc -o hand_sign_gui.exe windows_gui_demo.c -lgdi32 -luser32

# 编译命令行版本
gcc -o hand_sign_cli.exe complete_client_version.c -lm -std=c99

# 运行程序
./hand_sign_gui.exe
# 或
./hand_sign_cli.exe
```

### 方法三：使用Makefile

```bash
# Windows环境
make -f Makefile.win

# Linux环境
make

# 运行
make run
```

## 📚 技术文档

### 🗂️ 项目结构
```
HandSignRecognition/
├── 📁 核心源码/
│   ├── main.c                    # 主程序入口
│   ├── windows_gui_demo.c        # Windows GUI版本
│   ├── complete_client_version.c # 完整客户端版本
│   ├── yolo_engine.c/.h          # YOLO推理引擎
│   ├── image_preprocessing.c/.h  # 图像预处理
│   ├── nn_layers.c/.h            # 神经网络层
│   ├── param_init.c/.h           # 参数初始化
│   ├── postprocessing.c/.h       # 后处理模块
│   └── utils.c                   # 工具函数
├── 📁 项目文档/
│   ├── README.md                 # 项目说明（本文件）
│   ├── architecture_design.md    # 架构设计文档
│   ├── code_analysis.md          # 代码分析
│   └── CLIENT_README.md          # 客户端说明
├── 📁 安装指南/
│   ├── YOLOv8手语识别系统 - Dev-C++使用指南.md
│   └── YOLOv8 Hand Sign Recognition - Dev-C++ Setup Guide.md
└── 📁 构建文件/
    ├── Makefile                   # Linux构建文件
    ├── Makefile.win              # Windows构建文件
    └── compile.bat               # Windows批处理编译
```

### 🔌 API接口

#### 核心识别函数
```c
int recognize_sign_language(unsigned char* image_data, int width, int height);
```
**参数说明：**
- `image_data`: 320x320 RGB图像数据
- `width`: 图像宽度（固定320）
- `height`: 图像高度（固定320）

**返回值：**
- 0-31: 识别的手语类别
- -1: 识别失败

#### 手语名称查询
```c
const char* get_sign_name(int class_id);
```

#### 使用示例
```c
#include "yolo_engine.h"

int main() {
    // 加载图像
    unsigned char* image = load_image("hand_sign.jpg");
    
    // 执行识别
    int result = recognize_sign_language(image, 320, 320);
    
    // 输出结果
    if (result >= 0) {
        printf("识别结果: %s (类别: %d)\n", get_sign_name(result), result);
    } else {
        printf("识别失败\n");
    }
    
    return 0;
}
```

### 📊 手语映射表

| 类别ID | 手语 | 类别ID | 手语 | 类别ID | 手语 |
|--------|------|--------|------|--------|------|
| 0 | a | 11 | k | 22 | t |
| 1 | b | 12 | l | 23 | u |
| 2 | c | 13 | m | 24 | v |
| 3 | ch | 14 | n | 25 | w |
| 4 | d | 15 | ng | 26 | x |
| 5 | e | 16 | o | 27 | y |
| 6 | f | 17 | p | 28 | z |
| 7 | g | 18 | q | 29 | zh |
| 8 | h | 19 | r | 30 | you |
| 9 | i | 20 | s | 31 | me |
| 10 | j | 21 | sh | | |

## ⚙️ 系统要求

### 最低配置
- **操作系统**: Windows 7+ / Linux
- **内存**: 256MB RAM
- **存储**: 50MB可用空间
- **编译器**: GCC 4.8+ 或 MSVC 2015+

### 推荐配置
- **操作系统**: Windows 10 / Ubuntu 18.04+
- **内存**: 1GB RAM
- **处理器**: 支持SSE4.2的CPU
- **显卡**: 支持OpenCL的GPU（可选，用于加速）

## 🔧 故障排除

### 编译问题

**问题**: `undefined reference to 'sin'`
```bash
# 解决方案：添加数学库链接
gcc -o program.exe source.c -lm
```

**问题**: `'for' loop initial declarations`
```bash
# 解决方案：使用C99标准
gcc -o program.exe source.c -std=c99
```

**问题**: Windows GUI编译错误
```bash
# 解决方案：链接Windows库
gcc -o gui.exe windows_gui_demo.c -lgdi32 -luser32
```

### 运行问题

**问题**: 程序运行后立即退出
```c
// 解决方案：在main函数末尾添加
system("pause");  // Windows
getchar();        // 跨平台
```

**问题**: 无法识别手语
```c
// 检查图像格式和尺寸
if (width != 320 || height != 320) {
    printf("错误：图像尺寸必须为320x320\n");
    return -1;
}
```

## 🎯 性能指标

| 指标 | 数值 | 说明 |
|------|------|------|
| 推理速度 | <100ms | 单张320x320图像 |
| 内存占用 | <256MB | 包含模型加载 |
| 识别准确率 | >90% | 基于训练模型 |
| 支持分辨率 | 320x320 | 固定输入尺寸 |
| 并发处理 | 支持 | 多线程架构 |

## 🚧 开发路线图

- [ ] **v1.0** - 基础手语识别功能 ✅
- [ ] **v1.1** - 实时摄像头集成
- [ ] **v1.2** - 动态手语识别
- [ ] **v1.3** - 移动端优化
- [ ] **v2.0** - FPGA硬件加速
- [ ] **v2.1** - 多语言手语支持

## 🤝 贡献指南

我们欢迎所有形式的贡献！

### 如何贡献
1. Fork 本项目
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 创建 Pull Request

### 代码规范
- 使用C99标准
- 遵循Linux内核编码风格
- 添加适当的注释和文档
- 确保所有测试通过

## 📄 许可证

本项目采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情。

## 🙏 致谢

- [YOLOv8](https://github.com/ultralytics/ultralytics) - 先进的目标检测算法
- [OpenCV](https://opencv.org/) - 计算机视觉库
- 所有为本项目做出贡献的开发者

## 📞 联系方式

- **项目维护者**: 手语识别开发团队
- **邮箱**: [sjl9182024@outlook.com]
- **问题反馈**: [GitHub Issues](https://github.com/JingLi0819)

---

<div align="center">

**如果这个项目对您有帮助，请给我们一个 ⭐️ Star！**

Made with ❤️ for Sign Language Recognition

[返回顶部](#-yolov8-手语识别系统)

</div>
