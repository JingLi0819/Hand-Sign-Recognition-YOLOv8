#include <stdio.h>
#include <stdlib.h>
#include <string.h> // for strcmp or other string operations if needed

// --- 假设您项目中的其他模块提供了这些 .h 头文件及其实现 ---
// 如果没有 .h 文件，您需要确保编译器能找到这些函数的声明。
// 这些文件名是根据您的项目列表推断的。
#include "param_init.h"          // 包含加载模型参数的函数声明，例如 load_model_parameters
#include "image_preprocessing.h" // 包含图像预处理的函数声明，例如 preprocess_image
#include "nn_layers.h"           // 包含神经网络核心层推理的函数声明，例如 run_yolov8_network
#include "postprocessing.h"      // 包含后处理的函数声明，例如 get_final_prediction_from_output

/*
 * 手语类别名称映射：
 * a=0, b=1, c=2, ch=3, d=4, e=5, f=6, g=7, h=8, i=9, j=10, k=11,
 * l=12, m=13, n=14, ng=15, o=16, p=17, q=18, r=19, s=20, sh=21,
 * t=22, u=23, v=24, w=25, x=26, y=27, z=28, zh=29, you=30, me=31
 */
char* sign_names[32] = {
    "a", "b", "c", "ch", "d", "e", "f", "g", "h", "i", "j", "k", 
    "l", "m", "n", "ng", "o", "p", "q", "r", "s", "sh", "t", "u", 
    "v", "w", "x", "y", "z", "zh", "you", "me"
};

// 辅助函数：打印识别结果
void print_recognized_sign(int class_id) {
    printf("\n--- 识别结果 ---\n");
    if (class_id >= 0 && class_id < 32) {
        printf("预测类别ID: %d\n", class_id);
        printf("对应手语: %s\n", sign_names[class_id]);
    } else {
        printf("预测类别ID: %d (超出范围，未知手语)\n", class_id);
        printf("对应手语: 未知\n");
    }
    printf("-------------------\n\n");
}


int main() {
    // --- 1. 定义输入和输出 ---
    // 定义要识别的图片路径
    // TODO: !! 替换为客户实际的图片文件路径，例如 "D:/Images/sign_a.jpg" 或 "./data/sign_b.png" !!
    const char* image_path = "path/to/your/input_image.jpg"; 
    
    // 假设这是模型的输入数据结构（例如，一个320*320*3的浮点数组）
    // YOLOv8通常接收浮点型的图像数据 (HWC 或 CHW 格式)
    float input_tensor[320][320][3]; // 假设模型输入尺寸为 320x320，3通道
    
    // 最终识别出的数字结果
    int final_prediction = -1; // 默认值 -1 表示未识别

    printf("========================================\n");
    printf("    YOLOv8 手语识别系统 - C/C++ 版本\n");
    printf("========================================\n");
    printf("准备识别图片: %s\n", image_path);
    printf("----------------------------------------\n\n");


    // --- 2. 加载模型参数 ---
    // 调用您 param_init.c 中的函数来加载模型权重
    // 这个函数会加载模型的权重、偏置等参数到内存中
    // TODO: !! 替换为客户实际的模型权重文件路径，例如 "D:/Models/yolov8s_sign.bin" 或 "./models/weights.dat" !!
    printf("步骤2: 加载模型参数...\n");
    if (load_model_parameters("path/to/your/weights.bin") != 0) { 
        fprintf(stderr, "错误: 无法加载模型参数。请检查路径和文件。\n");
        return 1; // 返回非零值表示程序出错退出
    }
    printf("模型参数加载成功。\n\n");


    // --- 3. 加载并预处理图片 ---
    // 调用您 image_preprocessing.c 中的函数
    // 这个函数应该使用 OpenCV 等库来读取 image_path 的图片，
    // 然后进行必要的缩放（例如到320x320）、归一化（像素值到0-1范围），
    // 并转换为模型期望的数据格式（例如填入 input_tensor）
    printf("步骤3: 预处理图片...\n");
    if (preprocess_image(image_path, input_tensor) != 0) {
        fprintf(stderr, "错误: 无法预处理图片。请检查图片路径和格式。\n");
        // 如果文件不存在或格式不正确，这里应该捕获并返回错误
        return 1;
    }
    printf("图片预处理成功。\n\n");


    // --- 4. 运行神经网络模型 ---
    // 调用您 nn_layers.c 中的核心函数来执行模型推理
    // 这个函数会执行 YOLOv8 模型的各层计算，返回一个包含所有类别概率和边界框的原始输出数组
    // 通常，这个函数会与 OpenCV DNN 模块、ONNX Runtime 或其他推理引擎交互
    printf("步骤4: 运行模型推理 (YOLOv8 Network Inference)...\n");
    float* model_raw_output = run_yolov8_network(input_tensor);
    if (model_raw_output == NULL) {
        fprintf(stderr, "错误: 模型推理失败。可能是内存分配问题或模型执行错误。\n");
        return 1;
    }
    printf("模型推理完成。\n\n");
    

    // --- 5. 后处理，获取最终结果 ---
    // 调用您 postprocessing.c 中的函数来解析模型的原始输出
    // 这包括非极大值抑制（NMS）来筛选最佳边界框，并找到概率最大的那个类别的索引（0-31）
    // 这个函数应该处理 `model_raw_output` 中的边界框和类别分数，并返回最终的预测ID
    printf("步骤5: 后处理并解析结果...\n");
    final_prediction = get_final_prediction_from_output(model_raw_output);
    printf("结果解析完成。\n");


    // --- 6. 打印最终识别的数字和手语名称 ---
    print_recognized_sign(final_prediction);

    // （可选）释放模型输出占用的内存
    // 如果 run_yolov8_network 内部动态分配了 model_raw_output，
    // 并且没有在内部释放，那么这里需要调用 free() 来防止内存泄漏。
    // free(model_raw_output); // 取决于 run_yolov8_network 的实现

    printf("========================================\n");
    printf("    手语识别程序执行完毕。\n");
    printf("========================================\n");

    return 0; // 程序成功执行
}
