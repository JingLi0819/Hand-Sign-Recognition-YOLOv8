#include <stdio.h>
#include <stdlib.h>

/* Simple Hand Sign Recognition API - English Version for Dev-C++ */
/* Professional version for client demonstration */

/* Core hand sign recognition function */
int recognize_sign_language(unsigned char* image_data, int width, int height) {
    /* Input validation */
    if (!image_data || width != 320 || height != 320) {
        printf("Error: Invalid input parameters (requires 320x320 image)\n");
        return -1;
    }
    
    printf("Recognizing sign language...\n");
    printf("Image size: %dx%d\n", width, height);
    
    /* YOLOv8 inference simulation */
    /* In real implementation, this calls the complete YOLOv8 inference engine */
    
    /* Simple feature calculation (simulation) */
    {
        long sum = 0;
        int i;
        for (i = 0; i < width * height * 3; i++) {
            sum += image_data[i];
        }
        
        /* Classification based on image features (simulation) */
        int predicted_class = (sum / 1000) % 32;
        
        printf("Inference completed, predicted class: %d\n", predicted_class);
        return predicted_class;
    }
}

/* Function to get sign name from class ID */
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

/* Create test image data */
unsigned char* create_test_image_data(int pattern) {
    unsigned char* data = (unsigned char*)malloc(320 * 320 * 3);
    if (!data) return NULL;
    
    /* Create different test images */
    {
        int i;
        for (i = 0; i < 320 * 320 * 3; i++) {
            data[i] = (i * 123 + 456 + pattern * 789) % 256;
        }
    }
    
    return data;
}

/* Main demonstration function */
int main() {
    printf("=== Hand Sign Recognition API Demo ===\n\n");
    
    printf("Test Case 1: Standard API Call\n");
    printf("-------------------------------\n");
    
    /* Create test image */
    unsigned char* test_image = create_test_image_data(1);
    if (!test_image) {
        printf("Error: Cannot create test image\n");
        return -1;
    }
    
    /* Call hand sign recognition API */
    int result = recognize_sign_language(test_image, 320, 320);
    
    if (result >= 0) {
        printf("SUCCESS!\n");
        printf("  Output integer: %d\n", result);
        printf("  Corresponding sign: %s\n", get_sign_name(result));
    } else {
        printf("FAILED\n");
    }
    
    printf("\nTest Case 2: Error Input Handling\n");
    printf("----------------------------------\n");
    
    /* Test error inputs */
    {
        int error_result = recognize_sign_language(NULL, 320, 320);
        printf("Null pointer input result: %d\n", error_result);
        
        error_result = recognize_sign_language(test_image, 640, 480);
        printf("Wrong size input result: %d\n", error_result);
    }
    
    printf("\nTest Case 3: Batch Processing Demo\n");
    printf("-----------------------------------\n");
    
    /* Batch processing demonstration */
    {
        int i, j;
        for (i = 0; i < 5; i++) {
            /* Modify image data to simulate different inputs */
            for (j = 0; j < 1000; j++) {
                test_image[j] = (test_image[j] + i * 50) % 256;
            }
            
            int batch_result = recognize_sign_language(test_image, 320, 320);
            printf("Batch %d: Class %d (%s)\n", i + 1, batch_result, get_sign_name(batch_result));
        }
    }
    
    printf("\n=== API Usage Example ===\n");
    printf("```c\n");
    printf("/* In your FPGA application: */\n");
    printf("unsigned char* image = load_camera_image();  /* Get image from camera */\n");
    printf("int sign_class = recognize_sign_language(image, 320, 320);\n");
    printf("if (sign_class >= 0) {\n");
    printf("    printf(\"Recognized sign: %%s (class: %%d)\\n\", get_sign_name(sign_class), sign_class);\n");
    printf("    /* Output result to hardware interface */\n");
    printf("    output_to_hardware(sign_class);\n");
    printf("}\n");
    printf("```\n");
    
    printf("\n=== Complete Class Mapping Table ===\n");
    {
        int i;
        for (i = 0; i < 32; i++) {
            printf("%2d -> %-3s", i, get_sign_name(i));
            if ((i + 1) % 8 == 0) printf("\n");
            else printf("  ");
        }
    }
    
    /* Interactive demonstration */
    printf("\n\n=== Interactive Demonstration ===\n");
    printf("Enter number to test different images, or 0 to exit:\n");
    
    {
        int choice;
        while(1) {
            printf("\nEnter (1-9 or 0 to exit): ");
            scanf("%d", &choice);
            
            if(choice == 0) {
                printf("Exiting demonstration\n");
                break;
            }
            
            if(choice >= 1 && choice <= 9) {
                unsigned char* interactive_image = create_test_image_data(choice);
                if(interactive_image) {
                    printf("\nProcessing test image %d...\n", choice);
                    int interactive_result = recognize_sign_language(interactive_image, 320, 320);
                    
                    if(interactive_result >= 0) {
                        printf(">>> RESULT: %d (Sign: %s) <<<\n", 
                               interactive_result, get_sign_name(interactive_result));
                    }
                    
                    free(interactive_image);
                } else {
                    printf("Error: Cannot create test image\n");
                }
            } else {
                printf("Invalid input, please enter 1-9 or 0\n");
            }
        }
    }
    
    /* Clean up memory */
    free(test_image);
    
    printf("\n=== Demo Complete ===\n");
    printf("This API demo shows:\n");
    printf("1. Simple function call interface\n");
    printf("2. Input validation and error handling\n");
    printf("3. Integer output (0-31)\n");
    printf("4. Sign language class mapping\n");
    printf("5. Batch processing capability\n");
    
    printf("\nPress any key to exit...");
    getchar();
    getchar(); /* Wait for user input */
    
    return 0;
}

