#include "yolo_engine.h"
#include "nn_layers.h"
#include <string.h>

// YOLO神经网络推理核心实现

/**
 * 改进的卷积+批归一化+SiLU层
 * @param layer 层参数
 * @param input 输入张量
 * @param output 输出张量
 * @return 0表示成功，负数表示错误
 */
int conv_bn_silu_forward(conv_bn_silu_t* layer, tensor_t* input, tensor_t* output) {
    if (!layer || !input || !output || !input->data || !output->data) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 计算输出尺寸
    int out_h = (input->height + 2 * layer->padding - layer->kernel_size) / layer->stride + 1;
    int out_w = (input->width + 2 * layer->padding - layer->kernel_size) / layer->stride + 1;
    
    // 创建临时张量用于卷积输出
    tensor_t conv_output;
    int result = tensor_create(&conv_output, out_h, out_w, layer->out_channels);
    if (result != YOLO_SUCCESS) {
        return result;
    }
    
    // 1. 卷积运算
    convolution_layer(input->data, layer->weight, layer->bias, conv_output.data,
                     input->height, input->width, input->channels,
                     layer->out_channels, layer->kernel_size, layer->kernel_size,
                     layer->stride, layer->stride, layer->padding, layer->padding,
                     out_h, out_w);
    
    // 2. 批归一化
    batch_norm_layer(conv_output.data, output->data,
                    layer->bn_mean, layer->bn_var,
                    layer->bn_gamma, layer->bn_beta,
                    out_h, out_w, layer->out_channels,
                    1e-5f);
    
    // 3. SiLU激活函数
    int total_size = out_h * out_w * layer->out_channels;
    silu_activation_layer(output->data, output->data, total_size);
    
    // 更新输出张量尺寸
    output->height = out_h;
    output->width = out_w;
    output->channels = layer->out_channels;
    
    // 清理临时张量
    tensor_destroy(&conv_output);
    
    return YOLO_SUCCESS;
}

/**
 * Bottleneck块实现
 * @param block Bottleneck参数
 * @param input 输入张量
 * @param output 输出张量
 * @param pool 内存池
 * @return 0表示成功，负数表示错误
 */
int bottleneck_forward(bottleneck_t* block, tensor_t* input, tensor_t* output, memory_pool_t* pool) {
    if (!block || !input || !output || !pool) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 获取工作缓冲区
    float* buffer1 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer2 = memory_pool_get_buffer(pool);
    
    // 创建中间张量
    tensor_t temp1, temp2;
    temp1.height = input->height;
    temp1.width = input->width;
    temp1.channels = block->cv1.out_channels;
    temp1.data = buffer1;
    
    temp2.height = input->height;
    temp2.width = input->width;
    temp2.channels = block->cv2.out_channels;
    temp2.data = buffer2;
    
    // 第一个1x1卷积
    int result = conv_bn_silu_forward(&block->cv1, input, &temp1);
    if (result != YOLO_SUCCESS) {
        return result;
    }
    
    // 第二个3x3卷积
    result = conv_bn_silu_forward(&block->cv2, &temp1, &temp2);
    if (result != YOLO_SUCCESS) {
        return result;
    }
    
    // 残差连接（如果启用且通道数匹配）
    if (block->shortcut && input->channels == output->channels) {
        int total_size = input->height * input->width * input->channels;
        elementwise_add_layer(input->data, temp2.data, output->data, total_size);
    } else {
        // 直接复制结果
        int total_size = temp2.height * temp2.width * temp2.channels;
        memcpy(output->data, temp2.data, total_size * sizeof(float));
    }
    
    // 更新输出张量尺寸
    output->height = temp2.height;
    output->width = temp2.width;
    output->channels = temp2.channels;
    
    return YOLO_SUCCESS;
}

/**
 * C2f模块实现（YOLOv8特有）
 * @param module C2f模块参数
 * @param input 输入张量
 * @param output 输出张量
 * @param pool 内存池
 * @return 0表示成功，负数表示错误
 */
int c2f_forward(c2f_module_t* module, tensor_t* input, tensor_t* output, memory_pool_t* pool) {
    if (!module || !input || !output || !pool) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 获取工作缓冲区
    float* buffer1 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer2 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer3 = memory_pool_get_buffer(pool);
    
    // 创建中间张量
    tensor_t cv1_out, bottleneck_out, concat_input;
    
    cv1_out.height = input->height;
    cv1_out.width = input->width;
    cv1_out.channels = module->cv1.out_channels;
    cv1_out.data = buffer1;
    
    bottleneck_out.height = input->height;
    bottleneck_out.width = input->width;
    bottleneck_out.channels = module->cv1.out_channels / 2;  // 假设分割通道
    bottleneck_out.data = buffer2;
    
    concat_input.height = input->height;
    concat_input.width = input->width;
    concat_input.channels = module->cv2.in_channels;
    concat_input.data = buffer3;
    
    // 第一个1x1卷积
    int result = conv_bn_silu_forward(&module->cv1, input, &cv1_out);
    if (result != YOLO_SUCCESS) {
        return result;
    }
    
    // 分割特征图为两部分
    int split_channels = cv1_out.channels / 2;
    int pixels_per_channel = cv1_out.height * cv1_out.width;
    
    // 第一部分直接用于后续连接
    float* part1 = cv1_out.data;
    
    // 第二部分通过Bottleneck块
    tensor_t part2_input;
    part2_input.height = cv1_out.height;
    part2_input.width = cv1_out.width;
    part2_input.channels = split_channels;
    part2_input.data = cv1_out.data + split_channels * pixels_per_channel;
    
    // 通过多个Bottleneck块
    tensor_t* current_input = &part2_input;
    tensor_t* current_output = &bottleneck_out;
    
    for (int i = 0; i < module->num_bottlenecks; i++) {
        result = bottleneck_forward(&module->bottlenecks[i], current_input, current_output, pool);
        if (result != YOLO_SUCCESS) {
            return result;
        }
        
        // 交换输入输出指针
        tensor_t* temp = current_input;
        current_input = current_output;
        current_output = temp;
    }
    
    // 连接特征图
    int concat_offset = 0;
    
    // 复制第一部分
    memcpy(concat_input.data + concat_offset, part1, split_channels * pixels_per_channel * sizeof(float));
    concat_offset += split_channels * pixels_per_channel;
    
    // 复制Bottleneck输出
    int bottleneck_size = current_input->channels * pixels_per_channel;
    memcpy(concat_input.data + concat_offset, current_input->data, bottleneck_size * sizeof(float));
    
    // 第二个1x1卷积
    result = conv_bn_silu_forward(&module->cv2, &concat_input, output);
    if (result != YOLO_SUCCESS) {
        return result;
    }
    
    return YOLO_SUCCESS;
}

/**
 * SPPF模块实现（空间金字塔池化融合）
 * @param module SPPF模块参数
 * @param input 输入张量
 * @param output 输出张量
 * @param pool 内存池
 * @return 0表示成功，负数表示错误
 */
int sppf_forward(sppf_module_t* module, tensor_t* input, tensor_t* output, memory_pool_t* pool) {
    if (!module || !input || !output || !pool) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 获取工作缓冲区
    float* buffer1 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer2 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer3 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer4 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer5 = memory_pool_get_buffer(pool);
    
    // 创建中间张量
    tensor_t cv1_out, pool1_out, pool2_out, pool3_out, concat_input;
    
    cv1_out.height = input->height;
    cv1_out.width = input->width;
    cv1_out.channels = module->cv1.out_channels;
    cv1_out.data = buffer1;
    
    // 第一个1x1卷积
    int result = conv_bn_silu_forward(&module->cv1, input, &cv1_out);
    if (result != YOLO_SUCCESS) {
        return result;
    }
    
    // 三个连续的最大池化
    pool1_out.height = cv1_out.height;
    pool1_out.width = cv1_out.width;
    pool1_out.channels = cv1_out.channels;
    pool1_out.data = buffer2;
    
    max_pooling_layer(cv1_out.data, pool1_out.data,
                     cv1_out.height, cv1_out.width, cv1_out.channels,
                     module->pool_size, module->pool_size,
                     1, 1,  // stride = 1
                     cv1_out.height, cv1_out.width);
    
    pool2_out.height = pool1_out.height;
    pool2_out.width = pool1_out.width;
    pool2_out.channels = pool1_out.channels;
    pool2_out.data = buffer3;
    
    max_pooling_layer(pool1_out.data, pool2_out.data,
                     pool1_out.height, pool1_out.width, pool1_out.channels,
                     module->pool_size, module->pool_size,
                     1, 1,
                     pool1_out.height, pool1_out.width);
    
    pool3_out.height = pool2_out.height;
    pool3_out.width = pool2_out.width;
    pool3_out.channels = pool2_out.channels;
    pool3_out.data = buffer4;
    
    max_pooling_layer(pool2_out.data, pool3_out.data,
                     pool2_out.height, pool2_out.width, pool2_out.channels,
                     module->pool_size, module->pool_size,
                     1, 1,
                     pool2_out.height, pool2_out.width);
    
    // 连接所有特征图 [cv1_out, pool1_out, pool2_out, pool3_out]
    concat_input.height = cv1_out.height;
    concat_input.width = cv1_out.width;
    concat_input.channels = cv1_out.channels * 4;  // 四个特征图连接
    concat_input.data = buffer5;
    
    int pixels_per_channel = cv1_out.height * cv1_out.width;
    int channel_size = pixels_per_channel * sizeof(float);
    int offset = 0;
    
    // 复制cv1输出
    memcpy(concat_input.data + offset, cv1_out.data, cv1_out.channels * channel_size);
    offset += cv1_out.channels * pixels_per_channel;
    
    // 复制pool1输出
    memcpy(concat_input.data + offset, pool1_out.data, pool1_out.channels * channel_size);
    offset += pool1_out.channels * pixels_per_channel;
    
    // 复制pool2输出
    memcpy(concat_input.data + offset, pool2_out.data, pool2_out.channels * channel_size);
    offset += pool2_out.channels * pixels_per_channel;
    
    // 复制pool3输出
    memcpy(concat_input.data + offset, pool3_out.data, pool3_out.channels * channel_size);
    
    // 第二个1x1卷积
    result = conv_bn_silu_forward(&module->cv2, &concat_input, output);
    if (result != YOLO_SUCCESS) {
        return result;
    }
    
    return YOLO_SUCCESS;
}

/**
 * YOLOv8骨干网络前向推理
 * @param backbone 骨干网络参数
 * @param input 输入张量
 * @param output 输出张量
 * @param pool 内存池
 * @return 0表示成功，负数表示错误
 */
int backbone_forward(yolo_backbone_t* backbone, tensor_t* input, tensor_t* output, memory_pool_t* pool) {
    if (!backbone || !input || !output || !pool) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    int result;
    tensor_t current_input = *input;
    
    // 获取工作缓冲区
    float* buffer1 = memory_pool_get_buffer(pool);
    memory_pool_switch_buffer(pool);
    float* buffer2 = memory_pool_get_buffer(pool);
    
    tensor_t temp1, temp2;
    temp1.data = buffer1;
    temp2.data = buffer2;
    
    // Stage 1: 320x320x3 -> 160x160x16
    printf("Stage 1: Conv1\n");
    result = conv_bn_silu_forward(&backbone->conv1, &current_input, &temp1);
    if (result != YOLO_SUCCESS) return result;
    current_input = temp1;
    
    // Stage 2: 160x160x16 -> 80x80x32
    printf("Stage 2: Conv2\n");
    result = conv_bn_silu_forward(&backbone->conv2, &current_input, &temp2);
    if (result != YOLO_SUCCESS) return result;
    
    printf("Stage 2: C2f1\n");
    result = c2f_forward(&backbone->c2f1, &temp2, &temp1, pool);
    if (result != YOLO_SUCCESS) return result;
    current_input = temp1;
    
    // Stage 3: 80x80x32 -> 40x40x64
    printf("Stage 3: Conv3\n");
    result = conv_bn_silu_forward(&backbone->conv3, &current_input, &temp2);
    if (result != YOLO_SUCCESS) return result;
    
    printf("Stage 3: C2f2\n");
    result = c2f_forward(&backbone->c2f2, &temp2, &temp1, pool);
    if (result != YOLO_SUCCESS) return result;
    current_input = temp1;
    
    // Stage 4: 40x40x64 -> 20x20x128
    printf("Stage 4: Conv4\n");
    result = conv_bn_silu_forward(&backbone->conv4, &current_input, &temp2);
    if (result != YOLO_SUCCESS) return result;
    
    printf("Stage 4: C2f3\n");
    result = c2f_forward(&backbone->c2f3, &temp2, &temp1, pool);
    if (result != YOLO_SUCCESS) return result;
    current_input = temp1;
    
    // Stage 5: 20x20x128 -> 10x10x256
    printf("Stage 5: Conv5\n");
    result = conv_bn_silu_forward(&backbone->conv5, &current_input, &temp2);
    if (result != YOLO_SUCCESS) return result;
    
    printf("Stage 5: C2f4\n");
    result = c2f_forward(&backbone->c2f4, &temp2, &temp1, pool);
    if (result != YOLO_SUCCESS) return result;
    
    printf("Stage 5: SPPF\n");
    result = sppf_forward(&backbone->sppf, &temp1, output, pool);
    if (result != YOLO_SUCCESS) return result;
    
    printf("Backbone forward completed\n");
    return YOLO_SUCCESS;
}

/**
 * 分类头前向推理
 * @param head 分类头参数
 * @param input 输入张量
 * @param output 输出数组（32个类别的logits）
 * @return 0表示成功，负数表示错误
 */
int classification_head_forward(classification_head_t* head, tensor_t* input, float* output) {
    if (!head || !input || !output || !input->data || !head->fc_weight || !head->fc_bias) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 全局平均池化
    float global_features[256];  // 假设输入通道数为256
    global_average_pooling_layer(input->data, global_features,
                                input->height, input->width, input->channels);
    
    // 全连接层: 256 -> 32
    for (int i = 0; i < 32; i++) {
        float sum = head->fc_bias[i];
        for (int j = 0; j < 256; j++) {
            sum += global_features[j] * head->fc_weight[j * 32 + i];
        }
        output[i] = sum;
    }
    
    return YOLO_SUCCESS;
}

