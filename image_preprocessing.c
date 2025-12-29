#include "yolo_engine.h"
#include <string.h>

// 图像预处理函数实现

/**
 * 将RGB图像数据转换为浮点数并归一化到[0,1]范围
 * @param input_data 输入的RGB图像数据 (unsigned char, 0-255)
 * @param output_tensor 输出的浮点张量
 * @return 0表示成功，负数表示错误
 */
int preprocess_image(unsigned char* input_data, tensor_t* output_tensor) {
    if (!input_data || !output_tensor || !output_tensor->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    int total_pixels = output_tensor->height * output_tensor->width * output_tensor->channels;
    
    // RGB转浮点并归一化 [0,255] -> [0,1]
    for (int i = 0; i < total_pixels; i++) {
        output_tensor->data[i] = (float)input_data[i] / 255.0f;
    }
    
    return YOLO_SUCCESS;
}

/**
 * 图像归一化 - 使用ImageNet标准均值和标准差
 * @param tensor 输入输出张量
 * @return 0表示成功，负数表示错误
 */
int normalize_image(tensor_t* tensor) {
    if (!tensor || !tensor->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // ImageNet标准化参数
    float mean[3] = {0.485f, 0.456f, 0.406f};  // RGB通道均值
    float std[3] = {0.229f, 0.224f, 0.225f};   // RGB通道标准差
    
    int pixels_per_channel = tensor->height * tensor->width;
    
    // 对每个通道进行标准化: (x - mean) / std
    for (int c = 0; c < tensor->channels; c++) {
        for (int i = 0; i < pixels_per_channel; i++) {
            int idx = i * tensor->channels + c;
            tensor->data[idx] = (tensor->data[idx] - mean[c]) / std[c];
        }
    }
    
    return YOLO_SUCCESS;
}

/**
 * 图像缩放 - 双线性插值
 * @param input 输入张量
 * @param output 输出张量
 * @param target_width 目标宽度
 * @param target_height 目标高度
 * @return 0表示成功，负数表示错误
 */
int resize_image_bilinear(tensor_t* input, tensor_t* output, int target_width, int target_height) {
    if (!input || !output || !input->data || !output->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    float x_ratio = (float)input->width / target_width;
    float y_ratio = (float)input->height / target_height;
    
    for (int y = 0; y < target_height; y++) {
        for (int x = 0; x < target_width; x++) {
            // 计算在原图中的对应位置
            float src_x = x * x_ratio;
            float src_y = y * y_ratio;
            
            // 获取四个邻近像素的坐标
            int x1 = (int)src_x;
            int y1 = (int)src_y;
            int x2 = x1 + 1;
            int y2 = y1 + 1;
            
            // 边界检查
            x2 = (x2 < input->width) ? x2 : input->width - 1;
            y2 = (y2 < input->height) ? y2 : input->height - 1;
            
            // 计算插值权重
            float dx = src_x - x1;
            float dy = src_y - y1;
            
            // 对每个通道进行双线性插值
            for (int c = 0; c < input->channels; c++) {
                // 获取四个邻近像素值
                float p11 = input->data[(y1 * input->width + x1) * input->channels + c];
                float p12 = input->data[(y1 * input->width + x2) * input->channels + c];
                float p21 = input->data[(y2 * input->width + x1) * input->channels + c];
                float p22 = input->data[(y2 * input->width + x2) * input->channels + c];
                
                // 双线性插值计算
                float interpolated = p11 * (1 - dx) * (1 - dy) +
                                   p12 * dx * (1 - dy) +
                                   p21 * (1 - dx) * dy +
                                   p22 * dx * dy;
                
                // 存储结果
                output->data[(y * target_width + x) * output->channels + c] = interpolated;
            }
        }
    }
    
    // 更新输出张量的尺寸
    output->width = target_width;
    output->height = target_height;
    
    return YOLO_SUCCESS;
}

/**
 * 图像缩放 - 最近邻插值（更快但质量较低）
 * @param input 输入张量
 * @param output 输出张量
 * @param target_width 目标宽度
 * @param target_height 目标高度
 * @return 0表示成功，负数表示错误
 */
int resize_image_nearest(tensor_t* input, tensor_t* output, int target_width, int target_height) {
    if (!input || !output || !input->data || !output->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    float x_ratio = (float)input->width / target_width;
    float y_ratio = (float)input->height / target_height;
    
    for (int y = 0; y < target_height; y++) {
        for (int x = 0; x < target_width; x++) {
            // 计算在原图中的最近邻位置
            int src_x = (int)(x * x_ratio + 0.5f);
            int src_y = (int)(y * y_ratio + 0.5f);
            
            // 边界检查
            src_x = (src_x < input->width) ? src_x : input->width - 1;
            src_y = (src_y < input->height) ? src_y : input->height - 1;
            
            // 复制像素值
            for (int c = 0; c < input->channels; c++) {
                int src_idx = (src_y * input->width + src_x) * input->channels + c;
                int dst_idx = (y * target_width + x) * output->channels + c;
                output->data[dst_idx] = input->data[src_idx];
            }
        }
    }
    
    // 更新输出张量的尺寸
    output->width = target_width;
    output->height = target_height;
    
    return YOLO_SUCCESS;
}

/**
 * 中心裁剪图像
 * @param input 输入张量
 * @param output 输出张量
 * @param target_width 目标宽度
 * @param target_height 目标高度
 * @return 0表示成功，负数表示错误
 */
int center_crop_image(tensor_t* input, tensor_t* output, int target_width, int target_height) {
    if (!input || !output || !input->data || !output->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    if (target_width > input->width || target_height > input->height) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 计算裁剪起始位置（中心对齐）
    int start_x = (input->width - target_width) / 2;
    int start_y = (input->height - target_height) / 2;
    
    // 执行裁剪
    for (int y = 0; y < target_height; y++) {
        for (int x = 0; x < target_width; x++) {
            for (int c = 0; c < input->channels; c++) {
                int src_idx = ((start_y + y) * input->width + (start_x + x)) * input->channels + c;
                int dst_idx = (y * target_width + x) * output->channels + c;
                output->data[dst_idx] = input->data[src_idx];
            }
        }
    }
    
    // 更新输出张量的尺寸
    output->width = target_width;
    output->height = target_height;
    
    return YOLO_SUCCESS;
}

/**
 * 保持宽高比的缩放和填充
 * @param input 输入张量
 * @param output 输出张量
 * @param target_width 目标宽度
 * @param target_height 目标高度
 * @param fill_value 填充值
 * @return 0表示成功，负数表示错误
 */
int resize_with_padding(tensor_t* input, tensor_t* output, int target_width, int target_height, float fill_value) {
    if (!input || !output || !input->data || !output->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 计算缩放比例，保持宽高比
    float scale_x = (float)target_width / input->width;
    float scale_y = (float)target_height / input->height;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;
    
    int new_width = (int)(input->width * scale);
    int new_height = (int)(input->height * scale);
    
    // 创建临时张量用于缩放
    tensor_t temp_tensor;
    temp_tensor.width = new_width;
    temp_tensor.height = new_height;
    temp_tensor.channels = input->channels;
    temp_tensor.data = (float*)malloc(new_width * new_height * input->channels * sizeof(float));
    
    if (!temp_tensor.data) {
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 先缩放到新尺寸
    int result = resize_image_bilinear(input, &temp_tensor, new_width, new_height);
    if (result != YOLO_SUCCESS) {
        free(temp_tensor.data);
        return result;
    }
    
    // 初始化输出张量为填充值
    int total_size = target_width * target_height * output->channels;
    for (int i = 0; i < total_size; i++) {
        output->data[i] = fill_value;
    }
    
    // 计算居中位置
    int offset_x = (target_width - new_width) / 2;
    int offset_y = (target_height - new_height) / 2;
    
    // 将缩放后的图像复制到输出张量的中心位置
    for (int y = 0; y < new_height; y++) {
        for (int x = 0; x < new_width; x++) {
            for (int c = 0; c < input->channels; c++) {
                int src_idx = (y * new_width + x) * input->channels + c;
                int dst_idx = ((offset_y + y) * target_width + (offset_x + x)) * output->channels + c;
                output->data[dst_idx] = temp_tensor.data[src_idx];
            }
        }
    }
    
    // 更新输出张量的尺寸
    output->width = target_width;
    output->height = target_height;
    
    // 清理临时张量
    free(temp_tensor.data);
    
    return YOLO_SUCCESS;
}

/**
 * RGB到BGR转换
 * @param tensor 输入输出张量
 * @return 0表示成功，负数表示错误
 */
int rgb_to_bgr(tensor_t* tensor) {
    if (!tensor || !tensor->data || tensor->channels != 3) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    int total_pixels = tensor->height * tensor->width;
    
    // 交换R和B通道
    for (int i = 0; i < total_pixels; i++) {
        int base_idx = i * 3;
        float temp = tensor->data[base_idx];     // R
        tensor->data[base_idx] = tensor->data[base_idx + 2];  // R = B
        tensor->data[base_idx + 2] = temp;       // B = R
        // G通道保持不变
    }
    
    return YOLO_SUCCESS;
}

/**
 * 完整的预处理流水线
 * @param input_data 输入的原始图像数据
 * @param input_width 输入图像宽度
 * @param input_height 输入图像高度
 * @param output_tensor 输出张量（已分配内存）
 * @return 0表示成功，负数表示错误
 */
int preprocess_pipeline(unsigned char* input_data, int input_width, int input_height, tensor_t* output_tensor) {
    if (!input_data || !output_tensor || !output_tensor->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    int result;
    
    // 创建输入张量
    tensor_t input_tensor;
    input_tensor.width = input_width;
    input_tensor.height = input_height;
    input_tensor.channels = 3;
    input_tensor.data = (float*)malloc(input_width * input_height * 3 * sizeof(float));
    
    if (!input_tensor.data) {
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 步骤1: 转换为浮点数并归一化
    result = preprocess_image(input_data, &input_tensor);
    if (result != YOLO_SUCCESS) {
        free(input_tensor.data);
        return result;
    }
    
    // 步骤2: 缩放到目标尺寸（保持宽高比并填充）
    result = resize_with_padding(&input_tensor, output_tensor, 320, 320, 0.5f);
    if (result != YOLO_SUCCESS) {
        free(input_tensor.data);
        return result;
    }
    
    // 步骤3: 标准化
    result = normalize_image(output_tensor);
    if (result != YOLO_SUCCESS) {
        free(input_tensor.data);
        return result;
    }
    
    // 清理临时张量
    free(input_tensor.data);
    
    return YOLO_SUCCESS;
}

