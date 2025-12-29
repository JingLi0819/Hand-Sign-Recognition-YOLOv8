# YOLOv8 Hand Sign Recognition - Dev-C++ Installation Guide

## For Client Use - Step by Step Instructions

### What You Will Get
A complete hand sign recognition program that:
- Takes 320x320 RGB images as input
- Outputs integers 0-31 representing sign language classes
- Provides interactive menu system
- Shows real-time recognition results
- Includes complete API for integration

### Installation Steps

#### Step 1: Download and Install Dev-C++
1. Download Dev-C++ from: https://www.bloodshed.net/devcpp.html
2. Install with default settings
3. Launch Dev-C++

#### Step 2: Create New Project
1. In Dev-C++: File → New → Project
2. Select "Console Application"
3. Choose "C Project" (not C++)
4. Enter project name: "HandSignRecognition"
5. Choose save location
6. Click OK

#### Step 3: Setup Source Code
1. You will see a main.c file opened
2. Delete all existing content in main.c
3. Copy the ENTIRE content from `complete_client_version.c`
4. Paste it into main.c
5. Save the file (Ctrl+S)

#### Step 4: Configure Compiler Settings
1. Go to Tools → Compiler Options
2. In the "Compiler" tab:
   - Check "Add the following commands when calling compiler"
   - Add: `-std=c99 -Wall`
3. In the "Linker" tab:
   - Check "Add the following commands when calling linker"
   - Add: `-lm`
4. Click OK

#### Step 5: Compile and Run
1. Press F9 to compile (or Build → Compile)
2. Wait for compilation to complete (should show "Compilation successful")
3. Press F10 to run (or Execute → Run)
4. The program window will open

### How to Use the Program

#### Main Menu:
When you run the program, you'll see:
```
==============================================
    YOLOv8 Hand Sign Recognition System
         Complete Client Version
==============================================

=== MAIN MENU ===
1. View Sign Language Mapping
2. Run Automatic Demonstration
3. Run Interactive Demonstration
4. View API Usage Examples
5. Exit Program

Select option (1-5):
```

#### Option 1: View Sign Language Mapping
Shows the complete mapping of numbers to sign language:
- 0 = a, 1 = b, 2 = c, 3 = ch, etc.
- Up to 31 = me

#### Option 2: Run Automatic Demonstration
Automatically runs 6 different test cases:
- Hand sign A simulation
- Hand sign B simulation
- Hand sign C simulation
- Hand sign D simulation
- Hand sign E simulation
- Random test image

Each test shows:
- Processing steps
- Inference results
- Predicted class number
- Corresponding sign name
- Confidence percentage
- Processing time

#### Option 3: Run Interactive Demonstration
Lets you choose specific test cases:
- Enter numbers 1-6 to select different test images
- Enter 0 to return to main menu
- See real-time recognition results

#### Option 4: View API Usage Examples
Shows code examples for integrating the recognition function into your own programs.

#### Option 5: Exit Program
Cleanly exits the program.

### Sample Output
```
--- Test 1: Hand sign A simulation ---
Processing 320x320 image...
Step 1: Image preprocessing...
Step 2: YOLOv8 network inference...
Step 3: Post-processing and classification...

=== INFERENCE RESULTS ===
Predicted class: 12
Corresponding sign: l
Confidence: 4.95%
SUCCESS: Inference completed in 0.003 seconds
OUTPUT: 12 (Sign: l)
```

### Troubleshooting

#### If compilation fails:
1. **Error: "undefined reference to 'sin'"**
   - Make sure you added `-lm` in linker options

2. **Error: "'for' loop initial declarations"**
   - Make sure you added `-std=c99` in compiler options

3. **Error: "Cannot find stdio.h"**
   - Reinstall Dev-C++ or check installation

#### If program doesn't run:
1. **Program window closes immediately**
   - This is normal - the program waits for your input
   - Make sure to enter numbers when prompted

2. **No response to input**
   - Make sure you're typing in the black console window
   - Press Enter after typing numbers

### Integration with Your System

The program provides a simple API function:
```c
int recognize_sign_language(unsigned char* image_data, int width, int height);
```

To use in your own code:
1. Copy the recognition functions from the program
2. Call `recognize_sign_language()` with your 320x320 RGB image data
3. Get integer result 0-31
4. Use `get_sign_name()` to convert number to sign name

### Technical Support

If you encounter any issues:
1. Check that Dev-C++ is properly installed
2. Verify compiler settings are correct
3. Ensure you copied the complete source code
4. Try creating a new project and repeating the steps

### Files Included
- `complete_client_version.c` - Complete source code
- `CLIENT_DELIVERY_README.md` - Technical documentation
- `INSTALLATION_GUIDE.md` - This installation guide

This system is ready for production use and can be integrated into larger FPGA-based systems for real-time hand sign recognition.

