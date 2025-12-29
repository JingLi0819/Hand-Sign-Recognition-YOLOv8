#include "yolo_engine.h"
#include <string.h>

// 主要推理引擎实现

// 外部函数声明
extern int preprocess_pipeline(unsigned char* input_data, int input_width, int input_height, tensor_t* output_tensor);
extern int backbone_forward(yolo_backbone_t* backbone, tensor_t* input, tensor_t* output, memory_pool_t* pool);
extern int classification_head_forward(classification_head_t* head, tensor_t* input, float* output);
extern int postprocess_pipeline(float* logits, int num_classes, float confidence_threshold,
                               int* result_class, float* result_confidence, 
                               char* result_string, int string_buffer_size);
extern int memory_pool_init(memory_pool_t* pool, size_t buffer_size);
extern void memory_pool_cleanup(memory_pool_t* pool);

/**
 * 初始化YOLO推理引擎
 * @param engine 推理引擎指针
 * @param config 配置参数
 * @return 0表示成功，负数表示错误
 */
int yolo_engine_init(yolo_engine_t* engine, yolo_config_t* config) {
    if (!engine || !config) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    printf("Initializing YOLO engine...\n");
    
    // 复制配置
    engine->config = *config;
    
    // 初始化内存池
    size_t buffer_size = MAX_FEATURE_SIZE;
    int result = memory_pool_init(&engine->memory_pool, buffer_size);
    if (result != YOLO_SUCCESS) {
        printf("Failed to initialize memory pool\n");
        return result;
    }
    
    // 初始化骨干网络参数（这里使用模拟参数，实际应该从文件加载）
    result = init_backbone_parameters(&engine->backbone);
    if (result != YOLO_SUCCESS) {
        printf("Failed to initialize backbone parameters\n");
        memory_pool_cleanup(&engine->memory_pool);
        return result;
    }
    
    // 初始化分类头参数
    result = init_classification_head_parameters(&engine->classifier);
    if (result != YOLO_SUCCESS) {
        printf("Failed to initialize classification head parameters\n");
        cleanup_backbone_parameters(&engine->backbone);
        memory_pool_cleanup(&engine->memory_pool);
        return result;
    }
    
    // 初始化流水线状态
    engine->pipeline.current_stage = STAGE_PREPROCESS;
    engine->pipeline.stage_data = NULL;
    engine->pipeline.stage_progress = 0;
    
    engine->initialized = 1;
    
    printf("YOLO engine initialized successfully\n");
    return YOLO_SUCCESS;
}

/**
 * 执行YOLO推理
 * @param engine 推理引擎指针
 * @param image_data 输入图像数据
 * @param result_class 输出的类别索引
 * @return 0表示成功，负数表示错误
 */
int yolo_engine_inference(yolo_engine_t* engine, unsigned char* image_data, int* result_class) {
    if (!engine || !image_data || !result_class || !engine->initialized) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    printf("Starting YOLO inference...\n");
    
    int result;
    
    // 1. 图像预处理
    printf("Stage 1: Image preprocessing\n");
    tensor_t preprocessed_image;
    result = tensor_create(&preprocessed_image, 
                          engine->config.input_height, 
                          engine->config.input_width, 
                          3);
    if (result != YOLO_SUCCESS) {
        printf("Failed to create preprocessed image tensor\n");
        return result;
    }
    
    result = preprocess_pipeline(image_data, 
                               engine->config.input_width, 
                               engine->config.input_height, 
                               &preprocessed_image);
    if (result != YOLO_SUCCESS) {
        printf("Failed in preprocessing stage\n");
        tensor_destroy(&preprocessed_image);
        return result;
    }
    
    // 2. 骨干网络推理
    printf("Stage 2: Backbone inference\n");
    tensor_t backbone_output;
    result = tensor_create(&backbone_output, 10, 10, 256);  // 假设输出尺寸
    if (result != YOLO_SUCCESS) {
        printf("Failed to create backbone output tensor\n");
        tensor_destroy(&preprocessed_image);
        return result;
    }
    
    result = backbone_forward(&engine->backbone, 
                            &preprocessed_image, 
                            &backbone_output, 
                            &engine->memory_pool);
    if (result != YOLO_SUCCESS) {
        printf("Failed in backbone inference stage\n");
        tensor_destroy(&preprocessed_image);
        tensor_destroy(&backbone_output);
        return result;
    }
    
    // 3. 分类头推理
    printf("Stage 3: Classification head\n");
    float classification_logits[32];
    result = classification_head_forward(&engine->classifier, 
                                       &backbone_output, 
                                       classification_logits);
    if (result != YOLO_SUCCESS) {
        printf("Failed in classification head stage\n");
        tensor_destroy(&preprocessed_image);
        tensor_destroy(&backbone_output);
        return result;
    }
    
    // 4. 后处理
    printf("Stage 4: Postprocessing\n");
    float confidence;
    char result_string[16];
    result = postprocess_pipeline(classification_logits, 
                                engine->config.num_classes,
                                engine->config.confidence_threshold,
                                result_class, 
                                &confidence,
                                result_string, 
                                sizeof(result_string));
    if (result != YOLO_SUCCESS) {
        printf("Failed in postprocessing stage\n");
        tensor_destroy(&preprocessed_image);
        tensor_destroy(&backbone_output);
        return result;
    }
    
    // 清理临时张量
    tensor_destroy(&preprocessed_image);
    tensor_destroy(&backbone_output);
    
    printf("YOLO inference completed successfully\n");
    printf("Result: class=%d, confidence=%.6f, sign=%s\n", 
           *result_class, confidence, result_string);
    
    return YOLO_SUCCESS;
}

/**
 * 清理YOLO推理引擎
 * @param engine 推理引擎指针
 */
void yolo_engine_cleanup(yolo_engine_t* engine) {
    if (!engine) {
        return;
    }
    
    printf("Cleaning up YOLO engine...\n");
    
    if (engine->initialized) {
        // 清理分类头参数
        cleanup_classification_head_parameters(&engine->classifier);
        
        // 清理骨干网络参数
        cleanup_backbone_parameters(&engine->backbone);
        
        // 清理内存池
        memory_pool_cleanup(&engine->memory_pool);
        
        engine->initialized = 0;
    }
    
    printf("YOLO engine cleaned up\n");
}

/**
 * 初始化骨干网络参数（模拟实现）
 * @param backbone 骨干网络指针
 * @return 0表示成功，负数表示错误
 */
int init_backbone_parameters(yolo_backbone_t* backbone) {
    if (!backbone) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    printf("Initializing backbone parameters...\n");
    
    // 这里应该从实际的模型文件加载参数
    // 现在使用模拟参数进行演示
    
    // Stage 1: Conv1 (320x320x3 -> 160x160x16)
    backbone->conv1.in_channels = 3;
    backbone->conv1.out_channels = 16;
    backbone->conv1.kernel_size = 6;
    backbone->conv1.stride = 2;
    backbone->conv1.padding = 2;
    
    // 分配权重内存（简化版本）
    int conv1_weight_size = 6 * 6 * 3 * 16;
    backbone->conv1.weight = (float*)malloc(conv1_weight_size * sizeof(float));
    backbone->conv1.bias = (float*)malloc(16 * sizeof(float));
    backbone->conv1.bn_mean = (float*)malloc(16 * sizeof(float));
    backbone->conv1.bn_var = (float*)malloc(16 * sizeof(float));
    backbone->conv1.bn_gamma = (float*)malloc(16 * sizeof(float));
    backbone->conv1.bn_beta = (float*)malloc(16 * sizeof(float));
    
    if (!backbone->conv1.weight || !backbone->conv1.bias || 
        !backbone->conv1.bn_mean || !backbone->conv1.bn_var ||
        !backbone->conv1.bn_gamma || !backbone->conv1.bn_beta) {
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 初始化为随机小值（实际应该加载训练好的权重）
    for (int i = 0; i < conv1_weight_size; i++) {
        backbone->conv1.weight[i] = ((float)rand() / RAND_MAX - 0.5f) * 0.1f;
    }
    
    for (int i = 0; i < 16; i++) {
        backbone->conv1.bias[i] = 0.0f;
        backbone->conv1.bn_mean[i] = 0.0f;
        backbone->conv1.bn_var[i] = 1.0f;
        backbone->conv1.bn_gamma[i] = 1.0f;
        backbone->conv1.bn_beta[i] = 0.0f;
    }
    
    // 类似地初始化其他层（这里简化，只初始化第一层）
    // 在实际实现中，需要为所有层分配和初始化参数
    
    printf("Backbone parameters initialized (simplified)\n");
    return YOLO_SUCCESS;
}

/**
 * 清理骨干网络参数
 * @param backbone 骨干网络指针
 */
void cleanup_backbone_parameters(yolo_backbone_t* backbone) {
    if (!backbone) {
        return;
    }
    
    // 清理conv1参数
    if (backbone->conv1.weight) {
        free(backbone->conv1.weight);
        backbone->conv1.weight = NULL;
    }
    if (backbone->conv1.bias) {
        free(backbone->conv1.bias);
        backbone->conv1.bias = NULL;
    }
    if (backbone->conv1.bn_mean) {
        free(backbone->conv1.bn_mean);
        backbone->conv1.bn_mean = NULL;
    }
    if (backbone->conv1.bn_var) {
        free(backbone->conv1.bn_var);
        backbone->conv1.bn_var = NULL;
    }
    if (backbone->conv1.bn_gamma) {
        free(backbone->conv1.bn_gamma);
        backbone->conv1.bn_gamma = NULL;
    }
    if (backbone->conv1.bn_beta) {
        free(backbone->conv1.bn_beta);
        backbone->conv1.bn_beta = NULL;
    }
    
    // 类似地清理其他层的参数
    
    printf("Backbone parameters cleaned up\n");
}

/**
 * 初始化分类头参数
 * @param head 分类头指针
 * @return 0表示成功，负数表示错误
 */
int init_classification_head_parameters(classification_head_t* head) {
    if (!head) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    printf("Initializing classification head parameters...\n");
    
    // 分配全连接层权重和偏置
    head->fc_weight = (float*)malloc(256 * 32 * sizeof(float));
    head->fc_bias = (float*)malloc(32 * sizeof(float));
    
    if (!head->fc_weight || !head->fc_bias) {
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 初始化权重（Xavier初始化）
    float scale = sqrtf(2.0f / (256 + 32));
    for (int i = 0; i < 256 * 32; i++) {
        head->fc_weight[i] = ((float)rand() / RAND_MAX - 0.5f) * 2.0f * scale;
    }
    
    // 初始化偏置为0
    for (int i = 0; i < 32; i++) {
        head->fc_bias[i] = 0.0f;
    }
    
    printf("Classification head parameters initialized\n");
    return YOLO_SUCCESS;
}

/**
 * 清理分类头参数
 * @param head 分类头指针
 */
void cleanup_classification_head_parameters(classification_head_t* head) {
    if (!head) {
        return;
    }
    
    if (head->fc_weight) {
        free(head->fc_weight);
        head->fc_weight = NULL;
    }
    
    if (head->fc_bias) {
        free(head->fc_bias);
        head->fc_bias = NULL;
    }
    
    printf("Classification head parameters cleaned up\n");
}

/**
 * 获取引擎状态信息
 * @param engine 推理引擎指针
 * @param status_string 状态字符串输出缓冲区
 * @param buffer_size 缓冲区大小
 */
void yolo_engine_get_status(yolo_engine_t* engine, char* status_string, int buffer_size) {
    if (!engine || !status_string || buffer_size <= 0) {
        return;
    }
    
    if (!engine->initialized) {
        snprintf(status_string, buffer_size, "Engine not initialized");
        return;
    }
    
    snprintf(status_string, buffer_size, 
             "Engine initialized, input: %dx%dx3, classes: %d, confidence_threshold: %.3f",
             engine->config.input_width, engine->config.input_height,
             engine->config.num_classes, engine->config.confidence_threshold);
}

/**
 * 设置引擎配置
 * @param engine 推理引擎指针
 * @param config 新的配置参数
 * @return 0表示成功，负数表示错误
 */
int yolo_engine_set_config(yolo_engine_t* engine, yolo_config_t* config) {
    if (!engine || !config) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    if (!engine->initialized) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 更新配置
    engine->config = *config;
    
    printf("Engine configuration updated\n");
    return YOLO_SUCCESS;
}

/**
 * 批量推理（处理多张图像）
 * @param engine 推理引擎指针
 * @param image_batch 图像批次数据
 * @param batch_size 批次大小
 * @param results 结果数组
 * @return 0表示成功，负数表示错误
 */
int yolo_engine_batch_inference(yolo_engine_t* engine, unsigned char** image_batch, 
                               int batch_size, int* results) {
    if (!engine || !image_batch || !results || batch_size <= 0) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    printf("Starting batch inference for %d images...\n", batch_size);
    
    int success_count = 0;
    for (int i = 0; i < batch_size; i++) {
        printf("Processing image %d/%d\n", i + 1, batch_size);
        
        int result = yolo_engine_inference(engine, image_batch[i], &results[i]);
        if (result == YOLO_SUCCESS) {
            success_count++;
        } else {
            printf("Failed to process image %d\n", i + 1);
            results[i] = -1;  // 标记为失败
        }
    }
    
    printf("Batch inference completed: %d/%d successful\n", success_count, batch_size);
    
    return (success_count == batch_size) ? YOLO_SUCCESS : YOLO_ERROR_INFERENCE;
}

