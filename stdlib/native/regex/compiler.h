#ifndef CXY_REGEX_COMPILER_H
#define CXY_REGEX_COMPILER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum RegexOptions {
    REG_OPT_NONE = 0,
    REG_OPT_CASE_INSENSITIVE = 1 << 0,
    REG_OPT_MULTILINE = 1 << 1,
    REG_OPT_DOT_ALL = 1 << 2,
    REG_OPT_GLOBAL = 1 << 3,
    REG_OPT_UNGREEDY = 1 << 4
};

enum RegexOp {
    REG_OP_BYTE = 0,
    REG_OP_ANY = 1,
    REG_OP_CLASS = 2,
    REG_OP_JUMP = 3,
    REG_OP_SPLIT = 4,
    REG_OP_SAVE = 5,
    REG_OP_ASSERT = 6,
    REG_OP_MATCH = 7
};

enum RegexInstFlags {
    REG_IFLAG_NONE = 0,
    REG_IFLAG_ICASE = 1 << 0,
    REG_IFLAG_DOT_ALL = 1 << 1,
    REG_IFLAG_MULTILINE = 1 << 2
};

enum RegexAssertKind {
    REG_ASSERT_START = 0,
    REG_ASSERT_END = 1,
    REG_ASSERT_WORD_BOUNDARY = 2,
    REG_ASSERT_NOT_WORD_BOUNDARY = 3,
    REG_ASSERT_TEXT_START = 4,
    REG_ASSERT_TEXT_END = 5
};

typedef struct RegexInst {
    uint8_t op;
    uint8_t flags;
    uint16_t pad;
    int32_t arg0;
    int32_t arg1;
} RegexInst;

typedef struct RegexCharClass {
    uint64_t bits[4];
} RegexCharClass;

typedef struct RegexAlloc {
    void *ctx;
    void *(*alloc)(void *ctx, size_t size);
    void *(*calloc)(void *ctx, size_t count, size_t size);
    void *(*realloc)(void *ctx, void *ptr, size_t size);
    void (*free)(void *ctx, void *ptr);
} RegexAlloc;

typedef struct RegexCompileSink {
    void *ctx;
    int32_t (*emitInst)(void *ctx, uint8_t op, uint8_t flags, int32_t arg0, int32_t arg1);
    void (*patchInst)(void *ctx, int32_t pc, int32_t arg0, int32_t arg1);
    int32_t (*addClass)(void *ctx, const RegexCharClass *cls);
    void (*addGroup)(void *ctx, const char *name, size_t nameLen);
    void (*onError)(void *ctx, size_t offset, const char *msg);
} RegexCompileSink;

typedef struct RegexCompileStatus {
    bool ok;
    size_t groupCount;
    int16_t prefixByte;
} RegexCompileStatus;

typedef struct RegexCompileResult {
    bool ok;
    RegexInst *insts;
    size_t instCount;
    RegexCharClass *classes;
    size_t classCount;
    size_t groupCount;
    char **groupNames;
    int16_t prefixByte;
    char *errorMsg;
    size_t errorOffset;
} RegexCompileResult;

RegexCompileStatus regexCompileWithSink(
    const char *pattern,
    size_t len,
    uint32_t options,
    const RegexAlloc *alloc,
    const RegexCompileSink *sink);

RegexCompileResult regexCompile(const char *pattern, size_t len, uint32_t options);
void regexFreeResult(RegexCompileResult *res);

#ifdef __cplusplus
}
#endif

#endif // CXY_REGEX_COMPILER_H
