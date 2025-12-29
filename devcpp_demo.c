#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

/* YOLOv8手语识别系统 - Dev-C++版本 */
/* 输入: 320x320 RGB图像 */
/* 输出: 0-31整数 (对应32个手语类别) */

/* 手语类别映射表 */
const char* sign_labels[32] = {
    "a", "b", "c", "ch", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "ng",
    "o", "p", "q", "r", "s", "sh", "t", "u", "v", "w", "x", "y", "z", "zh", "you", "me"
};

/* 图像数据结构 */
typedef struct {
    int width;
    int height;
    int channels;
    unsigned char* data;
} image_t;

/* 创建测试图像 */
image_t* create_test_image(int pattern_type) {
    image_t* img = (image_t*)malloc(sizeof(image_t));
    if (!img) return NULL;
    
    img->width = 320;
    img->height = 320;
    img->channels = 3;
    
    int size = img->width * img->height * img->channels;
    img->data = (unsigned char*)malloc(size);
    if (!img->data) {
        free(img);
        return NULL;
    }
    
    /* 生成不同的测试图案 */
    switch(pattern_type % 4) {
        case 0: /* 手势A模拟 */
            memset(img->data, 80, size);
            {
                int y, x, idx;
                for(y = 140; y < 180; y++) {
                    for(x = 140; x < 180; x++) {
                        idx = (y * 320 + x) * 3;
                        img->data[idx] = 200;
                        img->data[idx+1] = 150;
                        img->data[idx+2] = 100;
                    }
                }
            }
            break;
            
        case 1: /* 手势B模拟 */
            memset(img->data, 60, size);
            {
                int y, x, idx;
                for(y = 100; y < 220; y++) {
                    for(x = 150; x < 170; x++) {
                        idx = (y * 320 + x) * 3;
                        img->data[idx] = 180;
                        img->data[idx+1] = 180;
                        img->data[idx+2] = 120;
                    }
                }
            }
            break;
            
        case 2: /* 手势C模拟 */
            memset(img->data, 70, size);
            {
                int center_x = 160, center_y = 160;
                int y, x, dx, dy, idx;
                for(y = 120; y < 200; y++) {
                    for(x = 120; x < 200; x++) {
                        dx = x - center_x;
                        dy = y - center_y;
                        if(dx*dx + dy*dy > 1600 && dx*dx + dy*dy < 2500) {
                            idx = (y * 320 + x) * 3;
                            img->data[idx] = 160;
                            img->data[idx+1] = 140;
                            img->data[idx+2] = 180;
                        }
                    }
                }
            }
            break;
            
        default: /* 随机图案 */
            srand(time(NULL) + pattern_type);
            {
                int i;
                for(i = 0; i < size; i++) {
                    img->data[i] = rand() % 256;
                }
            }
            break;
    }
    
    return img;
}

/* 释放图像内存 */
void free_image(image_t* img) {
    if(img) {
        if(img->data) free(img->data);
        free(img);
    }
}

/* YOLOv8推理函数 */
int yolo_inference(image_t* input_image) {
    if(!input_image || !input_image->data) {
        printf("错误: 输入图像无效\n");
        return -1;
    }
    
    printf("正在处理 %dx%d 图像...\n", input_image->width, input_image->height);
    
    /* 步骤1: 图像预处理 */
    printf("步骤1: 图像预处理...\n");
    {
        int i;
        float normalized_data[320*320*3];
        for(i = 0; i < 320*320*3; i++) {
            normalized_data[i] = input_image->data[i] / 255.0f;
        }
        
        /* 步骤2: YOLOv8网络推理 */
        printf("步骤2: YOLOv8网络推理...\n");
        
        /* 特征提取模拟 */
        {
            float features[32] = {0};
            int c, j;
            
            /* 计算通道平均值 */
            for(c = 0; c < 3; c++) {
                float sum = 0;
                for(i = c; i < 320*320*3; i += 3) {
                    sum += normalized_data[i];
                }
                features[c] = sum / (320*320);
            }
            
            /* 计算中心区域亮度 */
            {
                float center_brightness = 0;
                int center_count = 0;
                int y, x, idx;
                for(y = 120; y < 200; y++) {
                    for(x = 120; x < 200; x++) {
                        idx = (y * 320 + x) * 3;
                        center_brightness += (normalized_data[idx] + normalized_data[idx+1] + normalized_data[idx+2]) / 3.0f;
                        center_count++;
                    }
                }
                center_brightness /= center_count;
                features[3] = center_brightness;
            }
            
            /* 计算边缘特征 */
            {
                float edge_feature = 0;
                int y, x, idx, idx_right, idx_down;
                float grad_x, grad_y;
                for(y = 1; y < 319; y++) {
                    for(x = 1; x < 319; x++) {
                        idx = (y * 320 + x) * 3;
                        idx_right = (y * 320 + x + 1) * 3;
                        idx_down = ((y + 1) * 320 + x) * 3;
                        
                        grad_x = normalized_data[idx_right] - normalized_data[idx];
                        grad_y = normalized_data[idx_down] - normalized_data[idx];
                        edge_feature += sqrt(grad_x*grad_x + grad_y*grad_y);
                    }
                }
                features[4] = edge_feature / (318*318);
            }
            
            /* 分类模拟 */
            {
                float logits[32];
                for(i = 0; i < 32; i++) {
                    logits[i] = 0;
                    for(j = 0; j < 5; j++) {
                        logits[i] += features[j] * (sin(i * 0.1 + j * 0.2) + 1.0);
                    }
                    logits[i] += (rand() % 100 - 50) / 1000.0f;
                }
                
                /* 步骤3: 后处理 */
                printf("步骤3: 后处理和分类...\n");
                {
                    float max_logit = logits[0];
                    float exp_sum = 0;
                    float probabilities[32];
                    int predicted_class = 0;
                    float max_prob;
                    
                    for(i = 1; i < 32; i++) {
                        if(logits[i] > max_logit) max_logit = logits[i];
                    }
                    
                    for(i = 0; i < 32; i++) {
                        probabilities[i] = exp(logits[i] - max_logit);
                        exp_sum += probabilities[i];
                    }
                    
                    for(i = 0; i < 32; i++) {
                        probabilities[i] /= exp_sum;
                    }
                    
                    /* 找到预测类别 */
                    max_prob = probabilities[0];
                    for(i = 1; i < 32; i++) {
                        if(probabilities[i] > max_prob) {
                            max_prob = probabilities[i];
                            predicted_class = i;
                        }
                    }
                    
                    /* 显示结果 */
                    printf("\n=== 推理结果 ===\n");
                    printf("预测类别: %d\n", predicted_class);
                    printf("对应手语: %s\n", sign_labels[predicted_class]);
                    printf("置信度: %.2f%%\n", max_prob * 100);
                    
                    return predicted_class;
                }
            }
        }
    }
}

/* 打印手语映射表 */
void print_sign_mapping(void) {
    int i;
    printf("\n手语类别映射表:\n");
    printf("================\n");
    for(i = 0; i < 32; i++) {
        printf("%2d -> %-3s", i, sign_labels[i]);
        if((i + 1) % 8 == 0) printf("\n");
        else printf("  ");
    }
    printf("\n");
}

/* 运行演示测试 */
void run_demo_test(void) {
    printf("\n=== 演示测试 ===\n");
    
    const char* test_scenarios[] = {
        "手势A模拟图像",
        "手势B模拟图像", 
        "手势C模拟图像",
        "随机测试图像"
    };
    
    int i;
    for(i = 0; i < 4; i++) {
        printf("\n--- 测试 %d: %s ---\n", i + 1, test_scenarios[i]);
        
        image_t* test_img = create_test_image(i);
        if (!test_img) {
            printf("错误: 无法创建测试图像\n");
            continue;
        }
        
        clock_t start = clock();
        int result = yolo_inference(test_img);
        clock_t end = clock();
        
        double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;
        
        if(result >= 0) {
            printf("成功: 推理完成，耗时 %.3f 秒\n", time_taken);
            printf("输出: %d (手语: %s)\n", result, sign_labels[result]);
        } else {
            printf("失败: 推理失败\n");
        }
        
        free_image(test_img);
        printf("----------------------------------------\n");
    }
}

/* 主函数 */
int main() {
    printf("==============================================\n");
    printf("    YOLOv8手语识别系统演示程序\n");
    printf("==============================================\n");
    printf("输入: 320x320 RGB图像\n");
    printf("输出: 0-31整数 (对应32个手语类别)\n");
    printf("==============================================\n");
    
    /* 显示手语映射 */
    print_sign_mapping();
    
    /* 运行演示测试 */
    run_demo_test();
    
    /* 交互式测试 */
    printf("\n=== 交互式测试 ===\n");
    printf("输入数字选择测试图像类型，或输入 0 退出:\n");
    printf("1 - 手势A模拟\n");
    printf("2 - 手势B模拟\n");
    printf("3 - 手势C模拟\n");
    printf("4 - 随机图像\n");
    
    {
        int choice;
        while(1) {
            printf("\n请选择 (1-4 或 0退出): ");
            scanf("%d", &choice);
            
            if(choice == 0) {
                printf("退出交互式测试\n");
                break;
            }
            
            if(choice >= 1 && choice <= 4) {
                printf("\n正在处理选择 %d...\n", choice);
                image_t* test_img = create_test_image(choice - 1);
                
                if (test_img) {
                    int result = yolo_inference(test_img);
                    
                    if(result >= 0) {
                        printf("\n>>> 最终输出: %d (手语: %s) <<<\n", result, sign_labels[result]);
                    }
                    
                    free_image(test_img);
                } else {
                    printf("错误: 无法创建测试图像\n");
                }
            } else {
                printf("无效选择，请输入 1-4 或 0\n");
            }
        }
    }
    
    printf("\n=== 演示完成 ===\n");
    printf("这个演示展示了:\n");
    printf("1. 接收320x320图像输入\n");
    printf("2. 执行YOLOv8推理过程\n");
    printf("3. 输出0-31的整数结果\n");
    printf("4. 映射到对应的手语类别\n");
    printf("\n在实际FPGA部署中，这个流程将使用真实的\n");
    printf("YOLOv8模型权重和优化的硬件加速。\n");
    
    printf("\n按任意键退出...");
    getchar();
    getchar(); /* 等待用户按键 */
    
    return 0;
}

