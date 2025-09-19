/*
 * PT_REGS 兼容性头文件
 * 
 * 这个头文件提供了跨架构的 PT_REGS 宏定义，用于在 kprobe 处理函数中
 * 访问函数参数和返回值。如果系统中已经定义了这些宏，则使用系统的定义。
 * 
 * 支持的架构：
 * - x86_64
 * - ARM64 (AArch64)
 * - ARM32
 * - 其他通用架构
 */

#ifndef _PT_REGS_COMPAT_H
#define _PT_REGS_COMPAT_H

// 检查是否已经定义了 PT_REGS 宏，如果没有则定义它们
#ifndef PT_REGS_PARM1

#if defined(CONFIG_X86_64)
/*
 * x86_64 架构的寄存器映射：
 * - 参数1-6: rdi, rsi, rdx, rcx, r8, r9
 * - 返回值: rax
 */
#define PT_REGS_PARM1(x) ((x)->di)
#define PT_REGS_PARM2(x) ((x)->si)
#define PT_REGS_PARM3(x) ((x)->dx)
#define PT_REGS_PARM4(x) ((x)->cx)
#define PT_REGS_PARM5(x) ((x)->r8)
#define PT_REGS_PARM6(x) ((x)->r9)
#define PT_REGS_RET(x) ((x)->ax)
#define PT_REGS_SET_RET(x, val) ((x)->ax = (val))

#elif defined(CONFIG_ARM64)
/*
 * ARM64 架构的寄存器映射：
 * - 参数1-6: x0-x5
 * - 返回值: x0
 */
#define PT_REGS_PARM1(x) ((x)->regs[0])
#define PT_REGS_PARM2(x) ((x)->regs[1])
#define PT_REGS_PARM3(x) ((x)->regs[2])
#define PT_REGS_PARM4(x) ((x)->regs[3])
#define PT_REGS_PARM5(x) ((x)->regs[4])
#define PT_REGS_PARM6(x) ((x)->regs[5])
#define PT_REGS_RET(x) ((x)->regs[0])
#define PT_REGS_SET_RET(x, val) ((x)->regs[0] = (val))

#elif defined(CONFIG_ARM)
/*
 * ARM32 架构的寄存器映射：
 * - 参数1-4: r0-r3
 * - 返回值: r0
 */
#define PT_REGS_PARM1(x) ((x)->ARM_r0)
#define PT_REGS_PARM2(x) ((x)->ARM_r1)
#define PT_REGS_PARM3(x) ((x)->ARM_r2)
#define PT_REGS_PARM4(x) ((x)->ARM_r3)
#define PT_REGS_PARM5(x) ((x)->ARM_r4)
#define PT_REGS_PARM6(x) ((x)->ARM_r5)
#define PT_REGS_RET(x) ((x)->ARM_r0)
#define PT_REGS_SET_RET(x, val) ((x)->ARM_r0 = (val))

#else
/*
 * 通用架构的寄存器映射：
 * - 大多数架构使用 regs[0] 作为第一个参数和返回值
 * - 这是一个通用的回退方案
 */
#define PT_REGS_PARM1(x) ((x)->regs[0])
#define PT_REGS_PARM2(x) ((x)->regs[1])
#define PT_REGS_PARM3(x) ((x)->regs[2])
#define PT_REGS_PARM4(x) ((x)->regs[3])
#define PT_REGS_PARM5(x) ((x)->regs[4])
#define PT_REGS_PARM6(x) ((x)->regs[5])
#define PT_REGS_RET(x) ((x)->regs[0])
#define PT_REGS_SET_RET(x, val) ((x)->regs[0] = (val))

#endif // 架构选择

#endif // !PT_REGS_PARM1

// 验证宏是否正确定义
#ifndef PT_REGS_PARM1
#error "PT_REGS_PARM1 macro not defined for this architecture"
#endif

#ifndef PT_REGS_SET_RET
#error "PT_REGS_SET_RET macro not defined for this architecture"
#endif

#endif // _PT_REGS_COMPAT_H
