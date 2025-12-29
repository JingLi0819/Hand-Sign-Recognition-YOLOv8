#include "yolo_engine.h"
#include <string.h>

// 内存管理模块实现

/**
 * 初始化内存池
 * @param pool 内存池指针
 * @param buffer_size 缓冲区大小
 * @return 0表示成功，负数表示错误
 */
int memory_pool_init(memory_pool_t* pool, size_t buffer_size) {
    if (!pool || buffer_size == 0) {
        return YOLO_ERROR_INVALID_INPUT;
    }
    
    // 分配主缓冲区
    pool->buffer_a = (float*)malloc(buffer_size * sizeof(float));
    if (!pool->buffer_a) {
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 分配辅助缓冲区
    pool->buffer_b = (float*)malloc(buffer_size * sizeof(float));
    if (!pool->buffer_b) {
        free(pool->buffer_a);
        pool->buffer_a = NULL;
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 分配权重缓存
    pool->weight_cache = (float*)malloc(buffer_size * sizeof(float));
    if (!pool->weight_cache) {
        free(pool->buffer_a);
        free(pool->buffer_b);
        pool->buffer_a = NULL;
        pool->buffer_b = NULL;
        return YOLO_ERROR_MEMORY_ALLOC;
    }
    
    // 初始化缓冲区为0
    memset(pool->buffer_a, 0, buffer_size * sizeof(float));
    memset(pool->buffer_b, 0, buffer_size * sizeof(float));
    memset(pool->weight_cache, 0, buffer_size * sizeof(float));
    
    pool->buffer_size = buffer_size;
    pool->current_buffer = 0;  // 从buffer_a开始
    
    printf("Memory pool initialized: %.2f MB per buffer\n", 
           (buffer_size * sizeof(float)) / (1024.0f * 1024.0f));
    
    return YOLO_SUCCESS;
}

/**
 * 清理内存池
 * @param pool 内存池指针
 */
void memory_pool_cleanup(memory_pool_t* pool) {
    if (!pool) {
        return;
    }
    
    if (pool->buffer_a) {
        free(pool->buffer_a);
        pool->buffer_a = NULL;
    }
    
    if (pool->buffer_b) {
        free(pool->buffer_b);
        pool->buffer_b = NULL;
    }
    
    if (pool->weight_cache) {
        free(pool->weight_cache);
        pool->weight_cache = NULL;
    }
    
    pool->buffer_size = 0;
    pool->current_buffer = 0;
    
    printf("Memory pool cleaned up\n");
}

/**
 * 获取当前缓冲区
 * @param pool 内存池指针
 * @return 当前缓冲区指针
 */
float* memory_pool_get_buffer(memory_pool_t* pool) {
    if (!pool) {
        return NULL;
    }
    
    return (pool->current_buffer == 0) ? pool->buffer_a : pool->buffer_b;
}

/**
 * 切换缓冲区
 * @param pool 内存池指针
 */
void memory_pool_switch_buffer(memory_pool_t* pool) {
    if (!pool) {
        return;
    }
    
    pool->current_buffer = 1 - pool->current_buffer;  // 0->1, 1->0
}

/**
 * 获取权重缓存
 * @param pool 内存池指针
 * @return 权重缓存指针
 */
float* memory_pool_get_weight_cache(memory_pool_t* pool) {
    if (!pool) {
        return NULL;
    }
    
    return pool->weight_cache;
}

/**
 * 重置内存池（清零所有缓冲区）
 * @param pool 内存池指针
 */
void memory_pool_reset(memory_pool_t* pool) {
    if (!pool) {
        return;
    }
    
    if (pool->buffer_a) {
        memset(pool->buffer_a, 0, pool->buffer_size * sizeof(float));
    }
    
    if (pool->buffer_b) {
        memset(pool->buffer_b, 0, pool->buffer_size * sizeof(float));
    }
    
    if (pool->weight_cache) {
        memset(pool->weight_cache, 0, pool->buffer_size * sizeof(float));
    }
    
    pool->current_buffer = 0;
}

/**
 * 获取内存池使用统计
 * @param pool 内存池指针
 * @param total_size 总大小输出
 * @param used_size 已使用大小输出
 * @param free_size 空闲大小输出
 */
void memory_pool_get_stats(memory_pool_t* pool, size_t* total_size, size_t* used_size, size_t* free_size) {
    if (!pool) {
        if (total_size) *total_size = 0;
        if (used_size) *used_size = 0;
        if (free_size) *free_size = 0;
        return;
    }
    
    size_t total = pool->buffer_size * 3 * sizeof(float);  // 三个缓冲区
    
    if (total_size) *total_size = total;
    if (used_size) *used_size = total;  // 简化：假设全部使用
    if (free_size) *free_size = 0;
}

/**
 * 打印内存池信息
 * @param pool 内存池指针
 */
void memory_pool_print_info(memory_pool_t* pool) {
    if (!pool) {
        printf("Memory pool: NULL\n");
        return;
    }
    
    size_t total_size = pool->buffer_size * 3 * sizeof(float);
    float total_mb = total_size / (1024.0f * 1024.0f);
    
    printf("Memory Pool Info:\n");
    printf("  Buffer size: %zu elements\n", pool->buffer_size);
    printf("  Total memory: %.2f MB\n", total_mb);
    printf("  Current buffer: %c\n", (pool->current_buffer == 0) ? 'A' : 'B');
    printf("  Buffer A: %p\n", (void*)pool->buffer_a);
    printf("  Buffer B: %p\n", (void*)pool->buffer_b);
    printf("  Weight cache: %p\n", (void*)pool->weight_cache);
}

/**
 * 内存对齐分配
 * @param size 分配大小
 * @param alignment 对齐字节数
 * @return 对齐的内存指针
 */
void* aligned_malloc(size_t size, size_t alignment) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        // 对齐必须是2的幂
        return NULL;
    }
    
    void* ptr = malloc(size + alignment - 1 + sizeof(void*));
    if (!ptr) {
        return NULL;
    }
    
    // 计算对齐地址
    uintptr_t addr = (uintptr_t)ptr + sizeof(void*);
    uintptr_t aligned_addr = (addr + alignment - 1) & ~(alignment - 1);
    
    // 存储原始指针用于释放
    *((void**)(aligned_addr - sizeof(void*))) = ptr;
    
    return (void*)aligned_addr;
}

/**
 * 释放对齐分配的内存
 * @param ptr 对齐的内存指针
 */
void aligned_free(void* ptr) {
    if (!ptr) {
        return;
    }
    
    // 获取原始指针
    void* original_ptr = *((void**)((uintptr_t)ptr - sizeof(void*)));
    free(original_ptr);
}

/**
 * 优化的内存复制（针对FPGA优化）
 * @param dst 目标地址
 * @param src 源地址
 * @param size 复制大小（字节）
 */
void optimized_memcpy(void* dst, const void* src, size_t size) {
    if (!dst || !src || size == 0) {
        return;
    }
    
    // 检查是否对齐到4字节边界
    if (((uintptr_t)dst & 3) == 0 && ((uintptr_t)src & 3) == 0 && (size & 3) == 0) {
        // 4字节对齐复制
        uint32_t* dst32 = (uint32_t*)dst;
        const uint32_t* src32 = (const uint32_t*)src;
        size_t count = size / 4;
        
        for (size_t i = 0; i < count; i++) {
            dst32[i] = src32[i];
        }
    } else {
        // 回退到标准memcpy
        memcpy(dst, src, size);
    }
}

/**
 * 优化的内存设置（针对FPGA优化）
 * @param ptr 内存地址
 * @param value 设置值
 * @param size 设置大小（字节）
 */
void optimized_memset(void* ptr, int value, size_t size) {
    if (!ptr || size == 0) {
        return;
    }
    
    // 检查是否对齐到4字节边界
    if (((uintptr_t)ptr & 3) == 0 && (size & 3) == 0) {
        // 4字节对齐设置
        uint32_t* ptr32 = (uint32_t*)ptr;
        uint32_t value32 = (uint32_t)value | ((uint32_t)value << 8) | 
                          ((uint32_t)value << 16) | ((uint32_t)value << 24);
        size_t count = size / 4;
        
        for (size_t i = 0; i < count; i++) {
            ptr32[i] = value32;
        }
    } else {
        // 回退到标准memset
        memset(ptr, value, size);
    }
}

/**
 * 内存使用情况检查
 * @return 当前内存使用量（字节）
 */
size_t get_memory_usage(void) {
    // 在实际FPGA系统中，这里应该查询系统内存使用情况
    // 这里返回一个模拟值
    return 0;
}

/**
 * 检查内存是否足够
 * @param required_size 需要的内存大小
 * @return 1表示足够，0表示不足
 */
int check_memory_available(size_t required_size) {
    // 在实际FPGA系统中，这里应该检查可用内存
    // 这里简化为总是返回足够
    (void)required_size;  // 避免未使用参数警告
    return 1;
}

