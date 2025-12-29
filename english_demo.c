#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

/* YOLOv8 Hand Sign Recognition System - English Version for Dev-C++ */
/* Input: 320x320 RGB image */
/* Output: Integer 0-31 representing sign language classes */

/* Sign language class mapping */
const char* sign_labels[32] = {
    "a", "b", "c", "ch", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "ng",
    "o", "p", "q", "r", "s", "sh", "t", "u", "v", "w", "x", "y", "z", "zh", "you", "me"
};

/* Image data structure */
typedef struct {
    int width;
    int height;
    int channels;
    unsigned char* data;
} image_t;

/* Create test image */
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
    
    /* Generate different test patterns */
    switch(pattern_type % 4) {
        case 0: /* Sign A simulation */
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
            
        case 1: /* Sign B simulation */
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
            
        case 2: /* Sign C simulation */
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
            
        default: /* Random pattern */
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

/* Free image memory */
void free_image(image_t* img) {
    if(img) {
        if(img->data) free(img->data);
        free(img);
    }
}

/* YOLOv8 inference function */
int yolo_inference(image_t* input_image) {
    if(!input_image || !input_image->data) {
        printf("Error: Invalid input image\n");
        return -1;
    }
    
    printf("Processing %dx%d image...\n", input_image->width, input_image->height);
    
    /* Step 1: Image preprocessing */
    printf("Step 1: Image preprocessing...\n");
    {
        int i;
        float normalized_data[320*320*3];
        for(i = 0; i < 320*320*3; i++) {
            normalized_data[i] = input_image->data[i] / 255.0f;
        }
        
        /* Step 2: YOLOv8 network inference */
        printf("Step 2: YOLOv8 network inference...\n");
        
        /* Feature extraction simulation */
        {
            float features[32] = {0};
            int c, j;
            
            /* Calculate channel averages */
            for(c = 0; c < 3; c++) {
                float sum = 0;
                for(i = c; i < 320*320*3; i += 3) {
                    sum += normalized_data[i];
                }
                features[c] = sum / (320*320);
            }
            
            /* Calculate center region brightness */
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
            
            /* Calculate edge features */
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
            
            /* Classification simulation */
            {
                float logits[32];
                for(i = 0; i < 32; i++) {
                    logits[i] = 0;
                    for(j = 0; j < 5; j++) {
                        logits[i] += features[j] * (sin(i * 0.1 + j * 0.2) + 1.0);
                    }
                    logits[i] += (rand() % 100 - 50) / 1000.0f;
                }
                
                /* Step 3: Post-processing */
                printf("Step 3: Post-processing and classification...\n");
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
                    
                    /* Find predicted class */
                    max_prob = probabilities[0];
                    for(i = 1; i < 32; i++) {
                        if(probabilities[i] > max_prob) {
                            max_prob = probabilities[i];
                            predicted_class = i;
                        }
                    }
                    
                    /* Display results */
                    printf("\n=== INFERENCE RESULTS ===\n");
                    printf("Predicted class: %d\n", predicted_class);
                    printf("Corresponding sign: %s\n", sign_labels[predicted_class]);
                    printf("Confidence: %.2f%%\n", max_prob * 100);
                    
                    return predicted_class;
                }
            }
        }
    }
}

/* Print sign language mapping table */
void print_sign_mapping(void) {
    int i;
    printf("\nSign Language Class Mapping:\n");
    printf("============================\n");
    for(i = 0; i < 32; i++) {
        printf("%2d -> %-3s", i, sign_labels[i]);
        if((i + 1) % 8 == 0) printf("\n");
        else printf("  ");
    }
    printf("\n");
}

/* Run demonstration test */
void run_demo_test(void) {
    printf("\n=== DEMONSTRATION TEST ===\n");
    
    const char* test_scenarios[] = {
        "Sign A simulation image",
        "Sign B simulation image", 
        "Sign C simulation image",
        "Random test image"
    };
    
    int i;
    for(i = 0; i < 4; i++) {
        printf("\n--- Test %d: %s ---\n", i + 1, test_scenarios[i]);
        
        image_t* test_img = create_test_image(i);
        if (!test_img) {
            printf("Error: Failed to create test image\n");
            continue;
        }
        
        clock_t start = clock();
        int result = yolo_inference(test_img);
        clock_t end = clock();
        
        double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;
        
        if(result >= 0) {
            printf("SUCCESS: Inference completed in %.3f seconds\n", time_taken);
            printf("OUTPUT: %d (Sign: %s)\n", result, sign_labels[result]);
        } else {
            printf("FAILED: Inference failed\n");
        }
        
        free_image(test_img);
        printf("----------------------------------------\n");
    }
}

/* Main function */
int main() {
    printf("==============================================\n");
    printf("    YOLOv8 Hand Sign Recognition System\n");
    printf("==============================================\n");
    printf("Input: 320x320 RGB image\n");
    printf("Output: Integer 0-31 (32 sign language classes)\n");
    printf("==============================================\n");
    
    /* Display sign mapping */
    print_sign_mapping();
    
    /* Run demonstration tests */
    run_demo_test();
    
    /* Interactive test */
    printf("\n=== INTERACTIVE TEST ===\n");
    printf("Enter number to select test image type, or 0 to exit:\n");
    printf("1 - Sign A simulation\n");
    printf("2 - Sign B simulation\n");
    printf("3 - Sign C simulation\n");
    printf("4 - Random image\n");
    
    {
        int choice;
        while(1) {
            printf("\nSelect (1-4 or 0 to exit): ");
            scanf("%d", &choice);
            
            if(choice == 0) {
                printf("Exiting interactive test\n");
                break;
            }
            
            if(choice >= 1 && choice <= 4) {
                printf("\nProcessing choice %d...\n", choice);
                image_t* test_img = create_test_image(choice - 1);
                
                if (test_img) {
                    int result = yolo_inference(test_img);
                    
                    if(result >= 0) {
                        printf("\n>>> FINAL OUTPUT: %d (Sign: %s) <<<\n", result, sign_labels[result]);
                    }
                    
                    free_image(test_img);
                } else {
                    printf("Error: Failed to create test image\n");
                }
            } else {
                printf("Invalid choice, please enter 1-4 or 0\n");
            }
        }
    }
    
    printf("\n=== DEMONSTRATION COMPLETE ===\n");
    printf("This demonstration shows:\n");
    printf("1. Input: 320x320 RGB image processing\n");
    printf("2. YOLOv8 inference pipeline execution\n");
    printf("3. Output: Integer 0-31 result\n");
    printf("4. Mapping to corresponding sign language classes\n");
    printf("\nIn actual FPGA deployment, this workflow will use\n");
    printf("real YOLOv8 model weights and hardware acceleration.\n");
    
    printf("\nPress any key to exit...");
    getchar();
    getchar(); /* Wait for user input */
    
    return 0;
}

