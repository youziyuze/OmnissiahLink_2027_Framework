#ifndef BSP_COMPILER_H
#define BSP_COMPILER_H

/* 兼容 Keil ARMCC/ARMCLANG 与 GCC 的弱符号属性，用于可被用户覆盖的钩子。 */
#if defined(__CC_ARM)
  #define BSP_WEAK __weak
#elif defined(__ARMCC_VERSION)
  #define BSP_WEAK __attribute__((weak))
#elif defined(__GNUC__)
  #define BSP_WEAK __attribute__((weak))
#else
  #define BSP_WEAK
#endif

#endif
