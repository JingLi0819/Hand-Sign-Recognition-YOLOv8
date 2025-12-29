#ifndef NN_LAYERS_H
#define NN_LAYERS_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "yolo_params.h"

// 卷积运算函数
// input: 输入特征图，shape为[in_h][in_w][in_channels]
// weight: 卷积核权重，shape为[kernel_h][kernel_w][in_channels][out_channels]
// bias: 偏置项，shape为[out_channels]
// output: 输出特征图，shape为[out_h][out_w][out_channels]
// in_h, in_w: 输入特征图的高和宽
// in_channels: 输入特征图的通道数
// out_channels: 输出特征图的通道数
// kernel_h, kernel_w: 卷积核的高和宽
// stride_h, stride_w: 卷积步长
// padding_h, padding_w: 填充大小
// out_h, out_w: 输出特征图的高和宽
void convolution_layer(float* input, float* weight, float* bias, float* output,
                      int in_h, int in_w, int in_channels,
                      int out_channels, int kernel_h, int kernel_w,
                      int stride_h, int stride_w, int padding_h, int padding_w,
                      int out_h, int out_w);

// 批量归一化函数
// input: 输入特征图，shape为[height][width][channels]
// output: 输出特征图，shape为[height][width][channels]
// mean: 均值参数，shape为[channels]
// variance: 方差参数，shape为[channels]
// gamma: 缩放参数，shape为[channels]
// beta: 偏移参数，shape为[channels]
// height, width: 特征图的高和宽
// channels: 特征图的通道数
// epsilon: 数值稳定性常数，防止除零
void batch_norm_layer(float* input, float* output,
                     float* mean, float* variance,
                     float* gamma, float* beta,
                     int height, int width, int channels,
                     float epsilon);

// SiLU激活函数 (Sigmoid Linear Unit)
// input: 输入特征图，shape为[size]
// output: 输出特征图，shape为[size]
// size: 特征图的元素总数
void silu_activation_layer(float* input, float* output, int size);

// 最大池化函数
// input: 输入特征图，shape为[in_h][in_w][channels]
// output: 输出特征图，shape为[out_h][out_w][channels]
// in_h, in_w: 输入特征图的高和宽
// channels: 特征图的通道数
// kernel_h, kernel_w: 池化核的高和宽
// stride_h, stride_w: 池化步长
// out_h, out_w: 输出特征图的高和宽
void max_pooling_layer(float* input, float* output,
                      int in_h, int in_w, int channels,
                      int kernel_h, int kernel_w,
                      int stride_h, int stride_w,
                      int out_h, int out_w);

// 上采样函数（最近邻插值）
// input: 输入特征图，shape为[in_h][in_w][channels]
// output: 输出特征图，shape为[out_h][out_w][channels]
// in_h, in_w: 输入特征图的高和宽
// channels: 特征图的通道数
// scale_factor: 放大倍数
// out_h, out_w: 输出特征图的高和宽
void upsample_layer(float* input, float* output,
                   int in_h, int in_w, int channels,
                   int scale_factor,
                   int out_h, int out_w);

// 元素级相加函数
// input1, input2: 两个输入特征图，shape均为[height][width][channels]
// output: 输出特征图，shape为[height][width][channels]
// size: 特征图的元素总数
void elementwise_add_layer(float* input1, float* input2, float* output, int size);

// 全局平均池化函数
// input: 输入特征图，shape为[height][width][channels]
// output: 输出一维数组，shape为[channels]
// height, width: 特征图的高和宽
// channels: 特征图的通道数
void global_average_pooling_layer(float* input, float* output,
                                int height, int width, int channels);

#endif // NN_LAYERS_H