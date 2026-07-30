#ifndef LINUX_DEFS
#define LINUX_DEFS

typedef unsigned long long size_t;
typedef long long ssize_t;
typedef long off_t;
typedef int pid_t;
typedef long long time_t;
typedef int socklen_t;

#define MAX_ERRNO 4096
#define MAXFD 65536

/* ============================================================
 * Linux open(2) flags: common asm-generic / x86_64 values
 * ============================================================ */

#define O_ACCMODE     00000003
#define O_RDONLY      00000000
#define O_WRONLY      00000001
#define O_RDWR        00000002

#define O_CREAT       00000100
#define O_EXCL        00000200
#define O_NOCTTY      00000400
#define O_TRUNC       00001000
#define O_APPEND      00002000
#define O_NONBLOCK    00004000
#define O_NDELAY      O_NONBLOCK

#define O_DSYNC       00010000
#define O_ASYNC       00020000
#define FASYNC        00020000
#define O_DIRECT      00040000
#define O_LARGEFILE   00100000
#define O_DIRECTORY   00200000
#define O_NOFOLLOW    00400000
#define O_NOATIME     01000000
#define O_CLOEXEC     02000000

#define __O_SYNC      04000000
#define O_SYNC        (__O_SYNC | O_DSYNC)
#define O_RSYNC       O_SYNC

#define O_PATH        010000000

#define __O_TMPFILE   020000000
#define O_TMPFILE     (__O_TMPFILE | O_DIRECTORY)
#define O_TMPFILE_MASK (__O_TMPFILE | O_DIRECTORY | O_CREAT)


/* ============================================================
 * Linux mode bits for open(..., O_CREAT, mode)
 * ============================================================ */

#define S_ISUID  0004000
#define S_ISGID  0002000
#define S_ISVTX  0001000

#define S_IRWXU  0000700
#define S_IRUSR  0000400
#define S_IWUSR  0000200
#define S_IXUSR  0000100

#define S_IRWXG  0000070
#define S_IRGRP  0000040
#define S_IWGRP  0000020
#define S_IXGRP  0000010

#define S_IRWXO  0000007
#define S_IROTH  0000004
#define S_IWOTH  0000002
#define S_IXOTH  0000001

#define SEEK_SET 0  /* 从文件开头开始 */
#define SEEK_CUR 1  /* 从当前位置开始 */
#define SEEK_END 2  /* 从文件末尾开始 */

#define F_OK 0
#define X_OK 1
#define W_OK 2
#define R_OK 4

#ifndef EACCES
#define EACCES 13
#endif
#ifndef ENOENT
#define ENOENT 2
#endif
#ifndef EINVAL
#define EINVAL 22
#endif
#ifndef ENOTTY
#define ENOTTY 25
#endif
#ifndef ENOSYS
#define ENOSYS 38
#endif


/* ============================================================
 * Linux mmap prot
 * ============================================================ */

#define PROT_NONE       0x00000000
#define PROT_READ       0x00000001
#define PROT_WRITE      0x00000002
#define PROT_EXEC       0x00000004
#define PROT_SEM        0x00000008
#define PROT_GROWSDOWN  0x01000000
#define PROT_GROWSUP    0x02000000

/* ============================================================
 * Linux mmap flags
 * ============================================================ */

#define MAP_SHARED             0x00000001
#define MAP_PRIVATE            0x00000002
#define MAP_SHARED_VALIDATE    0x00000003
#define MAP_TYPE               0x0000000f

#define MAP_FIXED              0x00000010
#define MAP_ANONYMOUS          0x00000020
#define MAP_ANON               MAP_ANONYMOUS
#define MAP_32BIT              0x00000040  /* x86-64 specific */

#define MAP_GROWSDOWN          0x00000100
#define MAP_DENYWRITE          0x00000800
#define MAP_EXECUTABLE         0x00001000
#define MAP_LOCKED             0x00002000
#define MAP_NORESERVE          0x00004000
#define MAP_POPULATE           0x00008000
#define MAP_NONBLOCK           0x00010000
#define MAP_STACK              0x00020000
#define MAP_HUGETLB            0x00040000
#define MAP_SYNC               0x00080000
#define MAP_FIXED_NOREPLACE    0x00100000
#define MAP_UNINITIALIZED      0x04000000

#define MAP_HUGE_SHIFT         26
#define MAP_HUGE_MASK          0x3f
#define MAP_HUGE_2MB           (21 << MAP_HUGE_SHIFT)
#define MAP_HUGE_1GB           (30 << MAP_HUGE_SHIFT)

/* waitpid()/wait4() 常用 */
#define WNOHANG       0x00000001  /* 非阻塞，没有子进程变化则返回 0 */
#define WUNTRACED     0x00000002  /* 也报告 stopped 子进程 */
#define WCONTINUED    0x00000008  /* 也报告 continued 子进程 */

/* waitid() 常用 */
#define WSTOPPED      0x00000002  /* 等价于 WUNTRACED */
#define WEXITED       0x00000004  /* 报告已退出子进程 */
#define WNOWAIT       0x01000000  /* 保留 wait 状态，后续还能再 wait */

/* Linux-specific */
#define __WNOTHREAD   0x20000000u /* 不等待同线程组其他线程的子进程 */
#define __WALL        0x40000000u /* 等待所有子进程 */
#define __WCLONE      0x80000000u /* 只等待 clone 子进程 */

/* 正常退出：exit(code) / main return code */
#define WEXITSTATUS(status)   (((status) & 0xff00) >> 8)

/* 导致终止的信号编号 */
#define WTERMSIG(status)      ((status) & 0x7f)

/* 导致停止的信号编号 */
#define WSTOPSIG(status)      WEXITSTATUS(status)

/* 是否正常退出 */
#define WIFEXITED(status)     (WTERMSIG(status) == 0)

/* 是否被信号终止 */
#define WIFSIGNALED(status)   (((signed char)(((status) & 0x7f) + 1) >> 1) > 0)

/* 是否被停止 */
#define WIFSTOPPED(status)    (((status) & 0xff) == 0x7f)

/* 是否被 SIGCONT 恢复 */
#define WIFCONTINUED(status)  ((status) == 0xffff)

/* 是否 core dumped，非 POSIX，Linux 常见 */
#define WCOREDUMP(status)     ((status) & 0x80)

/* 构造正常退出 status */
#define W_EXITCODE(ret, sig)  (((ret) << 8) | (sig))

/* 构造 stopped status */
#define W_STOPCODE(sig)       (((sig) << 8) | 0x7f)

/* continued status */
#define W_CONTINUED           0xffff

#define WCOREFLAG     0x80
#define W_CONTINUED   0xffff

/* 正常退出：exit(code) */
#define ENCODE_EXIT(code) (((code) & 0xff) << 8)

/* 被信号终止：killed by signal */
#define ENCODE_SIGNALED(sig) ((sig) & 0x7f)

/* 被信号终止，并产生 core dump */
#define ENCODE_SIGNALED_CORE(sig) (((sig) & 0x7f) | WCOREFLAG)

/* 被信号停止 */
#define ENCODE_STOPPED(sig) ((((sig) & 0xff) << 8) | 0x7f)

/* 被 SIGCONT 恢复 */
#define ENCODE_CONTINUED() W_CONTINUED

// Arch prctl
#define ARCH_SET_FS 0x1002
#define ARCH_GET_FS 0x1003

// Timer
#define CLOCK_REALTIME            0
#define CLOCK_MONOTONIC           1
#define CLOCK_PROCESS_CPUTIME_ID  2
#define CLOCK_THREAD_CPUTIME_ID   3
#define CLOCK_MONOTONIC_RAW       4
#define CLOCK_REALTIME_COARSE     5
#define CLOCK_MONOTONIC_COARSE    6
#define CLOCK_BOOTTIME            7

#ifndef EFAULT
#define EFAULT 14
#endif

#endif
