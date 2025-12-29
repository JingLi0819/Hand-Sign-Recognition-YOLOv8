#include "yolo_engine.h"
#include <string.h>

// 工具函数实现

/**
 * 创建张量并分配内存
 * @param tensor 张量指针
 * @param height 高度
 * @param width 宽度
 * @param channels 通道数
 * @return 0表示成功，负数表示错误
 */
int tensor_create(tensor_t* tensor, int height, int width, int channels) {
    if (!tensor || height <= 0 || width <= 0 || channels <= 0) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    tensor->height = height;
    tensor->width = width;
    tensor->channels = channels;
    
    size_t total_size = height * width * channels * sizeof(float);
    tensor->data = (float*)malloc(total_size);
    
    if (!tensor->data) {
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 初始化为0
    memset(tensor->data, 0, total_size);
    
    return YOLO_SUCCESS;
}

/**
 * 销毁张量并释放内存
 * @param tensor 张量指针
 */
void tensor_destroy(tensor_t* tensor) {
    if (tensor && tensor->data) {
        free(tensor->data);
        tensor->data = NULL;
        tensor->height = 0;
        tensor->width = 0;
        tensor->channels = 0;
    }
}

/**
 * 复制张量数据
 * @param src 源张量
 * @param dst 目标张量
 * @return 0表示成功，负数表示错误
 */
int tensor_copy(tensor_t* src, tensor_t* dst) {
    if (!src || !dst || !src->data || !dst->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    if (src->height != dst->height || src->width != dst->width || src->channels != dst->channels) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    size_t total_size = src->height * src->width * src->channels * sizeof(float);
    memcpy(dst->data, src->data, total_size);
    
    return YOLO_SUCCESS;
}

/**
 * 打印张量信息（调试用）
 * @param tensor 张量指针
 * @param name 张量名称
 */
void tensor_print_info(tensor_t* tensor, const char* name) {
    if (!tensor) {
        printf("Tensor %s: NULL\n", name ? name : "Unknown");
        return;
    }
    
    printf("Tensor %s: %dx%dx%d", name ? name : "Unknown", 
           tensor->height, tensor->width, tensor->channels);
    
    if (tensor->data) {
        float min_val = tensor->data[0];
        float max_val = tensor->data[0];
        float sum = 0.0f;
        int total_size = tensor->height * tensor->width * tensor->channels;
        
        for (int i = 0; i < total_size; i++) {
            float val = tensor->data[i];
            if (val < min_val) min_val = val;
            if (val > max_val) max_val = val;
            sum += val;
        }
        
        printf(", min=%.6f, max=%.6f, mean=%.6f\n", min_val, max_val, sum / total_size);
    } else {
        printf(", data=NULL\n");
    }
}

/**
 * Softmax激活函数
 * @param input 输入数组
 * @param output 输出数组
 * @param size 数组大小
 */
void softmax(float* input, float* output, int size) {
    if (!input || !output || size <= 0) {
        return;
    }
    
    // 找到最大值以提高数值稳定性
    float max_val = input[0];
    for (int i = 1; i < size; i++) {
        if (input[i] > max_val) {
            max_val = input[i];
        }
    }
    
    // 计算exp(x - max)的和
    float sum = 0.0f;
    for (int i = 0; i < size; i++) {
        output[i] = expf(input[i] - max_val);
        sum += output[i];
    }
    
    // 归一化
    for (int i = 0; i < size; i++) {
        output[i] /= sum;
    }
}

/**
 * 找到数组中最大值的索引
 * @param input 输入数组
 * @param size 数组大小
 * @return 最大值的索引
 */
int argmax(float* input, int size) {
    if (!input || size <= 0) {
        return -1;
    }
    
    int max_idx = 0;
    float max_val = input[0];
    
    for (int i = 1; i < size; i++) {
        if (input[i] > max_val) {
            max_val = input[i];
            max_idx = i;
        }
    }
    
    return max_idx;
}

/**
 * Sigmoid激活函数
 * @param x 输入值
 * @return sigmoid(x)
 */
float sigmoid(float x) {
    // 数值稳定性处理
    if (x > 20.0f) return 1.0f;
    if (x < -20.0f) return 0.0f;
    
    return 1.0f / (1.0f + expf(-x));
}

/**
 * SiLU激活函数 (Sigmoid Linear Unit)
 * @param x 输入值
 * @return silu(x) = x * sigmoid(x)
 */
float silu(float x) {
    return x * sigmoid(x);
}

/**
 * ReLU激活函数
 * @param x 输入值
 * @return max(0, x)
 */
float relu(float x) {
    return (x > 0.0f) ? x : 0.0f;
}

/**
 * Leaky ReLU激活函数
 * @param x 输入值
 * @param alpha 负斜率参数
 * @return leaky_relu(x)
 */
float leaky_relu(float x, float alpha) {
    return (x > 0.0f) ? x : alpha * x;
}

/**
 * 计算两个向量的点积
 * @param a 向量a
 * @param b 向量b
 * @param size 向量大小
 * @return 点积结果
 */
float dot_product(float* a, float* b, int size) {
    if (!a || !b || size <= 0) {
        return 0.0f;
    }
    
    float result = 0.0f;
    for (int i = 0; i < size; i++) {
        result += a[i] * b[i];
    }
    
    return result;
}

/**
 * 向量加法
 * @param a 向量a
 * @param b 向量b
 * @param result 结果向量
 * @param size 向量大小
 */
void vector_add(float* a, float* b, float* result, int size) {
    if (!a || !b || !result || size <= 0) {
        return;
    }
    
    for (int i = 0; i < size; i++) {
        result[i] = a[i] + b[i];
    }
}

/**
 * 向量标量乘法
 * @param vector 输入向量
 * @param scalar 标量
 * @param result 结果向量
 * @param size 向量大小
 */
void vector_scale(float* vector, float scalar, float* result, int size) {
    if (!vector || !result || size <= 0) {
        return;
    }
    
    for (int i = 0; i < size; i++) {
        result[i] = vector[i] * scalar;
    }
}

/**
 * 计算向量的L2范数
 * @param vector 输入向量
 * @param size 向量大小
 * @return L2范数
 */
float vector_norm_l2(float* vector, int size) {
    if (!vector || size <= 0) {
        return 0.0f;
    }
    
    float sum = 0.0f;
    for (int i = 0; i < size; i++) {
        sum += vector[i] * vector[i];
    }
    
    return sqrtf(sum);
}

/**
 * 向量归一化
 * @param vector 输入向量
 * @param result 结果向量
 * @param size 向量大小
 */
void vector_normalize(float* vector, float* result, int size) {
    if (!vector || !result || size <= 0) {
        return;
    }
    
    float norm = vector_norm_l2(vector, size);
    if (norm > 1e-8f) {
        vector_scale(vector, 1.0f / norm, result, size);
    } else {
        // 避免除零，保持原向量
        memcpy(result, vector, size * sizeof(float));
    }
}

/**
 * 快速平方根倒数（Quake算法的简化版本）
 * @param x 输入值
 * @return 1/sqrt(x)的近似值
 */
float fast_inv_sqrt(float x) {
    if (x <= 0.0f) return 0.0f;
    
    // 使用标准库函数，在FPGA上可以用查表优化
    return 1.0f / sqrtf(x);
}

/**
 * 双线性插值
 * @param p11 左上角值
 * @param p12 右上角值
 * @param p21 左下角值
 * @param p22 右下角值
 * @param dx x方向权重
 * @param dy y方向权重
 * @return 插值结果
 */
float bilinear_interpolate(float p11, float p12, float p21, float p22, float dx, float dy) {
    return p11 * (1.0f - dx) * (1.0f - dy) +
           p12 * dx * (1.0f - dy) +
           p21 * (1.0f - dx) * dy +
           p22 * dx * dy;
}

/**
 * 计算数组的统计信息
 * @param data 输入数组
 * @param size 数组大小
 * @param mean 均值输出
 * @param variance 方差输出
 * @param min_val 最小值输出
 * @param max_val 最大值输出
 */
void compute_statistics(float* data, int size, float* mean, float* variance, float* min_val, float* max_val) {
    if (!data || size <= 0) {
        return;
    }
    
    float sum = 0.0f;
    float min_v = data[0];
    float max_v = data[0];
    
    // 计算均值、最小值、最大值
    for (int i = 0; i < size; i++) {
        sum += data[i];
        if (data[i] < min_v) min_v = data[i];
        if (data[i] > max_v) max_v = data[i];
    }
    
    float avg = sum / size;
    
    // 计算方差
    float var_sum = 0.0f;
    for (int i = 0; i < size; i++) {
        float diff = data[i] - avg;
        var_sum += diff * diff;
    }
    
    if (mean) *mean = avg;
    if (variance) *variance = var_sum / size;
    if (min_val) *min_val = min_v;
    if (max_val) *max_val = max_v;
}

