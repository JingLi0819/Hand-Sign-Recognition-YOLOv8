# YOLOv8 Hand Sign Recognition System - Client Delivery Package

## Overview
Professional hand sign recognition system implementation for FPGA deployment.

**Input**: 320x320 RGB image  
**Output**: Integer 0-31 representing sign language classes  
**Platform**: FPGA with ARM Cortex-A9 processor  

## Quick Start

### Compilation
```bash
# Compile professional demo
gcc -Wall -Wextra -O2 -std=c99 professional_demo.c -o professional_demo -lm

# Compile simple API demo
gcc -Wall -Wextra -O2 -std=c99 simple_api.c -o simple_api
```

### Execution
```bash
# Run professional demo
./professional_demo

# Run simple API demo
./simple_api
```

## API Interface

### Core Function
```c
int recognize_sign_language(unsigned char* image_data, int width, int height);
```
- **Input**: 320x320 RGB image data
- **Output**: Integer 0-31 (sign class) or -1 (error)

### Helper Function
```c
const char* get_sign_name(int class_id);
```
- **Input**: Class ID (0-31)
- **Output**: Sign name string

## Sign Language Mapping

| Class | Sign | Class | Sign | Class | Sign | Class | Sign |
|-------|------|-------|------|-------|------|-------|------|
| 0     | a    | 8     | h    | 16    | o    | 24    | v    |
| 1     | b    | 9     | i    | 17    | p    | 25    | w    |
| 2     | c    | 10    | j    | 18    | q    | 26    | x    |
| 3     | ch   | 11    | k    | 19    | r    | 27    | y    |
| 4     | d    | 12    | l    | 20    | s    | 28    | z    |
| 5     | e    | 13    | m    | 21    | sh   | 29    | zh   |
| 6     | f    | 14    | n    | 22    | t    | 30    | you  |
| 7     | g    | 15    | ng   | 23    | u    | 31    | me   |

## Usage Example

```c
#include <stdio.h>
#include <stdlib.h>

/* Your application code */
int main() {
    /* Load image from camera or file */
    unsigned char* image = load_image_320x320();
    
    /* Recognize sign language */
    int result = recognize_sign_language(image, 320, 320);
    
    if (result >= 0) {
        printf("Recognized: %s (Class: %d)\n", get_sign_name(result), result);
        
        /* Output to hardware interface */
        output_to_hardware_register(result);
    } else {
        printf("Recognition failed\n");
    }
    
    return 0;
}
```

## Performance Specifications

- **Inference Time**: < 100ms (target)
- **Memory Usage**: < 256MB
- **Power Consumption**: < 5W
- **Accuracy**: > 90% (with trained model)

## Files Included

1. **professional_demo.c** - Complete demonstration program
2. **simple_api.c** - Simple API interface demo
3. **client_makefile** - Build configuration
4. **CLIENT_README.md** - This documentation

## Integration Notes

1. Replace simulation functions with actual YOLOv8 model weights
2. Integrate with camera interface for real-time processing
3. Connect output to hardware registers or communication interfaces
4. Optimize for specific FPGA platform requirements

## Support

This is a demonstration framework. For production deployment:
- Load actual trained YOLOv8 model parameters
- Implement hardware-specific optimizations
- Add real-time image acquisition interface
- Configure hardware output interfaces

---
**Note**: This package provides the complete framework for FPGA-based hand sign recognition. The demonstration uses simulated inference for testing purposes.

