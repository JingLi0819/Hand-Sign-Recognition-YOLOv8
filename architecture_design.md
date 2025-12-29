# YOLOv8手语识别推理引擎架构设计

## 1. 整体架构概述

### 1.1 系统流程图
```
输入图像(320x320x3) → 预处理 → YOLOv8骨干网络 → 分类头 → 后处理 → 输出类别(0-31)
```

### 1.2 内存布局策略
- **输入缓冲区**: 320x320x3 = 307,200 float
- **中间特征图**: 采用双缓冲机制，重用内存
- **权重存储**: 分层加载，减少内存占用
- **输出缓冲区**: 32 float (分类概率)

## 2. YOLOv8网络架构定义

### 2.1 网络层次结构
```
YOLOv8n (适用于FPGA的轻量版本):
- Backbone: CSPDarknet53变体
- Neck: PAN (Path Aggregation Network)
- Head: 分类头（简化版，仅分类无检测）
```

### 2.2 详细网络结构

#### 阶段1: 输入处理
```c
// 输入: 320x320x3
// 输出: 320x320x3 (归一化后)
typedef struct {
    int height;     // 320
    int width;      // 320
    int channels;   // 3
    float* data;    // 指向图像数据
} input_tensor_t;
```

#### 阶段2: 主干网络 (Backbone)
```c
// Conv + BN + SiLU 基础块
typedef struct {
    int in_channels;
    int out_channels;
    int kernel_size;
    int stride;
    int padding;
    float* weight;
    float* bias;
    float* bn_mean;
    float* bn_var;
    float* bn_gamma;
    float* bn_beta;
} conv_bn_silu_t;

// C2f模块 (YOLOv8特有)
typedef struct {
    int in_channels;
    int out_channels;
    int num_bottlenecks;
    conv_bn_silu_t cv1;     // 1x1 conv
    conv_bn_silu_t cv2;     // 1x1 conv
    conv_bn_silu_t* bottlenecks; // Bottleneck数组
} c2f_module_t;

// SPPF模块
typedef struct {
    int in_channels;
    int out_channels;
    conv_bn_silu_t cv1;
    conv_bn_silu_t cv2;
    int pool_size;  // 5x5 maxpool
} sppf_module_t;
```

#### 阶段3: 网络层定义
```c
// 完整的YOLOv8骨干网络
typedef struct {
    // Stage 1: 320x320x3 -> 160x160x16
    conv_bn_silu_t conv1;
    
    // Stage 2: 160x160x16 -> 80x80x32
    conv_bn_silu_t conv2;
    c2f_module_t c2f1;
    
    // Stage 3: 80x80x32 -> 40x40x64
    conv_bn_silu_t conv3;
    c2f_module_t c2f2;
    
    // Stage 4: 40x40x64 -> 20x20x128
    conv_bn_silu_t conv4;
    c2f_module_t c2f3;
    
    // Stage 5: 20x20x128 -> 10x10x256
    conv_bn_silu_t conv5;
    c2f_module_t c2f4;
    sppf_module_t sppf;
    
} yolo_backbone_t;
```

#### 阶段4: 分类头
```c
// 简化的分类头 (无检测框)
typedef struct {
    // 全局平均池化: 10x10x256 -> 1x1x256
    // 全连接层: 256 -> 32
    float* fc_weight;   // 256x32
    float* fc_bias;     // 32
} classification_head_t;
```

## 3. 内存管理策略

### 3.1 内存池设计
```c
#define MAX_FEATURE_SIZE (320*320*256)  // 最大特征图大小
#define NUM_BUFFERS 2                   // 双缓冲

typedef struct {
    float* buffer_a;    // 主缓冲区
    float* buffer_b;    // 辅助缓冲区
    float* weight_cache; // 权重缓存
    int current_buffer; // 当前使用的缓冲区
} memory_pool_t;
```

### 3.2 内存重用策略
- **层间重用**: 前一层输出作为后一层输入
- **就地计算**: 激活函数就地计算
- **权重分页**: 按需加载权重，用完释放

## 4. 数据流设计

### 4.1 前向推理流程
```c
int yolo_inference(input_tensor_t* input, int* output_class) {
    // 1. 预处理
    preprocess_image(input);
    
    // 2. 骨干网络推理
    feature_tensor_t* features = backbone_forward(input);
    
    // 3. 分类头
    float* logits = classification_head_forward(features);
    
    // 4. 后处理
    *output_class = postprocess_classification(logits);
    
    return 0;
}
```

### 4.2 流水线处理
```c
// 流水线阶段
typedef enum {
    STAGE_PREPROCESS,
    STAGE_BACKBONE,
    STAGE_CLASSIFICATION,
    STAGE_POSTPROCESS
} pipeline_stage_t;

// 流水线状态
typedef struct {
    pipeline_stage_t current_stage;
    void* stage_data;
    int stage_progress;
} pipeline_state_t;
```

## 5. 性能优化策略

### 5.1 计算优化
- **循环展开**: 关键卷积循环展开
- **向量化**: 利用SIMD指令（如果支持）
- **内存预取**: 提前加载下一批数据

### 5.2 内存访问优化
- **数据局部性**: 优化内存访问模式
- **缓存友好**: 按行主序访问
- **对齐访问**: 确保内存对齐

### 5.3 并行化策略
```c
// 通道并行
#pragma omp parallel for
for (int c = 0; c < out_channels; c++) {
    // 每个线程处理一个输出通道
    compute_channel_convolution(c);
}

// 空间并行
#pragma omp parallel for collapse(2)
for (int h = 0; h < height; h++) {
    for (int w = 0; w < width; w++) {
        // 并行处理空间位置
        compute_spatial_position(h, w);
    }
}
```

## 6. 接口设计

### 6.1 主要API
```c
// 初始化推理引擎
int yolo_engine_init(yolo_engine_t* engine, const char* model_path);

// 执行推理
int yolo_engine_inference(yolo_engine_t* engine, 
                         unsigned char* image_data, 
                         int* result_class);

// 清理资源
void yolo_engine_cleanup(yolo_engine_t* engine);
```

### 6.2 配置接口
```c
// 引擎配置
typedef struct {
    int input_width;        // 320
    int input_height;       // 320
    int num_classes;        // 32
    float confidence_threshold; // 0.5
    int use_optimization;   // 是否启用优化
} yolo_config_t;
```

## 7. 错误处理

### 7.1 错误码定义
```c
typedef enum {
    YOLO_SUCCESS = 0,
    YOLO_ERROR_INVALID_INPUT = -1,
    YOLO_ERROR_MEMORY_ALLOC = -2,
    YOLO_ERROR_MODEL_LOAD = -3,
    YOLO_ERROR_INFERENCE = -4
} yolo_error_t;
```

### 7.2 边界检查
- 输入图像尺寸验证
- 内存边界检查
- 数值溢出检测

## 8. 测试策略

### 8.1 单元测试
- 各层函数独立测试
- 数值精度验证
- 边界条件测试

### 8.2 集成测试
- 端到端推理测试
- 性能基准测试
- 内存泄漏检测

这个架构设计为后续的具体实现提供了清晰的指导框架。

