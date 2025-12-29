#include "yolo_engine.h"
#include <string.h>

// 后处理和结果输出模块实现

/**
 * 后处理分类结果
 * @param logits 网络输出的logits
 * @param num_classes 类别数量
 * @return 预测的类别索引
 */
int postprocess_classification(float* logits, int num_classes) {
    if (!logits || num_classes <= 0) {
        return -1;
    }
    
    // 应用softmax并找到最大概率的类别
    float softmax_output[32];  // 假设最大32个类别
    
    if (num_classes > 32) {
        printf("Error: num_classes (%d) exceeds maximum (32)\n", num_classes);
        return -1;
    }
    
    // 计算softmax
    softmax(logits, softmax_output, num_classes);
    
    // 找到最大概率的类别
    int predicted_class = argmax(softmax_output, num_classes);
    
    // 打印调试信息
    printf("Classification results:\n");
    for (int i = 0; i < num_classes; i++) {
        printf("  Class %d: %.6f", i, softmax_output[i]);
        if (i == predicted_class) {
            printf(" <- PREDICTED");
        }
        printf("\n");
    }
    
    return predicted_class;
}

/**
 * 带置信度阈值的分类后处理
 * @param logits 网络输出的logits
 * @param num_classes 类别数量
 * @param confidence_threshold 置信度阈值
 * @param confidence 输出的置信度
 * @return 预测的类别索引，如果置信度不足返回-1
 */
int postprocess_classification_with_confidence(float* logits, int num_classes, 
                                             float confidence_threshold, float* confidence) {
    if (!logits || num_classes <= 0) {
        return -1;
    }
    
    float softmax_output[32];
    
    if (num_classes > 32) {
        return -1;
    }
    
    // 计算softmax
    softmax(logits, softmax_output, num_classes);
    
    // 找到最大概率的类别
    int predicted_class = argmax(softmax_output, num_classes);
    float max_confidence = softmax_output[predicted_class];
    
    // 输出置信度
    if (confidence) {
        *confidence = max_confidence;
    }
    
    // 检查置信度阈值
    if (max_confidence < confidence_threshold) {
        printf("Low confidence: %.6f < %.6f, rejecting prediction\n", 
               max_confidence, confidence_threshold);
        return -1;  // 置信度不足
    }
    
    printf("Predicted class: %d, confidence: %.6f\n", predicted_class, max_confidence);
    
    return predicted_class;
}

/**
 * Top-K分类结果
 * @param logits 网络输出的logits
 * @param num_classes 类别数量
 * @param k 返回前k个结果
 * @param top_classes 输出的前k个类别索引
 * @param top_confidences 输出的前k个置信度
 * @return 实际返回的结果数量
 */
int postprocess_classification_topk(float* logits, int num_classes, int k,
                                   int* top_classes, float* top_confidences) {
    if (!logits || !top_classes || !top_confidences || num_classes <= 0 || k <= 0) {
        return 0;
    }
    
    float softmax_output[32];
    
    if (num_classes > 32) {
        return 0;
    }
    
    // 计算softmax
    softmax(logits, softmax_output, num_classes);
    
    // 创建索引数组
    int indices[32];
    for (int i = 0; i < num_classes; i++) {
        indices[i] = i;
    }
    
    // 简单的选择排序，找到前k个最大值
    int actual_k = (k < num_classes) ? k : num_classes;
    
    for (int i = 0; i < actual_k; i++) {
        int max_idx = i;
        for (int j = i + 1; j < num_classes; j++) {
            if (softmax_output[indices[j]] > softmax_output[indices[max_idx]]) {
                max_idx = j;
            }
        }
        
        // 交换
        int temp = indices[i];
        indices[i] = indices[max_idx];
        indices[max_idx] = temp;
        
        // 存储结果
        top_classes[i] = indices[i];
        top_confidences[i] = softmax_output[indices[i]];
    }
    
    // 打印Top-K结果
    printf("Top-%d classification results:\n", actual_k);
    for (int i = 0; i < actual_k; i++) {
        printf("  %d. Class %d: %.6f\n", i + 1, top_classes[i], top_confidences[i]);
    }
    
    return actual_k;
}

/**
 * 将类别索引映射到手语字符
 * @param class_index 类别索引 (0-31)
 * @param output_string 输出字符串缓冲区
 * @param buffer_size 缓冲区大小
 * @return 0表示成功，负数表示错误
 */
int map_class_to_sign(int class_index, char* output_string, int buffer_size) {
    if (!output_string || buffer_size <= 0 || class_index < 0 || class_index > 31) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 手语类别映射表
    const char* sign_labels[32] = {
        "a", "b", "c", "ch", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "ng",
        "o", "p", "q", "r", "s", "sh", "t", "u", "v", "w", "x", "y", "z", "zh", "you", "me"
    };
    
    // 复制对应的标签
    int label_len = strlen(sign_labels[class_index]);
    if (label_len >= buffer_size) {
        return YOLO_ERROR_INVALID_INPUT;  // 缓冲区太小
    }
    
    strcpy(output_string, sign_labels[class_index]);
    
    return YOLO_SUCCESS;
}

/**
 * 完整的后处理流水线
 * @param logits 网络输出的logits
 * @param num_classes 类别数量
 * @param confidence_threshold 置信度阈值
 * @param result_class 输出的类别索引
 * @param result_confidence 输出的置信度
 * @param result_string 输出的手语字符串
 * @param string_buffer_size 字符串缓冲区大小
 * @return 0表示成功，负数表示错误
 */
int postprocess_pipeline(float* logits, int num_classes, float confidence_threshold,
                        int* result_class, float* result_confidence, 
                        char* result_string, int string_buffer_size) {
    if (!logits || !result_class) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 1. 分类后处理
    float confidence;
    int predicted_class = postprocess_classification_with_confidence(
        logits, num_classes, confidence_threshold, &confidence);
    
    if (predicted_class < 0) {
        // 预测失败或置信度不足
        *result_class = -1;
        if (result_confidence) *result_confidence = 0.0f;
        if (result_string && string_buffer_size > 0) {
            strcpy(result_string, "unknown");
        }
        return YOLO_ERROR_INFERENCE;
    }
    
    // 2. 输出结果
    *result_class = predicted_class;
    if (result_confidence) {
        *result_confidence = confidence;
    }
    
    // 3. 映射到手语字符
    if (result_string && string_buffer_size > 0) {
        int result = map_class_to_sign(predicted_class, result_string, string_buffer_size);
        if (result != YOLO_SUCCESS) {
            strcpy(result_string, "error");
            return result;
        }
    }
    
    return YOLO_SUCCESS;
}

/**
 * 计算分类结果的熵（不确定性度量）
 * @param probabilities 概率分布
 * @param num_classes 类别数量
 * @return 熵值
 */
float compute_entropy(float* probabilities, int num_classes) {
    if (!probabilities || num_classes <= 0) {
        return 0.0f;
    }
    
    float entropy = 0.0f;
    for (int i = 0; i < num_classes; i++) {
        if (probabilities[i] > 1e-8f) {  // 避免log(0)
            entropy -= probabilities[i] * logf(probabilities[i]);
        }
    }
    
    return entropy;
}

/**
 * 计算预测的稳定性（连续帧之间的一致性）
 * @param current_prediction 当前预测
 * @param history 历史预测数组
 * @param history_size 历史大小
 * @return 稳定性分数 (0-1)
 */
float compute_prediction_stability(int current_prediction, int* history, int history_size) {
    if (!history || history_size <= 0) {
        return 0.0f;
    }
    
    int consistent_count = 0;
    for (int i = 0; i < history_size; i++) {
        if (history[i] == current_prediction) {
            consistent_count++;
        }
    }
    
    return (float)consistent_count / history_size;
}

/**
 * 更新预测历史
 * @param history 历史预测数组
 * @param history_size 历史大小
 * @param new_prediction 新的预测
 */
void update_prediction_history(int* history, int history_size, int new_prediction) {
    if (!history || history_size <= 0) {
        return;
    }
    
    // 向左移动历史记录
    for (int i = 0; i < history_size - 1; i++) {
        history[i] = history[i + 1];
    }
    
    // 添加新预测
    history[history_size - 1] = new_prediction;
}

/**
 * 基于历史的稳定预测
 * @param logits 当前logits
 * @param num_classes 类别数量
 * @param history 历史预测数组
 * @param history_size 历史大小
 * @param stability_threshold 稳定性阈值
 * @return 稳定的预测类别，-1表示不稳定
 */
int stable_prediction(float* logits, int num_classes, int* history, int history_size, 
                     float stability_threshold) {
    if (!logits || !history) {
        return -1;
    }
    
    // 获取当前预测
    int current_prediction = postprocess_classification(logits, num_classes);
    if (current_prediction < 0) {
        return -1;
    }
    
    // 计算稳定性
    float stability = compute_prediction_stability(current_prediction, history, history_size);
    
    // 更新历史
    update_prediction_history(history, history_size, current_prediction);
    
    // 检查稳定性
    if (stability >= stability_threshold) {
        return current_prediction;
    } else {
        return -1;  // 不够稳定
    }
}

/**
 * 输出详细的分类报告
 * @param logits 网络输出的logits
 * @param num_classes 类别数量
 * @param true_class 真实类别（用于评估，-1表示未知）
 */
void print_classification_report(float* logits, int num_classes, int true_class) {
    if (!logits || num_classes <= 0) {
        return;
    }
    
    float softmax_output[32];
    if (num_classes > 32) {
        return;
    }
    
    softmax(logits, softmax_output, num_classes);
    
    int predicted_class = argmax(softmax_output, num_classes);
    float entropy = compute_entropy(softmax_output, num_classes);
    
    printf("\n=== Classification Report ===\n");
    printf("Predicted class: %d\n", predicted_class);
    printf("Confidence: %.6f\n", softmax_output[predicted_class]);
    printf("Entropy: %.6f\n", entropy);
    
    if (true_class >= 0 && true_class < num_classes) {
        printf("True class: %d\n", true_class);
        printf("Correct: %s\n", (predicted_class == true_class) ? "Yes" : "No");
        printf("True class confidence: %.6f\n", softmax_output[true_class]);
    }
    
    // 映射到手语字符
    char predicted_sign[16];
    char true_sign[16];
    
    if (map_class_to_sign(predicted_class, predicted_sign, sizeof(predicted_sign)) == YOLO_SUCCESS) {
        printf("Predicted sign: %s\n", predicted_sign);
    }
    
    if (true_class >= 0 && map_class_to_sign(true_class, true_sign, sizeof(true_sign)) == YOLO_SUCCESS) {
        printf("True sign: %s\n", true_sign);
    }
    
    printf("=============================\n\n");
}

