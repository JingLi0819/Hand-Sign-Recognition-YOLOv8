#include "nn_layers.h"

// 卷积运算函数实现
void convolution_layer(float* input, float* weight, float* bias, float* output,
                      int in_h, int in_w, int in_channels,
                      int out_channels, int kernel_h, int kernel_w,
                      int stride_h, int stride_w, int padding_h, int padding_w,
                      int out_h, int out_w) {
    // 初始化输出为0
    for (int i = 0; i < out_h * out_w * out_channels; i++) {
        output[i] = 0.0f;
    }
    
    // 执行卷积操作
    for (int oc = 0; oc < out_channels; oc++) {
        for (int oh = 0; oh < out_h; oh++) {
            for (int ow = 0; ow < out_w; ow++) {
                float sum = 0.0f;
                
                // 对每个卷积核位置进行计算
                for (int kh = 0; kh < kernel_h; kh++) {
                    for (int kw = 0; kw < kernel_w; kw++) {
                        // 计算输入特征图对应位置
                        int ih = oh * stride_h - padding_h + kh;
                        int iw = ow * stride_w - padding_w + kw;
                        
                        // 检查边界条件
                        if (ih >= 0 && ih < in_h && iw >= 0 && iw < in_w) {
                            for (int ic = 0; ic < in_channels; ic++) {
                                // 输入特征图索引
                                int input_idx = (ih * in_w + iw) * in_channels + ic;
                                // 权重索引
                                int weight_idx = ((kh * kernel_w + kw) * in_channels + ic) * out_channels + oc;
                                
                                sum += input[input_idx] * weight[weight_idx];
                            }
                        }
                    }
                }
                
                // 添加偏置并存储结果
                int output_idx = (oh * out_w + ow) * out_channels + oc;
                output[output_idx] = sum + bias[oc];
            }
        }
    }
}

// 批量归一化函数实现
void batch_norm_layer(float* input, float* output,
                     float* mean, float* variance,
                     float* gamma, float* beta,
                     int height, int width, int channels,
                     float epsilon) {
    int size = height * width;
    
    for (int c = 0; c < channels; c++) {
        float std_dev = sqrtf(variance[c] + epsilon);
        
        for (int h = 0; h < height; h++) {
            for (int w = 0; w < width; w++) {
                int idx = (h * width + w) * channels + c;
                // 归一化公式: gamma * (x - mean) / sqrt(variance + epsilon) + beta
                output[idx] = gamma[c] * ((input[idx] - mean[c]) / std_dev) + beta[c];
            }
        }
    }
}

// SiLU激活函数实现 (Sigmoid Linear Unit)
void silu_activation_layer(float* input, float* output, int size) {
    for (int i = 0; i < size; i++) {
        // SiLU(x) = x * sigmoid(x)
        float sigmoid_val = 1.0f / (1.0f + expf(-input[i]));
        output[i] = input[i] * sigmoid_val;
    }
}

// 最大池化函数实现
void max_pooling_layer(float* input, float* output,
                      int in_h, int in_w, int channels,
                      int kernel_h, int kernel_w,
                      int stride_h, int stride_w,
                      int out_h, int out_w) {
    // 对每个输出位置进行计算
    for (int c = 0; c < channels; c++) {
        for (int oh = 0; oh < out_h; oh++) {
            for (int ow = 0; ow < out_w; ow++) {
                float max_val = -INFINITY;
                
                // 在池化窗口内寻找最大值
                for (int kh = 0; kh < kernel_h; kh++) {
                    for (int kw = 0; kw < kernel_w; kw++) {
                        int ih = oh * stride_h + kh;
                        int iw = ow * stride_w + kw;
                        
                        // 检查边界条件
                        if (ih < in_h && iw < in_w) {
                            int input_idx = (ih * in_w + iw) * channels + c;
                            max_val = fmaxf(max_val, input[input_idx]);
                        }
                    }
                }
                
                // 存储最大值到输出
                int output_idx = (oh * out_w + ow) * channels + c;
                output[output_idx] = max_val;
            }
        }
    }
}

// 上采样函数实现（最近邻插值）
void upsample_layer(float* input, float* output,
                   int in_h, int in_w, int channels,
                   int scale_factor,
                   int out_h, int out_w) {
    for (int c = 0; c < channels; c++) {
        for (int oh = 0; oh < out_h; oh++) {
            for (int ow = 0; ow < out_w; ow++) {
                // 计算对应的输入位置（向下取整）
                int ih = oh / scale_factor;
                int iw = ow / scale_factor;
                
                // 确保在输入范围内
                ih = (ih < in_h) ? ih : in_h - 1;
                iw = (iw < in_w) ? iw : in_w - 1;
                
                // 复制最近的像素值
                int input_idx = (ih * in_w + iw) * channels + c;
                int output_idx = (oh * out_w + ow) * channels + c;
                output[output_idx] = input[input_idx];
            }
        }
    }
}

// 元素级相加函数实现
void elementwise_add_layer(float* input1, float* input2, float* output, int size) {
    for (int i = 0; i < size; i++) {
        output[i] = input1[i] + input2[i];
    }
}

// 全局平均池化函数实现
void global_average_pooling_layer(float* input, float* output,
                                int height, int width, int channels) {
    int size = height * width;
    
    // 初始化输出为0
    for (int c = 0; c < channels; c++) {
        output[c] = 0.0f;
    }
    
    // 对每个通道计算平均值
    for (int c = 0; c < channels; c++) {
        for (int h = 0; h < height; h++) {
            for (int w = 0; w < width; w++) {
                int idx = (h * width + w) * channels + c;
                output[c] += input[idx];
            }
        }
        // 计算平均值
        output[c] /= size;
    }
}