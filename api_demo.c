#include <stdio.h>
#include <stdlib.h>

// 简化的API接口演示
// 这展示了在实际FPGA系统中如何调用手语识别功能

// 手语识别API函数
int recognize_sign_language(unsigned char* image_data, int width, int height) {
    // 验证输入参数
    if (!image_data || width != 320 || height != 320) {
        printf("错误: 输入参数无效 (需要320x320图像)\n");
        return -1;
    }
    
    printf("正在识别手语...\n");
    printf("图像尺寸: %dx%d\n", width, height);
    
    // 模拟YOLOv8推理过程
    // 在实际实现中，这里会调用完整的YOLOv8推理引擎
    
    // 简单的特征计算（模拟）
    long sum = 0;
    for (int i = 0; i < width * height * 3; i++) {
        sum += image_data[i];
    }
    
    // 基于图像特征的简单分类（模拟）
    int predicted_class = (sum / 1000) % 32;
    
    printf("推理完成，预测类别: %d\n", predicted_class);
    return predicted_class;
}

// 类别到手语名称的映射
const char* get_sign_name(int class_id) {
    const char* signs[32] = {
        "a", "b", "c", "ch", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "ng",
        "o", "p", "q", "r", "s", "sh", "t", "u", "v", "w", "x", "y", "z", "zh", "you", "me"
    };
    
    if (class_id >= 0 && class_id < 32) {
        return signs[class_id];
    }
    return "unknown";
}

// 创建测试图像数据
unsigned char* create_test_image_data() {
    unsigned char* data = (unsigned char*)malloc(320 * 320 * 3);
    if (!data) return NULL;
    
    // 创建一个简单的测试图像
    for (int i = 0; i < 320 * 320 * 3; i++) {
        data[i] = (i * 123 + 456) % 256;  // 伪随机数据
    }
    
    return data;
}

int main() {
    printf("=== 手语识别API演示 ===\n\n");
    
    // 创建测试图像
    unsigned char* test_image = create_test_image_data();
    if (!test_image) {
        printf("错误: 无法创建测试图像\n");
        return -1;
    }
    
    printf("测试案例 1: 标准API调用\n");
    printf("------------------------\n");
    
    // 调用手语识别API
    int result = recognize_sign_language(test_image, 320, 320);
    
    if (result >= 0) {
        printf("✓ 识别成功!\n");
        printf("  输出整数: %d\n", result);
        printf("  对应手语: %s\n", get_sign_name(result));
    } else {
        printf("✗ 识别失败\n");
    }
    
    printf("\n测试案例 2: 错误输入处理\n");
    printf("------------------------\n");
    
    // 测试错误输入
    int error_result = recognize_sign_language(NULL, 320, 320);
    printf("空指针输入结果: %d\n", error_result);
    
    error_result = recognize_sign_language(test_image, 640, 480);
    printf("错误尺寸输入结果: %d\n", error_result);
    
    printf("\n测试案例 3: 批量处理演示\n");
    printf("------------------------\n");
    
    // 批量处理演示
    for (int i = 0; i < 5; i++) {
        // 修改图像数据模拟不同输入
        for (int j = 0; j < 1000; j++) {
            test_image[j] = (test_image[j] + i * 50) % 256;
        }
        
        int batch_result = recognize_sign_language(test_image, 320, 320);
        printf("批次 %d: 类别 %d (%s)\n", i + 1, batch_result, get_sign_name(batch_result));
    }
    
    printf("\n=== API使用示例代码 ===\n");
    printf("```c\n");
    printf("// 在您的FPGA应用中使用:\n");
    printf("unsigned char* image = load_camera_image();  // 从摄像头获取图像\n");
    printf("int sign_class = recognize_sign_language(image, 320, 320);\n");
    printf("if (sign_class >= 0) {\n");
    printf("    printf(\"识别到手语: %%s (类别: %%d)\\n\", get_sign_name(sign_class), sign_class);\n");
    printf("    // 将结果输出到硬件接口\n");
    printf("    output_to_hardware(sign_class);\n");
    printf("}\n");
    printf("```\n");
    
    printf("\n=== 完整的类别映射表 ===\n");
    for (int i = 0; i < 32; i++) {
        printf("%2d → %-3s", i, get_sign_name(i));
        if ((i + 1) % 8 == 0) printf("\n");
        else printf("  ");
    }
    
    // 清理内存
    free(test_image);
    
    printf("\n\n=== 演示完成 ===\n");
    printf("这个API演示展示了:\n");
    printf("1. 简单的函数调用接口\n");
    printf("2. 输入验证和错误处理\n");
    printf("3. 整数输出 (0-31)\n");
    printf("4. 手语类别映射\n");
    printf("5. 批量处理能力\n");
    
    return 0;
}

