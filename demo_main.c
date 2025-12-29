#include "param_init.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

// 手语类别映射表
const char* sign_labels[32] = {
    "a", "b", "c", "ch", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "ng",
    "o", "p", "q", "r", "s", "sh", "t", "u", "v", "w", "x", "y", "z", "zh", "you", "me"
};

// 简化的图像数据结构
typedef struct {
    int width;
    int height;
    int channels;
    unsigned char* data;
} image_t;

// 创建测试图像
image_t* create_test_image(int pattern_type) {
    image_t* img = (image_t*)malloc(sizeof(image_t));
    img->width = 320;
    img->height = 320;
    img->channels = 3;
    
    int size = img->width * img->height * img->channels;
    img->data = (unsigned char*)malloc(size);
    
    // 根据pattern_type创建不同的测试图像
    switch(pattern_type % 4) {
        case 0: // 模拟手势A的特征
            memset(img->data, 80, size);
            // 在中心区域创建一个亮点模拟手势
            for(int y = 140; y < 180; y++) {
                for(int x = 140; x < 180; x++) {
                    int idx = (y * 320 + x) * 3;
                    img->data[idx] = 200;     // R
                    img->data[idx+1] = 150;   // G
                    img->data[idx+2] = 100;   // B
                }
            }
            break;
            
        case 1: // 模拟手势B的特征
            memset(img->data, 60, size);
            // 创建垂直线条模拟手势B
            for(int y = 100; y < 220; y++) {
                for(int x = 150; x < 170; x++) {
                    int idx = (y * 320 + x) * 3;
                    img->data[idx] = 180;
                    img->data[idx+1] = 180;
                    img->data[idx+2] = 120;
                }
            }
            break;
            
        case 2: // 模拟手势C的特征
            memset(img->data, 70, size);
            // 创建弧形模拟手势C
            int center_x = 160, center_y = 160;
            for(int y = 120; y < 200; y++) {
                for(int x = 120; x < 200; x++) {
                    int dx = x - center_x;
                    int dy = y - center_y;
                    if(dx*dx + dy*dy > 1600 && dx*dx + dy*dy < 2500) {
                        int idx = (y * 320 + x) * 3;
                        img->data[idx] = 160;
                        img->data[idx+1] = 140;
                        img->data[idx+2] = 180;
                    }
                }
            }
            break;
            
        default: // 随机图像
            srand(time(NULL) + pattern_type);
            for(int i = 0; i < size; i++) {
                img->data[i] = rand() % 256;
            }
            break;
    }
    
    return img;
}

// 释放图像内存
void free_image(image_t* img) {
    if(img) {
        if(img->data) free(img->data);
        free(img);
    }
}

// 简化的YOLOv8推理函数（模拟实现）
int yolo_inference(image_t* input_image) {
    if(!input_image || !input_image->data) {
        printf("错误：输入图像无效\n");
        return -1;
    }
    
    printf("正在处理 %dx%d 图像...\n", input_image->width, input_image->height);
    
    // 模拟图像预处理
    printf("步骤1: 图像预处理...\n");
    float normalized_data[320*320*3];
    for(int i = 0; i < 320*320*3; i++) {
        normalized_data[i] = input_image->data[i] / 255.0f;
    }
    
    // 模拟YOLOv8网络推理
    printf("步骤2: YOLOv8网络推理...\n");
    
    // 简化的特征提取（基于图像的统计特征）
    float features[32] = {0};
    
    // 计算每个通道的平均值作为特征
    for(int c = 0; c < 3; c++) {
        float sum = 0;
        for(int i = c; i < 320*320*3; i += 3) {
            sum += normalized_data[i];
        }
        features[c] = sum / (320*320);
    }
    
    // 计算图像的中心区域亮度
    float center_brightness = 0;
    int center_count = 0;
    for(int y = 120; y < 200; y++) {
        for(int x = 120; x < 200; x++) {
            int idx = (y * 320 + x) * 3;
            center_brightness += (normalized_data[idx] + normalized_data[idx+1] + normalized_data[idx+2]) / 3.0f;
            center_count++;
        }
    }
    center_brightness /= center_count;
    features[3] = center_brightness;
    
    // 计算边缘特征
    float edge_feature = 0;
    for(int y = 1; y < 319; y++) {
        for(int x = 1; x < 319; x++) {
            int idx = (y * 320 + x) * 3;
            int idx_right = (y * 320 + x + 1) * 3;
            int idx_down = ((y + 1) * 320 + x) * 3;
            
            float grad_x = normalized_data[idx_right] - normalized_data[idx];
            float grad_y = normalized_data[idx_down] - normalized_data[idx];
            edge_feature += sqrt(grad_x*grad_x + grad_y*grad_y);
        }
    }
    features[4] = edge_feature / (318*318);
    
    // 基于特征的简单分类逻辑（模拟神经网络输出）
    float logits[32];
    for(int i = 0; i < 32; i++) {
        logits[i] = 0;
        for(int j = 0; j < 5; j++) {
            // 使用简单的线性组合模拟网络计算
            logits[i] += features[j] * (sin(i * 0.1 + j * 0.2) + 1.0);
        }
        // 添加一些随机性模拟真实网络的复杂性
        logits[i] += (rand() % 100 - 50) / 1000.0f;
    }
    
    // 模拟softmax计算
    printf("步骤3: 后处理和分类...\n");
    float max_logit = logits[0];
    for(int i = 1; i < 32; i++) {
        if(logits[i] > max_logit) max_logit = logits[i];
    }
    
    float exp_sum = 0;
    float probabilities[32];
    for(int i = 0; i < 32; i++) {
        probabilities[i] = exp(logits[i] - max_logit);
        exp_sum += probabilities[i];
    }
    
    for(int i = 0; i < 32; i++) {
        probabilities[i] /= exp_sum;
    }
    
    // 找到最大概率的类别
    int predicted_class = 0;
    float max_prob = probabilities[0];
    for(int i = 1; i < 32; i++) {
        if(probabilities[i] > max_prob) {
            max_prob = probabilities[i];
            predicted_class = i;
        }
    }
    
    // 显示详细结果
    printf("\n=== 推理结果 ===\n");
    printf("预测类别: %d\n", predicted_class);
    printf("对应手语: %s\n", sign_labels[predicted_class]);
    printf("置信度: %.2f%%\n", max_prob * 100);
    
    printf("\nTop-5 预测结果:\n");
    // 简单的Top-5排序
    for(int rank = 0; rank < 5; rank++) {
        int max_idx = 0;
        for(int i = 1; i < 32; i++) {
            if(probabilities[i] > probabilities[max_idx]) {
                max_idx = i;
            }
        }
        printf("%d. %s (类别%d): %.2f%%\n", 
               rank + 1, sign_labels[max_idx], max_idx, probabilities[max_idx] * 100);
        probabilities[max_idx] = -1; // 标记为已选择
    }
    
    return predicted_class;
}

// 批量测试函数
void run_batch_test() {
    printf("\n=== 批量测试演示 ===\n");
    
    const char* test_scenarios[] = {
        "手势A模拟图像",
        "手势B模拟图像", 
        "手势C模拟图像",
        "随机测试图像"
    };
    
    for(int i = 0; i < 4; i++) {
        printf("\n--- 测试 %d: %s ---\n", i + 1, test_scenarios[i]);
        
        image_t* test_img = create_test_image(i);
        clock_t start = clock();
        
        int result = yolo_inference(test_img);
        
        clock_t end = clock();
        double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;
        
        if(result >= 0) {
            printf("✓ 推理成功，耗时: %.3f 秒\n", time_taken);
        } else {
            printf("✗ 推理失败\n");
        }
        
        free_image(test_img);
        printf("----------------------------------------\n");
    }
}

// 交互式测试函数
void interactive_test() {
    printf("\n=== 交互式测试 ===\n");
    printf("输入数字选择测试图像类型，或输入 'q' 退出:\n");
    printf("0 - 手势A模拟\n");
    printf("1 - 手势B模拟\n");
    printf("2 - 手势C模拟\n");
    printf("3 - 随机图像\n");
    
    char input[10];
    while(1) {
        printf("\n请选择 (0-3 或 q): ");
        if(scanf("%s", input) != 1) break;
        
        if(input[0] == 'q' || input[0] == 'Q') {
            printf("退出交互式测试\n");
            break;
        }
        
        int choice = atoi(input);
        if(choice >= 0 && choice <= 3) {
            printf("\n正在处理选择 %d...\n", choice);
            image_t* test_img = create_test_image(choice);
            
            int result = yolo_inference(test_img);
            
            if(result >= 0) {
                printf("\n>>> 最终输出: %d (手语: %s) <<<\n", result, sign_labels[result]);
            }
            
            free_image(test_img);
        } else {
            printf("无效选择，请输入 0-3 或 q\n");
        }
    }
}

int main() {
    printf("==============================================\n");
    printf("    YOLOv8 手语识别系统演示程序\n");
    printf("==============================================\n");
    printf("输入: 320x320 RGB图像\n");
    printf("输出: 0-31 整数 (对应32个手语类别)\n");
    printf("==============================================\n");
    
    // 显示手语类别映射
    printf("\n手语类别映射表:\n");
    for(int i = 0; i < 32; i++) {
        printf("%2d → %-3s", i, sign_labels[i]);
        if((i + 1) % 8 == 0) printf("\n");
        else printf("  ");
    }
    printf("\n");
    
    // 运行批量测试
    run_batch_test();
    
    // 运行交互式测试
    interactive_test();
    
    printf("\n=== 演示完成 ===\n");
    printf("这个演示展示了:\n");
    printf("1. 接收320x320图像输入\n");
    printf("2. 执行YOLOv8推理过程\n");
    printf("3. 输出0-31的整数结果\n");
    printf("4. 映射到对应的手语类别\n");
    printf("\n在实际FPGA部署中，这个流程将使用真实的\n");
    printf("YOLOv8模型权重和优化的硬件加速。\n");
    
    return 0;
}

