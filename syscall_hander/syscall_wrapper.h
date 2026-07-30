#ifndef SYSCALL_WRAPPER_H
#define SYSCALL_WRAPPER_H

#define SYSCALL_WRAP0(Name) \
    static inline int64_t sys_##Name##_wrap(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) { \
        (void)arg1; \
        (void)arg2; \
        (void)arg3; \
        (void)arg4; \
        (void)arg5; \
        (void)arg6; \
        return (int64_t)sys_##Name(); \
    }

#define SYSCALL_WRAP1(Name, Type1) \
    static inline int64_t sys_##Name##_wrap(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) { \
        (void)arg2; \
        (void)arg3; \
        (void)arg4; \
        (void)arg5; \
        (void)arg6; \
        return (int64_t)sys_##Name((Type1)arg1); \
    }

#define SYSCALL_WRAP2(Name, Type1, Type2) \
    static inline int64_t sys_##Name##_wrap(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) { \
        (void)arg3; \
        (void)arg4; \
        (void)arg5; \
        (void)arg6; \
        return (int64_t)sys_##Name((Type1)arg1, (Type2)arg2); \
    }

#define SYSCALL_WRAP3(Name, Type1, Type2, Type3) \
    static inline int64_t sys_##Name##_wrap(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) { \
        (void)arg4; \
        (void)arg5; \
        (void)arg6; \
        return (int64_t)sys_##Name((Type1)arg1, (Type2)arg2, (Type3)arg3); \
    }

#define SYSCALL_WRAP4(Name, Type1, Type2, Type3, Type4) \
    static inline int64_t sys_##Name##_wrap(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) { \
        (void)arg5; \
        (void)arg6; \
        return (int64_t)sys_##Name((Type1)arg1, (Type2)arg2, (Type3)arg3, (Type4)arg4); \
    }

#define SYSCALL_WRAP5(Name, Type1, Type2, Type3, Type4, Type5) \
    static inline int64_t sys_##Name##_wrap(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) { \
        (void)arg6; \
        return (int64_t)sys_##Name((Type1)arg1, (Type2)arg2, (Type3)arg3, (Type4)arg4, (Type5)arg5); \
    }

#define SYSCALL_WRAP6(Name, Type1, Type2, Type3, Type4, Type5, Type6) \
    static inline int64_t sys_##Name##_wrap(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) { \
        return (int64_t)sys_##Name((Type1)arg1, (Type2)arg2, (Type3)arg3, (Type4)arg4, (Type5)arg5, (Type6)arg6); \
    }

#endif