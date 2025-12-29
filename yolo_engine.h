#ifndef YOLO_ENGINE_H
#define YOLO_ENGINE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

// 错误码定义
typedef enum {
    YOLO_SUCCESS = 0,
    YOLO_ERROR_INVALID_INPUT = -1,
    YOLO_ERROR_MEMORY_ALLOC = -2,
    YOLO_ERROR_MODEL_LOAD = -3,
    YOLO_ERROR_INFERENCE = -4
} yolo_error_t;

// 基本张量结构
typedef struct {
    int height;
    int width;
    int channels;
    float* data;
} tensor_t;

// 输入张量
typedef struct {
    int height;     // 320
    int width;      // 320
    int channels;   // 3
    float* data;    // 指向图像数据
} input_tensor_t;

// 卷积+批归一化+SiLU基础块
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

// Bottleneck块
typedef struct {
    int in_channels;
    int out_channels;
    int shortcut;  // 是否有残差连接
    conv_bn_silu_t cv1;  // 第一个1x1卷积
    conv_bn_silu_t cv2;  // 第二个3x3卷积
} bottleneck_t;

// C2f模块 (YOLOv8特有)
typedef struct {
    int in_channels;
    int out_channels;
    int num_bottlenecks;
    conv_bn_silu_t cv1;     // 1x1 conv
    conv_bn_silu_t cv2;     // 1x1 conv
    bottleneck_t* bottlenecks; // Bottleneck数组
} c2f_module_t;

// SPPF模块
typedef struct {
    int in_channels;
    int out_channels;
    conv_bn_silu_t cv1;
    conv_bn_silu_t cv2;
    int pool_size;  // 5x5 maxpool
} sppf_module_t;

// YOLOv8骨干网络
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

// 分类头
typedef struct {
    // 全局平均池化: 10x10x256 -> 1x1x256
    // 全连接层: 256 -> 32
    float* fc_weight;   // 256x32
    float* fc_bias;     // 32
} classification_head_t;

// 内存池
#define MAX_FEATURE_SIZE (320*320*256)  // 最大特征图大小
#define NUM_BUFFERS 2                   // 双缓冲

typedef struct {
    float* buffer_a;    // 主缓冲区
    float* buffer_b;    // 辅助缓冲区
    float* weight_cache; // 权重缓存
    int current_buffer; // 当前使用的缓冲区
    size_t buffer_size; // 缓冲区大小
} memory_pool_t;

// 引擎配置
typedef struct {
    int input_width;        // 320
    int input_height;       // 320
    int num_classes;        // 32
    float confidence_threshold; // 0.5
    int use_optimization;   // 是否启用优化
} yolo_config_t;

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

// 主要的推理引擎结构
typedef struct {
    yolo_config_t config;
    yolo_backbone_t backbone;
    classification_head_t classifier;
    memory_pool_t memory_pool;
    pipeline_state_t pipeline;
    int initialized;
} yolo_engine_t;

// 主要API函数声明
int yolo_engine_init(yolo_engine_t* engine, yolo_config_t* config);
int yolo_engine_inference(yolo_engine_t* engine, unsigned char* image_data, int* result_class);
void yolo_engine_cleanup(yolo_engine_t* engine);

// 内部函数声明
int preprocess_image(unsigned char* input_data, tensor_t* output_tensor);
int backbone_forward(yolo_backbone_t* backbone, tensor_t* input, tensor_t* output, memory_pool_t* pool);
int classification_head_forward(classification_head_t* head, tensor_t* input, float* output);
int postprocess_classification(float* logits, int num_classes);

// 模块函数声明
int conv_bn_silu_forward(conv_bn_silu_t* layer, tensor_t* input, tensor_t* output);
int bottleneck_forward(bottleneck_t* block, tensor_t* input, tensor_t* output, memory_pool_t* pool);
int c2f_forward(c2f_module_t* module, tensor_t* input, tensor_t* output, memory_pool_t* pool);
int sppf_forward(sppf_module_t* module, tensor_t* input, tensor_t* output, memory_pool_t* pool);

// 内存管理函数
int memory_pool_init(memory_pool_t* pool, size_t buffer_size);
void memory_pool_cleanup(memory_pool_t* pool);
float* memory_pool_get_buffer(memory_pool_t* pool);
void memory_pool_switch_buffer(memory_pool_t* pool);

// 工具函数
int tensor_create(tensor_t* tensor, int height, int width, int channels);
void tensor_destroy(tensor_t* tensor);
int tensor_copy(tensor_t* src, tensor_t* dst);
void tensor_print_info(tensor_t* tensor, const char* name);

// 数学函数
void softmax(float* input, float* output, int size);
int argmax(float* input, int size);
float sigmoid(float x);
float silu(float x);

#endif // YOLO_ENGINE_H

