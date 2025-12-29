#include "yolo_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// FPGA相关头文件（如果在实际FPGA环境中）
#ifdef FPGA_PLATFORM
#include "xil_io.h"
#include "xparameters.h"
#include "xil_types.h"
#include "xil_cache.h"
#include "sleep.h"
#endif

// 硬件配置定义
#define VDMA_BASEADDR   	0x43C10000  // 根据实际硬件配置
#define VDMA_FRAME0     	0x02000000
#define AXI_LITE_BASEADDR	0x43C00000

#define STRIDE          1024
#define HSIZE           1024
#define VSIZE           720

// 全局变量
static yolo_engine_t g_yolo_engine;
static int g_engine_initialized = 0;

/**
 * 初始化硬件平台
 */
void init_hardware_platform(void) {
#ifdef FPGA_PLATFORM
    printf("Initializing FPGA hardware platform...\n");
    
    // VDMA写通道配置
    Xil_Out32(VDMA_BASEADDR+0x30, 0x1);
    Xil_Out32(VDMA_BASEADDR+0xAC, VDMA_FRAME0);
    Xil_Out32(VDMA_BASEADDR+0xA8, STRIDE*2);
    Xil_Out32(VDMA_BASEADDR+0xA4, HSIZE*2);
    Xil_Out32(VDMA_BASEADDR+0xA0, VSIZE);
    
    // VDMA读通道配置
    Xil_Out32(VDMA_BASEADDR, 0x1);
    Xil_Out32(VDMA_BASEADDR+0x5c, VDMA_FRAME0);
    Xil_Out32(VDMA_BASEADDR+0x58, STRIDE*2);
    Xil_Out32(VDMA_BASEADDR+0x54, HSIZE*2);
    Xil_Out32(VDMA_BASEADDR+0x50, VSIZE);
    
    printf("FPGA hardware platform initialized\n");
#else
    printf("Running on simulation platform\n");
#endif
}

/**
 * 创建测试图像数据
 * @param width 图像宽度
 * @param height 图像高度
 * @param pattern 图案类型
 * @return 图像数据指针
 */
unsigned char* create_test_image(int width, int height, int pattern) {
    int size = width * height * 3;  // RGB
    unsigned char* image = (unsigned char*)malloc(size);
    
    if (!image) {
        return NULL;
    }
    
    switch (pattern) {
        case 0: // 纯色图像
            memset(image, 128, size);
            break;
            
        case 1: // 渐变图像
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    int idx = (y * width + x) * 3;
                    image[idx] = (unsigned char)(x * 255 / width);     // R
                    image[idx + 1] = (unsigned char)(y * 255 / height); // G
                    image[idx + 2] = 128;                               // B
                }
            }
            break;
            
        case 2: // 棋盘图案
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    int idx = (y * width + x) * 3;
                    int checker = ((x / 32) + (y / 32)) % 2;
                    unsigned char value = checker ? 255 : 0;
                    image[idx] = value;     // R
                    image[idx + 1] = value; // G
                    image[idx + 2] = value; // B
                }
            }
            break;
            
        case 3: // 随机噪声
            srand(time(NULL));
            for (int i = 0; i < size; i++) {
                image[i] = rand() % 256;
            }
            break;
            
        default: // 中心亮点
            memset(image, 64, size);
            int center_x = width / 2;
            int center_y = height / 2;
            int radius = 50;
            
            for (int y = center_y - radius; y < center_y + radius; y++) {
                for (int x = center_x - radius; x < center_x + radius; x++) {
                    if (x >= 0 && x < width && y >= 0 && y < height) {
                        int dx = x - center_x;
                        int dy = y - center_y;
                        if (dx*dx + dy*dy < radius*radius) {
                            int idx = (y * width + x) * 3;
                            image[idx] = 255;     // R
                            image[idx + 1] = 255; // G
                            image[idx + 2] = 255; // B
                        }
                    }
                }
            }
            break;
    }
    
    return image;
}

/**
 * 运行单次推理测试
 * @param pattern 测试图案类型
 * @return 0表示成功，负数表示错误
 */
int run_single_inference_test(int pattern) {
    printf("\n=== Single Inference Test (Pattern %d) ===\n", pattern);
    
    // 创建测试图像
    unsigned char* test_image = create_test_image(320, 320, pattern);
    if (!test_image) {
        printf("Failed to create test image\n");
        return -1;
    }
    
    // 执行推理
    int result_class;
    clock_t start_time = clock();
    
    int result = yolo_engine_inference(&g_yolo_engine, test_image, &result_class);
    
    clock_t end_time = clock();
    double inference_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
    
    if (result == YOLO_SUCCESS) {
        printf("Inference successful!\n");
        printf("Predicted class: %d\n", result_class);
        printf("Inference time: %.3f seconds\n", inference_time);
        
        // 映射到手语字符
        char sign_string[16];
        if (map_class_to_sign(result_class, sign_string, sizeof(sign_string)) == YOLO_SUCCESS) {
            printf("Predicted sign: %s\n", sign_string);
        }
    } else {
        printf("Inference failed with error code: %d\n", result);
    }
    
    // 清理
    free(test_image);
    
    return result;
}

/**
 * 运行批量推理测试
 * @return 0表示成功，负数表示错误
 */
int run_batch_inference_test(void) {
    printf("\n=== Batch Inference Test ===\n");
    
    const int batch_size = 5;
    unsigned char* image_batch[batch_size];
    int results[batch_size];
    
    // 创建测试图像批次
    for (int i = 0; i < batch_size; i++) {
        image_batch[i] = create_test_image(320, 320, i % 4);
        if (!image_batch[i]) {
            printf("Failed to create test image %d\n", i);
            // 清理已创建的图像
            for (int j = 0; j < i; j++) {
                free(image_batch[j]);
            }
            return -1;
        }
    }
    
    // 执行批量推理
    clock_t start_time = clock();
    
    int result = yolo_engine_batch_inference(&g_yolo_engine, image_batch, batch_size, results);
    
    clock_t end_time = clock();
    double total_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
    
    printf("Batch inference completed\n");
    printf("Total time: %.3f seconds\n", total_time);
    printf("Average time per image: %.3f seconds\n", total_time / batch_size);
    
    // 打印结果
    for (int i = 0; i < batch_size; i++) {
        printf("Image %d: class %d\n", i + 1, results[i]);
    }
    
    // 清理
    for (int i = 0; i < batch_size; i++) {
        free(image_batch[i]);
    }
    
    return result;
}

/**
 * 运行性能基准测试
 * @return 0表示成功，负数表示错误
 */
int run_performance_benchmark(void) {
    printf("\n=== Performance Benchmark ===\n");
    
    const int num_iterations = 10;
    unsigned char* test_image = create_test_image(320, 320, 1);
    
    if (!test_image) {
        printf("Failed to create test image\n");
        return -1;
    }
    
    double total_time = 0.0;
    int successful_inferences = 0;
    
    for (int i = 0; i < num_iterations; i++) {
        int result_class;
        clock_t start_time = clock();
        
        int result = yolo_engine_inference(&g_yolo_engine, test_image, &result_class);
        
        clock_t end_time = clock();
        double inference_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;
        
        if (result == YOLO_SUCCESS) {
            successful_inferences++;
            total_time += inference_time;
            printf("Iteration %d: %.3f seconds, class %d\n", i + 1, inference_time, result_class);
        } else {
            printf("Iteration %d: FAILED\n", i + 1);
        }
    }
    
    if (successful_inferences > 0) {
        double avg_time = total_time / successful_inferences;
        double fps = 1.0 / avg_time;
        
        printf("\nBenchmark Results:\n");
        printf("Successful inferences: %d/%d\n", successful_inferences, num_iterations);
        printf("Average inference time: %.3f seconds\n", avg_time);
        printf("Estimated FPS: %.2f\n", fps);
    }
    
    free(test_image);
    return 0;
}

/**
 * 输出硬件结果到AXI接口
 * @param result_class 分类结果
 */
void output_result_to_hardware(int result_class) {
#ifdef FPGA_PLATFORM
    // 输出结果到AXI Lite接口
    Xil_Out32(AXI_LITE_BASEADDR, (uint32_t)result_class);
    printf("Result %d output to hardware address 0x%08X\n", result_class, AXI_LITE_BASEADDR);
#else
    printf("Simulated hardware output: result_class = %d\n", result_class);
#endif
}

/**
 * 主函数
 */
int main(void) {
    printf("=== YOLOv8 Hand Sign Recognition System ===\n");
    printf("FPGA Implementation in Pure C\n");
    printf("Target: 32 hand sign classes (a-z, ch, ng, sh, zh, you, me)\n\n");
    
    // 初始化硬件平台
    init_hardware_platform();
    
    // 配置YOLO引擎
    yolo_config_t config;
    config.input_width = 320;
    config.input_height = 320;
    config.num_classes = 32;
    config.confidence_threshold = 0.5f;
    config.use_optimization = 1;
    
    // 初始化YOLO引擎
    printf("Initializing YOLO engine...\n");
    int result = yolo_engine_init(&g_yolo_engine, &config);
    if (result != YOLO_SUCCESS) {
        printf("Failed to initialize YOLO engine: %d\n", result);
        return -1;
    }
    g_engine_initialized = 1;
    
    // 打印引擎状态
    char status_string[256];
    yolo_engine_get_status(&g_yolo_engine, status_string, sizeof(status_string));
    printf("Engine status: %s\n", status_string);
    
    // 运行测试
    printf("\nStarting inference tests...\n");
    
    // 单次推理测试
    for (int pattern = 0; pattern < 4; pattern++) {
        result = run_single_inference_test(pattern);
        if (result != YOLO_SUCCESS) {
            printf("Single inference test %d failed\n", pattern);
        }
    }
    
    // 批量推理测试
    result = run_batch_inference_test();
    if (result != YOLO_SUCCESS) {
        printf("Batch inference test failed\n");
    }
    
    // 性能基准测试
    result = run_performance_benchmark();
    if (result != YOLO_SUCCESS) {
        printf("Performance benchmark failed\n");
    }
    
    // 实时推理循环（模拟）
    printf("\n=== Simulated Real-time Inference Loop ===\n");
    printf("Running 5 iterations of real-time inference...\n");
    
    for (int i = 0; i < 5; i++) {
        // 模拟获取新图像
        unsigned char* real_time_image = create_test_image(320, 320, i % 4);
        if (!real_time_image) {
            printf("Failed to create real-time image %d\n", i);
            continue;
        }
        
        // 执行推理
        int result_class;
        result = yolo_engine_inference(&g_yolo_engine, real_time_image, &result_class);
        
        if (result == YOLO_SUCCESS) {
            printf("Frame %d: Predicted class %d\n", i + 1, result_class);
            
            // 输出到硬件
            output_result_to_hardware(result_class);
        } else {
            printf("Frame %d: Inference failed\n", i + 1);
        }
        
        free(real_time_image);
        
        // 模拟帧间延迟
#ifdef FPGA_PLATFORM
        sleep(1);  // FPGA环境中的延迟
#else
        // 在仿真环境中使用标准延迟
        struct timespec ts = {0, 100000000};  // 100ms
        nanosleep(&ts, NULL);
#endif
    }
    
    // 清理资源
    printf("\nCleaning up...\n");
    if (g_engine_initialized) {
        yolo_engine_cleanup(&g_yolo_engine);
        g_engine_initialized = 0;
    }
    
    printf("=== System Test Completed ===\n");
    
#ifdef FPGA_PLATFORM
    // 在FPGA环境中保持程序运行
    printf("Entering infinite loop for continuous operation...\n");
    while(1) {
        sleep(1);
    }
#endif
    
    return 0;
}

