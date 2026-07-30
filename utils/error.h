#ifndef ERROR_H
#define ERROR_H

inline static int RtlWin32ErrorToPosix(int Error) {
    return Error;
}

#endif