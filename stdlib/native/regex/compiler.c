#include "compiler.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REGEX_MAX_INSTS 65536
#define REGEX_MAX_NODES 131072
#define REGEX_MAX_REPEAT 1024
#define REGEX_MAX_DEPTH 256
#define REGEX_MAX_GROUPS 256

typedef enum AstKind {
    AST_EMPTY = 0,
    AST_BYTE,
    AST_ANY,
    AST_CLASS,
    AST_ASSERT,
    AST_CONCAT,
    AST_ALT,
    AST_REPEAT,
    AST_GROUP
} AstKind;

typedef struct RegexAst {
    AstKind kind;
    uint8_t flags;
    uint8_t byte;
    uint8_t assertKind;
    bool greedy;
    int32_t classIdx;
    int32_t groupIdx;
    int32_t minRep;
    int32_t maxRep;
    struct RegexAst *left;
    struct RegexAst *right;
} RegexAst;

static void *defaultAlloc(void *ctx, size_t size)
{
    (void)ctx;
    return malloc(size ? size : 1);
}

static void *defaultCalloc(void *ctx, size_t count, size_t size)
{
    (void)ctx;
    return calloc(count ? count : 1, size ? size : 1);
}

static void *defaultRealloc(void *ctx, void *ptr, size_t size)
{
    (void)ctx;
    return realloc(ptr, size ? size : 1);
}

static void defaultFree(void *ctx, void *ptr)
{
    (void)ctx;
    free(ptr);
}

static RegexAlloc resolveAlloc(const RegexAlloc *alloc)
{
    if (alloc && alloc->alloc && alloc->calloc && alloc->realloc && alloc->free)
        return *alloc;
    return (RegexAlloc){
        .ctx = NULL,
        .alloc = defaultAlloc,
        .calloc = defaultCalloc,
        .realloc = defaultRealloc,
        .free = defaultFree,
    };
}

typedef struct ParserState {
    const char *pat;
    size_t len;
    size_t pos;
    uint32_t initOptions;
    uint32_t depth;

    RegexAlloc alloc;
    const RegexCompileSink *sink;

    RegexAst **nodes;
    size_t nodeCount;
    size_t nodeCap;

    size_t groupCount;
    int32_t instCount;

    bool hasError;
} ParserState;

static void setError(ParserState *p, size_t offset, const char *fmt, ...)
{
    if (p->hasError)
        return;
    p->hasError = true;
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (p->sink && p->sink->onError)
        p->sink->onError(p->sink->ctx, offset, buf);
}

static RegexAst *newAst(ParserState *p, AstKind kind)
{
    if (p->nodeCount >= REGEX_MAX_NODES) {
        setError(p, p->pos, "regex AST node limit exceeded");
        return NULL;
    }
    RegexAst *node = p->alloc.calloc(p->alloc.ctx, 1, sizeof(RegexAst));
    if (!node) {
        setError(p, p->pos, "out of memory");
        return NULL;
    }
    if (p->nodeCount == p->nodeCap) {
        size_t nextCap = p->nodeCap ? p->nodeCap * 2 : 64;
        RegexAst **next = p->alloc.realloc(
            p->alloc.ctx, p->nodes, nextCap * sizeof(RegexAst *));
        if (!next) {
            p->alloc.free(p->alloc.ctx, node);
            setError(p, p->pos, "out of memory");
            return NULL;
        }
        p->nodes = next;
        p->nodeCap = nextCap;
    }
    node->kind = kind;
    p->nodes[p->nodeCount++] = node;
    return node;
}

static int32_t addClass(ParserState *p, const RegexCharClass *cls)
{
    int32_t idx = p->sink->addClass(p->sink->ctx, cls);
    if (idx < 0)
        setError(p, p->pos, "out of memory");
    return idx;
}

static int32_t allocGroup(ParserState *p, const char *name, size_t nameLen)
{
    if (p->groupCount >= REGEX_MAX_GROUPS) {
        setError(p, p->pos, "too many capture groups (max %d)", REGEX_MAX_GROUPS);
        return -1;
    }
    if (p->sink->addGroup) {
        if (!p->sink->addGroup(p->sink->ctx, name, nameLen)) {
            setError(p, p->pos, "out of memory");
            return -1;
        }
    }
    size_t idx = ++p->groupCount;
    return (int32_t)idx;
}

static inline void classSetBit(RegexCharClass *cls, uint8_t b)
{
    cls->bits[b >> 6] |= (1ULL << (b & 63));
}

static void classAddRange(RegexCharClass *cls, uint8_t lo, uint8_t hi, bool icase)
{
    for (uint32_t c = lo; c <= hi; c++) {
        classSetBit(cls, (uint8_t)c);
        if (icase) {
            if (c >= 'a' && c <= 'z')
                classSetBit(cls, (uint8_t)(c - 'a' + 'A'));
            else if (c >= 'A' && c <= 'Z')
                classSetBit(cls, (uint8_t)(c - 'A' + 'a'));
        }
    }
}

static void classAddShorthand(RegexCharClass *cls, char kind)
{
    RegexCharClass tmp;
    memset(&tmp, 0, sizeof(tmp));
    switch (kind) {
    case 'd':
    case 'D':
        classAddRange(&tmp, '0', '9', false);
        break;
    case 'w':
    case 'W':
        classAddRange(&tmp, '0', '9', false);
        classAddRange(&tmp, 'A', 'Z', false);
        classAddRange(&tmp, 'a', 'z', false);
        classSetBit(&tmp, '_');
        break;
    case 's':
    case 'S':
        classSetBit(&tmp, ' ');
        classSetBit(&tmp, '\t');
        classSetBit(&tmp, '\n');
        classSetBit(&tmp, '\r');
        classSetBit(&tmp, '\f');
        classSetBit(&tmp, '\v');
        break;
    default:
        break;
    }
    if (kind == 'D' || kind == 'W' || kind == 'S') {
        for (int i = 0; i < 4; i++)
            cls->bits[i] |= ~tmp.bits[i];
    } else {
        for (int i = 0; i < 4; i++)
            cls->bits[i] |= tmp.bits[i];
    }
}

static uint8_t optionsToInstFlags(uint32_t opts)
{
    uint8_t f = REG_IFLAG_NONE;
    if (opts & REG_OPT_CASE_INSENSITIVE)
        f |= REG_IFLAG_ICASE;
    if (opts & REG_OPT_DOT_ALL)
        f |= REG_IFLAG_DOT_ALL;
    if (opts & REG_OPT_MULTILINE)
        f |= REG_IFLAG_MULTILINE;
    return f;
}

static int hexDigit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static bool parseClassAtom(ParserState *p, uint8_t *outByte, char *outShorthand)
{
    *outShorthand = 0;
    if (p->pos >= p->len)
        return false;

    char c = p->pat[p->pos++];
    if (c != '\\') {
        *outByte = (uint8_t)c;
        return true;
    }
    if (p->pos >= p->len) {
        setError(p, p->pos - 1, "trailing backslash in character class");
        return false;
    }
    char esc = p->pat[p->pos++];
    switch (esc) {
    case 'd':
    case 'D':
    case 'w':
    case 'W':
    case 's':
    case 'S':
        *outShorthand = esc;
        return true;
    case 'n':
        *outByte = '\n';
        return true;
    case 'r':
        *outByte = '\r';
        return true;
    case 't':
        *outByte = '\t';
        return true;
    case 'f':
        *outByte = '\f';
        return true;
    case 'v':
        *outByte = '\v';
        return true;
    case '0':
        *outByte = '\0';
        return true;
    case 'x': {
        if (p->pos + 2 > p->len) {
            setError(p, p->pos - 2, "invalid \\xHH escape in character class");
            return false;
        }
        int hi = hexDigit(p->pat[p->pos]);
        int lo = hexDigit(p->pat[p->pos + 1]);
        if (hi < 0 || lo < 0) {
            setError(p, p->pos - 2, "invalid hex digit in \\xHH escape");
            return false;
        }
        p->pos += 2;
        *outByte = (uint8_t)((hi << 4) | lo);
        return true;
    }
    default:
        *outByte = (uint8_t)esc;
        return true;
    }
}

static RegexAst *parseCharClass(ParserState *p, uint32_t opts)
{
    size_t startPos = p->pos;
    p->pos++; // skip '['
    bool negated = false;
    if (p->pos < p->len && p->pat[p->pos] == '^') {
        negated = true;
        p->pos++;
    }

    RegexCharClass cls;
    memset(&cls, 0, sizeof(cls));
    bool icase = (opts & REG_OPT_CASE_INSENSITIVE) != 0;

    bool first = true;
    while (p->pos < p->len) {
        if (p->pat[p->pos] == ']' && !first) {
            p->pos++;
            if (negated) {
                for (int i = 0; i < 4; i++)
                    cls.bits[i] = ~cls.bits[i];
            }
            int32_t idx = addClass(p, &cls);
            if (idx < 0)
                return NULL;
            RegexAst *node = newAst(p, AST_CLASS);
            if (!node)
                return NULL;
            node->classIdx = idx;
            node->flags = optionsToInstFlags(opts);
            return node;
        }
        first = false;

        uint8_t b1 = 0;
        char sh1 = 0;
        size_t atomPos = p->pos;
        if (!parseClassAtom(p, &b1, &sh1))
            return NULL;
        if (sh1) {
            classAddShorthand(&cls, sh1);
            continue;
        }

        if (p->pos + 1 < p->len && p->pat[p->pos] == '-' &&
            p->pat[p->pos + 1] != ']') {
            p->pos++; // skip '-'
            uint8_t b2 = 0;
            char sh2 = 0;
            if (!parseClassAtom(p, &b2, &sh2))
                return NULL;
            if (sh2) {
                setError(p, atomPos, "invalid character class range with shorthand");
                return NULL;
            }
            if (b2 < b1) {
                setError(p, atomPos, "character class range out of order");
                return NULL;
            }
            classAddRange(&cls, b1, b2, icase);
        } else {
            classAddRange(&cls, b1, b1, icase);
        }
    }

    setError(p, startPos, "unclosed character class '['");
    return NULL;
}

static RegexAst *parseAlt(ParserState *p, uint32_t opts);

static bool isFlagChar(char c)
{
    return c == 'i' || c == 'm' || c == 's' || c == 'U';
}

static uint32_t applyFlagChar(uint32_t opts, char c, bool enable)
{
    uint32_t bit = 0;
    switch (c) {
    case 'i':
        bit = REG_OPT_CASE_INSENSITIVE;
        break;
    case 'm':
        bit = REG_OPT_MULTILINE;
        break;
    case 's':
        bit = REG_OPT_DOT_ALL;
        break;
    case 'U':
        bit = REG_OPT_UNGREEDY;
        break;
    default:
        return opts;
    }
    return enable ? (opts | bit) : (opts & ~bit);
}

static RegexAst *parseGroup(ParserState *p, uint32_t *optsRef)
{
    size_t startPos = p->pos;
    p->pos++; // skip '('
    uint32_t innerOpts = *optsRef;
    int32_t groupIdx = -1;
    bool isFlagOnly = false;

    if (p->pos < p->len && p->pat[p->pos] == '?') {
        p->pos++;
        if (p->pos < p->len && p->pat[p->pos] == ':') {
            p->pos++; // non-capturing (?:...)
        } else if (p->pos < p->len &&
                   (p->pat[p->pos] == '<' || p->pat[p->pos] == 'P')) {
            if (p->pat[p->pos] == 'P') {
                p->pos++;
                if (p->pos >= p->len || p->pat[p->pos] != '<') {
                    setError(p, startPos, "expected '<' after '(?P'");
                    return NULL;
                }
            }
            p->pos++; // skip '<'
            size_t nameStart = p->pos;
            while (p->pos < p->len && p->pat[p->pos] != '>') {
                char ch = p->pat[p->pos];
                if (!(isalnum((unsigned char)ch) || ch == '_')) {
                    setError(p, p->pos, "invalid character in group name");
                    return NULL;
                }
                p->pos++;
            }
            if (p->pos >= p->len || p->pos == nameStart) {
                setError(p, startPos, "unterminated or empty group name");
                return NULL;
            }
            size_t nameLen = p->pos - nameStart;
            p->pos++; // skip '>'
            groupIdx = allocGroup(p, p->pat + nameStart, nameLen);
            if (groupIdx < 0)
                return NULL;
        } else {
            bool enable = true;
            bool sawFlag = false;
            while (p->pos < p->len &&
                   (isFlagChar(p->pat[p->pos]) || p->pat[p->pos] == '-')) {
                char fc = p->pat[p->pos++];
                if (fc == '-') {
                    if (!enable) {
                        setError(p, p->pos - 1, "duplicate '-' in group flags");
                        return NULL;
                    }
                    enable = false;
                    continue;
                }
                sawFlag = true;
                innerOpts = applyFlagChar(innerOpts, fc, enable);
            }
            if (!sawFlag || p->pos >= p->len) {
                setError(p, startPos, "invalid group extension syntax");
                return NULL;
            }
            if (p->pat[p->pos] == ')') {
                p->pos++;
                *optsRef = innerOpts;
                isFlagOnly = true;
            } else if (p->pat[p->pos] == ':') {
                p->pos++;
            } else {
                setError(p, p->pos, "expected ':' or ')' after group flags");
                return NULL;
            }
        }
    } else {
        groupIdx = allocGroup(p, NULL, 0);
        if (groupIdx < 0)
            return NULL;
    }

    if (isFlagOnly)
        return newAst(p, AST_EMPTY);

    if (++p->depth > REGEX_MAX_DEPTH) {
        setError(p, startPos, "regex nesting depth exceeded");
        return NULL;
    }
    RegexAst *body = parseAlt(p, innerOpts);
    p->depth--;
    if (!body)
        return NULL;

    if (p->pos >= p->len || p->pat[p->pos] != ')') {
        setError(p, startPos, "unclosed group '('");
        return NULL;
    }
    p->pos++; // skip ')'

    if (groupIdx >= 0) {
        RegexAst *grp = newAst(p, AST_GROUP);
        if (!grp)
            return NULL;
        grp->groupIdx = groupIdx;
        grp->left = body;
        return grp;
    }
    return body;
}

static RegexAst *parseEscape(ParserState *p, uint32_t opts)
{
    size_t escPos = p->pos;
    p->pos++; // skip '\'
    if (p->pos >= p->len) {
        setError(p, escPos, "trailing backslash in regex");
        return NULL;
    }

    char c = p->pat[p->pos++];
    switch (c) {
    case 'd':
    case 'D':
    case 'w':
    case 'W':
    case 's':
    case 'S': {
        RegexCharClass cls;
        memset(&cls, 0, sizeof(cls));
        classAddShorthand(&cls, c);
        int32_t idx = addClass(p, &cls);
        if (idx < 0)
            return NULL;
        RegexAst *node = newAst(p, AST_CLASS);
        if (!node)
            return NULL;
        node->classIdx = idx;
        node->flags = optionsToInstFlags(opts);
        return node;
    }
    case 'b':
    case 'B':
    case 'A':
    case 'z': {
        RegexAst *node = newAst(p, AST_ASSERT);
        if (!node)
            return NULL;
        if (c == 'b')
            node->assertKind = REG_ASSERT_WORD_BOUNDARY;
        else if (c == 'B')
            node->assertKind = REG_ASSERT_NOT_WORD_BOUNDARY;
        else if (c == 'A')
            node->assertKind = REG_ASSERT_TEXT_START;
        else
            node->assertKind = REG_ASSERT_TEXT_END;
        return node;
    }
    case 'n':
        c = '\n';
        break;
    case 'r':
        c = '\r';
        break;
    case 't':
        c = '\t';
        break;
    case 'f':
        c = '\f';
        break;
    case 'v':
        c = '\v';
        break;
    case '0':
        c = '\0';
        break;
    case 'x': {
        if (p->pos + 2 > p->len) {
            setError(p, escPos, "invalid \\xHH escape");
            return NULL;
        }
        int hi = hexDigit(p->pat[p->pos]);
        int lo = hexDigit(p->pat[p->pos + 1]);
        if (hi < 0 || lo < 0) {
            setError(p, escPos, "invalid hex digit in \\xHH escape");
            return NULL;
        }
        p->pos += 2;
        c = (char)((hi << 4) | lo);
        break;
    }
    default:
        break;
    }

    RegexAst *node = newAst(p, AST_BYTE);
    if (!node)
        return NULL;
    node->byte = (uint8_t)c;
    node->flags = optionsToInstFlags(opts);
    return node;
}

static bool parseRepeatCount(ParserState *p, int32_t *out)
{
    size_t start = p->pos;
    int64_t val = 0;
    while (p->pos < p->len && isdigit((unsigned char)p->pat[p->pos])) {
        val = val * 10 + (p->pat[p->pos] - '0');
        if (val > REGEX_MAX_REPEAT) {
            setError(p, start, "repetition count exceeds limit (%d)", REGEX_MAX_REPEAT);
            return false;
        }
        p->pos++;
    }
    if (p->pos == start)
        return false;
    *out = (int32_t)val;
    return true;
}

static RegexAst *parseAtom(ParserState *p, uint32_t *optsRef)
{
    if (p->pos >= p->len)
        return NULL;

    char c = p->pat[p->pos];
    switch (c) {
    case '|':
    case ')':
        return NULL;
    case '*':
    case '+':
    case '?':
        setError(p, p->pos, "nothing to repeat before '%c'", c);
        return NULL;
    case '{':
        setError(p, p->pos, "nothing to repeat before '{'");
        return NULL;
    case '(':
        return parseGroup(p, optsRef);
    case '[':
        return parseCharClass(p, *optsRef);
    case '\\':
        return parseEscape(p, *optsRef);
    case '.': {
        p->pos++;
        RegexAst *node = newAst(p, AST_ANY);
        if (!node)
            return NULL;
        node->flags = optionsToInstFlags(*optsRef);
        return node;
    }
    case '^': {
        p->pos++;
        RegexAst *node = newAst(p, AST_ASSERT);
        if (!node)
            return NULL;
        node->assertKind = REG_ASSERT_START;
        node->flags = optionsToInstFlags(*optsRef);
        return node;
    }
    case '$': {
        p->pos++;
        RegexAst *node = newAst(p, AST_ASSERT);
        if (!node)
            return NULL;
        node->assertKind = REG_ASSERT_END;
        node->flags = optionsToInstFlags(*optsRef);
        return node;
    }
    default: {
        p->pos++;
        RegexAst *node = newAst(p, AST_BYTE);
        if (!node)
            return NULL;
        node->byte = (uint8_t)c;
        node->flags = optionsToInstFlags(*optsRef);
        return node;
    }
    }
}

static RegexAst *parseQuantified(ParserState *p, uint32_t *optsRef)
{
    RegexAst *atom = parseAtom(p, optsRef);
    if (!atom)
        return NULL;

    if (p->pos >= p->len)
        return atom;

    size_t quantPos = p->pos;
    char q = p->pat[p->pos];
    int32_t minRep = 0;
    int32_t maxRep = 0;
    bool hasQuant = true;

    if (q == '*') {
        p->pos++;
        minRep = 0;
        maxRep = -1;
    } else if (q == '+') {
        p->pos++;
        minRep = 1;
        maxRep = -1;
    } else if (q == '?') {
        p->pos++;
        minRep = 0;
        maxRep = 1;
    } else if (q == '{') {
        size_t savePos = p->pos;
        p->pos++;
        if (!parseRepeatCount(p, &minRep)) {
            if (p->hasError)
                return NULL;
            p->pos = savePos;
            hasQuant = false;
        } else {
            if (p->pos < p->len && p->pat[p->pos] == ',') {
                p->pos++;
                if (p->pos < p->len && p->pat[p->pos] == '}') {
                    p->pos++;
                    maxRep = -1;
                } else if (parseRepeatCount(p, &maxRep) &&
                           p->pos < p->len && p->pat[p->pos] == '}') {
                    p->pos++;
                    if (maxRep < minRep) {
                        setError(p, savePos, "repetition min exceeds max");
                        return NULL;
                    }
                } else {
                    if (p->hasError)
                        return NULL;
                    setError(p, savePos, "malformed bounded repetition '{...}'");
                    return NULL;
                }
            } else if (p->pos < p->len && p->pat[p->pos] == '}') {
                p->pos++;
                maxRep = minRep;
            } else {
                setError(p, savePos, "unclosed or malformed repetition '{'");
                return NULL;
            }
        }
    } else {
        hasQuant = false;
    }

    if (!hasQuant)
        return atom;

    if (atom->kind == AST_EMPTY) {
        setError(p, quantPos, "nothing to repeat");
        return NULL;
    }

    if (atom->kind == AST_ASSERT) {
        setError(p, quantPos, "cannot quantify zero-width assertion");
        return NULL;
    }

    bool greedy = ((*optsRef) & REG_OPT_UNGREEDY) == 0;
    if (p->pos < p->len && p->pat[p->pos] == '?') {
        p->pos++;
        greedy = !greedy;
    }

    if (p->pos < p->len &&
        (p->pat[p->pos] == '*' || p->pat[p->pos] == '+' ||
         p->pat[p->pos] == '?' || p->pat[p->pos] == '{')) {
        setError(p, p->pos, "nested quantifier is invalid");
        return NULL;
    }

    RegexAst *rep = newAst(p, AST_REPEAT);
    if (!rep)
        return NULL;
    rep->left = atom;
    rep->minRep = minRep;
    rep->maxRep = maxRep;
    rep->greedy = greedy;
    return rep;
}

static RegexAst *parseConcat(ParserState *p, uint32_t opts)
{
    RegexAst *seq = NULL;
    while (p->pos < p->len) {
        char c = p->pat[p->pos];
        if (c == '|' || c == ')')
            break;
        RegexAst *item = parseQuantified(p, &opts);
        if (!item)
            return NULL;
        if (item->kind == AST_EMPTY)
            continue;
        if (!seq) {
            seq = item;
        } else {
            RegexAst *cat = newAst(p, AST_CONCAT);
            if (!cat)
                return NULL;
            cat->left = seq;
            cat->right = item;
            seq = cat;
        }
    }
    return seq ? seq : newAst(p, AST_EMPTY);
}

static RegexAst *parseAlt(ParserState *p, uint32_t opts)
{
    RegexAst *lhs = parseConcat(p, opts);
    if (!lhs)
        return NULL;

    while (p->pos < p->len && p->pat[p->pos] == '|') {
        p->pos++;
        RegexAst *rhs = parseConcat(p, opts);
        if (!rhs)
            return NULL;
        RegexAst *alt = newAst(p, AST_ALT);
        if (!alt)
            return NULL;
        alt->left = lhs;
        alt->right = rhs;
        lhs = alt;
    }
    return lhs;
}

static int32_t emitInst(ParserState *p, uint8_t op, uint8_t flags,
                        int32_t arg0, int32_t arg1)
{
    if (p->hasError)
        return -1;
    if (p->instCount >= REGEX_MAX_INSTS) {
        setError(p, p->pos, "compiled regex exceeds maximum instruction count");
        return -1;
    }
    int32_t pc = p->sink->emitInst(p->sink->ctx, op, flags, arg0, arg1);
    if (pc < 0) {
        setError(p, p->pos, "out of memory");
        return -1;
    }
    p->instCount++;
    return pc;
}

typedef enum CompileStage {
    CSTAGE_VISIT = 0,
    CSTAGE_ALT_RIGHT,
    CSTAGE_ALT_END,
    CSTAGE_GROUP_END,
    CSTAGE_REPEAT_MIN,
    CSTAGE_REPEAT_UNBOUNDED_END,
    CSTAGE_REPEAT_OPT,
    CSTAGE_REPEAT_OPT_END
} CompileStage;

typedef struct CompileFrame {
    CompileStage stage;
    const RegexAst *node;
    int32_t a;
    int32_t b;
    int32_t c;
    int32_t d;
} CompileFrame;

static bool pushCompileFrame(ParserState *p, CompileFrame **stack,
                             size_t *len, size_t *cap, CompileFrame f)
{
    if (*len == *cap) {
        size_t nextCap = *cap ? (*cap * 2) : 64;
        CompileFrame *next = p->alloc.realloc(
            p->alloc.ctx, *stack, nextCap * sizeof(CompileFrame));
        if (!next) {
            setError(p, p->pos, "out of memory");
            return false;
        }
        *stack = next;
        *cap = nextCap;
    }
    (*stack)[(*len)++] = f;
    return true;
}

static bool compileAst(ParserState *p, const RegexAst *root)
{
    if (!root || p->hasError)
        return false;

    CompileFrame *stack = NULL;
    size_t sp = 0;
    size_t cap = 0;
    bool ok = pushCompileFrame(p, &stack, &sp, &cap,
                               (CompileFrame){.stage = CSTAGE_VISIT, .node = root});

    while (ok && sp > 0) {
        if (p->hasError) {
            ok = false;
            break;
        }
        CompileFrame f = stack[--sp];
        switch (f.stage) {
        case CSTAGE_VISIT: {
            const RegexAst *node = f.node;
            if (!node) {
                ok = false;
                break;
            }
            switch (node->kind) {
            case AST_EMPTY:
                break;
            case AST_BYTE:
                if (emitInst(p, REG_OP_BYTE, node->flags, node->byte, 0) < 0)
                    ok = false;
                break;
            case AST_ANY:
                if (emitInst(p, REG_OP_ANY, node->flags, 0, 0) < 0)
                    ok = false;
                break;
            case AST_CLASS:
                if (emitInst(p, REG_OP_CLASS, node->flags, node->classIdx, 0) < 0)
                    ok = false;
                break;
            case AST_ASSERT:
                if (emitInst(p, REG_OP_ASSERT, node->flags, node->assertKind, 0) < 0)
                    ok = false;
                break;
            case AST_CONCAT:
                if (!pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_VISIT, .node = node->right}) ||
                    !pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_VISIT, .node = node->left})) {
                    ok = false;
                }
                break;
            case AST_ALT: {
                int32_t splitPc = emitInst(p, REG_OP_SPLIT, 0, 0, 0);
                if (splitPc < 0) {
                    ok = false;
                    break;
                }
                int32_t l1 = p->instCount;
                if (!pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_ALT_RIGHT,
                                                     .node = node->right,
                                                     .a = splitPc,
                                                     .b = l1}) ||
                    !pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_VISIT,
                                                     .node = node->left})) {
                    ok = false;
                }
                break;
            }
            case AST_GROUP: {
                int32_t openSlot = node->groupIdx * 2;
                int32_t closeSlot = openSlot + 1;
                if (emitInst(p, REG_OP_SAVE, 0, openSlot, 0) < 0) {
                    ok = false;
                    break;
                }
                if (!pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_GROUP_END,
                                                     .a = closeSlot}) ||
                    !pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_VISIT,
                                                     .node = node->left})) {
                    ok = false;
                }
                break;
            }
            case AST_REPEAT: {
                if (node->maxRep < 0) {
                    if (!pushCompileFrame(p, &stack, &sp, &cap,
                                          (CompileFrame){.stage = CSTAGE_REPEAT_MIN,
                                                         .node = node,
                                                         .a = node->minRep,
                                                         .b = -1})) {
                        ok = false;
                    }
                } else {
                    int32_t optCount = node->maxRep - node->minRep;
                    if (optCount > 0) {
                        if (!pushCompileFrame(p, &stack, &sp, &cap,
                                              (CompileFrame){.stage = CSTAGE_REPEAT_OPT,
                                                             .node = node,
                                                             .a = optCount})) {
                            ok = false;
                            break;
                        }
                    }
                    if (node->minRep > 0) {
                        if (!pushCompileFrame(p, &stack, &sp, &cap,
                                              (CompileFrame){.stage = CSTAGE_REPEAT_MIN,
                                                             .node = node,
                                                             .a = node->minRep,
                                                             .b = 0})) {
                            ok = false;
                        }
                    }
                }
                break;
            }
            }
            break;
        }
        case CSTAGE_ALT_RIGHT: {
            int32_t jmpPc = emitInst(p, REG_OP_JUMP, 0, 0, 0);
            if (jmpPc < 0) {
                ok = false;
                break;
            }
            int32_t l2 = p->instCount;
            if (!pushCompileFrame(p, &stack, &sp, &cap,
                                  (CompileFrame){.stage = CSTAGE_ALT_END,
                                                 .a = f.a,
                                                 .b = f.b,
                                                 .c = jmpPc,
                                                 .d = l2}) ||
                !pushCompileFrame(p, &stack, &sp, &cap,
                                  (CompileFrame){.stage = CSTAGE_VISIT,
                                                 .node = f.node})) {
                ok = false;
            }
            break;
        }
        case CSTAGE_ALT_END: {
            int32_t lend = p->instCount;
            p->sink->patchInst(p->sink->ctx, f.a, f.b, f.d);
            p->sink->patchInst(p->sink->ctx, f.c, lend, 0);
            break;
        }
        case CSTAGE_GROUP_END:
            if (emitInst(p, REG_OP_SAVE, 0, f.a, 0) < 0)
                ok = false;
            break;
        case CSTAGE_REPEAT_MIN: {
            const RegexAst *node = f.node;
            if (f.a > 0) {
                if (!pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_REPEAT_MIN,
                                                     .node = node,
                                                     .a = f.a - 1,
                                                     .b = f.b}) ||
                    !pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_VISIT,
                                                     .node = node->left})) {
                    ok = false;
                }
            } else if (f.b < 0) {
                int32_t loopPc = p->instCount;
                int32_t splitPc = emitInst(p, REG_OP_SPLIT, 0, 0, 0);
                if (splitPc < 0) {
                    ok = false;
                    break;
                }
                int32_t bodyPc = p->instCount;
                if (!pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_REPEAT_UNBOUNDED_END,
                                                     .a = splitPc,
                                                     .b = bodyPc,
                                                     .c = loopPc,
                                                     .d = node->greedy ? 1 : 0}) ||
                    !pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_VISIT,
                                                     .node = node->left})) {
                    ok = false;
                }
            }
            break;
        }
        case CSTAGE_REPEAT_UNBOUNDED_END: {
            if (emitInst(p, REG_OP_JUMP, 0, f.c, 0) < 0) {
                ok = false;
                break;
            }
            int32_t outPc = p->instCount;
            if (f.d)
                p->sink->patchInst(p->sink->ctx, f.a, f.b, outPc);
            else
                p->sink->patchInst(p->sink->ctx, f.a, outPc, f.b);
            break;
        }
        case CSTAGE_REPEAT_OPT: {
            const RegexAst *node = f.node;
            if (f.a <= 0)
                break;
            int32_t splitPc = emitInst(p, REG_OP_SPLIT, 0, 0, 0);
            if (splitPc < 0) {
                ok = false;
                break;
            }
            int32_t bodyPc = p->instCount;
            if (f.a > 1) {
                if (!pushCompileFrame(p, &stack, &sp, &cap,
                                      (CompileFrame){.stage = CSTAGE_REPEAT_OPT,
                                                     .node = node,
                                                     .a = f.a - 1})) {
                    ok = false;
                    break;
                }
            }
            if (!pushCompileFrame(p, &stack, &sp, &cap,
                                  (CompileFrame){.stage = CSTAGE_REPEAT_OPT_END,
                                                 .a = splitPc,
                                                 .b = bodyPc,
                                                 .d = node->greedy ? 1 : 0}) ||
                !pushCompileFrame(p, &stack, &sp, &cap,
                                  (CompileFrame){.stage = CSTAGE_VISIT,
                                                 .node = node->left})) {
                ok = false;
            }
            break;
        }
        case CSTAGE_REPEAT_OPT_END: {
            int32_t outPc = p->instCount;
            if (f.d)
                p->sink->patchInst(p->sink->ctx, f.a, f.b, outPc);
            else
                p->sink->patchInst(p->sink->ctx, f.a, outPc, f.b);
            break;
        }
        }
    }

    p->alloc.free(p->alloc.ctx, stack);
    return ok && !p->hasError;
}

static int16_t extractPrefixByte(ParserState *p, const RegexAst *root)
{
    if (!root)
        return -1;

    const RegexAst **stack = NULL;
    size_t sp = 0;
    size_t cap = 64;
    stack = p->alloc.alloc(p->alloc.ctx, cap * sizeof(const RegexAst *));
    if (!stack)
        return -1;

    stack[sp++] = root;
    int16_t prefix = -2;
    int16_t result = -1;

    while (sp > 0) {
        const RegexAst *node = stack[--sp];
        while (node) {
            switch (node->kind) {
            case AST_BYTE: {
                if ((node->flags & REG_IFLAG_ICASE) &&
                    isalpha((unsigned char)node->byte)) {
                    result = -1;
                    goto done;
                }
                int16_t b = (int16_t)node->byte;
                if (prefix == -2)
                    prefix = b;
                else if (prefix != b) {
                    result = -1;
                    goto done;
                }
                node = NULL;
                break;
            }
            case AST_GROUP:
            case AST_CONCAT:
                node = node->left;
                break;
            case AST_REPEAT:
                if (node->minRep > 0) {
                    node = node->left;
                } else {
                    result = -1;
                    goto done;
                }
                break;
            case AST_ALT:
                if (sp == cap) {
                    size_t nextCap = cap * 2;
                    const RegexAst **next = p->alloc.realloc(
                        p->alloc.ctx, stack, nextCap * sizeof(const RegexAst *));
                    if (!next) {
                        result = -1;
                        goto done;
                    }
                    stack = next;
                    cap = nextCap;
                }
                stack[sp++] = node->right;
                node = node->left;
                break;
            default:
                result = -1;
                goto done;
            }
        }
    }

    result = (prefix >= 0) ? prefix : -1;
done:
    p->alloc.free(p->alloc.ctx, stack);
    return result;
}

RegexCompileStatus regexCompileWithSink(
    const char *pattern,
    size_t len,
    uint32_t options,
    const RegexAlloc *alloc,
    const RegexCompileSink *sink)
{
    RegexCompileStatus status = {.ok = false, .groupCount = 0, .prefixByte = -1};
    if (!sink || !sink->emitInst || !sink->patchInst || !sink->addClass)
        return status;

    ParserState p;
    memset(&p, 0, sizeof(p));
    p.pat = pattern ? pattern : "";
    p.len = pattern ? len : 0;
    p.initOptions = options;
    p.alloc = resolveAlloc(alloc);
    p.sink = sink;

    RegexAst *root = parseAlt(&p, options);
    if (!p.hasError && p.pos < p.len)
        setError(&p, p.pos, "unexpected ')' in regex");

    if (!p.hasError && root) {
        if (emitInst(&p, REG_OP_SAVE, 0, 0, 0) >= 0 &&
            compileAst(&p, root) &&
            emitInst(&p, REG_OP_SAVE, 0, 1, 0) >= 0 &&
            emitInst(&p, REG_OP_MATCH, 0, 0, 0) >= 0) {
            status.ok = true;
            status.groupCount = p.groupCount;
            status.prefixByte = extractPrefixByte(&p, root);
        }
    }

    for (size_t i = 0; i < p.nodeCount; i++)
        p.alloc.free(p.alloc.ctx, p.nodes[i]);
    p.alloc.free(p.alloc.ctx, p.nodes);
    return status;
}

typedef struct ResultSinkCtx {
    RegexCompileResult *res;
    size_t instCap;
    size_t classCap;
    size_t groupCap;
} ResultSinkCtx;

static int32_t resultEmitInst(void *ctx, uint8_t op, uint8_t flags,
                              int32_t arg0, int32_t arg1)
{
    ResultSinkCtx *sc = ctx;
    RegexCompileResult *r = sc->res;
    if (r->instCount == sc->instCap) {
        size_t nextCap = sc->instCap ? sc->instCap * 2 : 64;
        RegexInst *next = realloc(r->insts, nextCap * sizeof(RegexInst));
        if (!next)
            return -1;
        r->insts = next;
        sc->instCap = nextCap;
    }
    int32_t pc = (int32_t)r->instCount++;
    r->insts[pc] = (RegexInst){
        .op = op, .flags = flags, .pad = 0, .arg0 = arg0, .arg1 = arg1};
    return pc;
}

static void resultPatchInst(void *ctx, int32_t pc, int32_t arg0, int32_t arg1)
{
    ResultSinkCtx *sc = ctx;
    sc->res->insts[pc].arg0 = arg0;
    sc->res->insts[pc].arg1 = arg1;
}

static int32_t resultAddClass(void *ctx, const RegexCharClass *cls)
{
    ResultSinkCtx *sc = ctx;
    RegexCompileResult *r = sc->res;
    for (size_t i = 0; i < r->classCount; i++) {
        if (memcmp(&r->classes[i], cls, sizeof(RegexCharClass)) == 0)
            return (int32_t)i;
    }
    if (r->classCount == sc->classCap) {
        size_t nextCap = sc->classCap ? sc->classCap * 2 : 16;
        RegexCharClass *next =
            realloc(r->classes, nextCap * sizeof(RegexCharClass));
        if (!next)
            return -1;
        r->classes = next;
        sc->classCap = nextCap;
    }
    r->classes[r->classCount] = *cls;
    return (int32_t)(r->classCount++);
}

static bool resultAddGroup(void *ctx, const char *name, size_t nameLen)
{
    ResultSinkCtx *sc = ctx;
    RegexCompileResult *r = sc->res;
    size_t idx = r->groupCount + 1;
    if (idx >= sc->groupCap) {
        size_t nextCap = sc->groupCap ? sc->groupCap * 2 : 16;
        while (nextCap <= idx)
            nextCap *= 2;
        char **next = realloc(r->groupNames, nextCap * sizeof(char *));
        if (!next)
            return false;
        memset(next + sc->groupCap, 0, (nextCap - sc->groupCap) * sizeof(char *));
        r->groupNames = next;
        sc->groupCap = nextCap;
    }
    if (name && nameLen > 0) {
        char *copy = malloc(nameLen + 1);
        if (!copy)
            return false;
        memcpy(copy, name, nameLen);
        copy[nameLen] = '\0';
        r->groupNames[idx] = copy;
    }
    r->groupCount = idx;
    return true;
}

static void resultOnError(void *ctx, size_t offset, const char *msg)
{
    ResultSinkCtx *sc = ctx;
    if (!sc->res->errorMsg) {
        sc->res->errorOffset = offset;
        sc->res->errorMsg = msg ? strdup(msg) : NULL;
    }
}

RegexCompileResult regexCompile(const char *pattern, size_t len, uint32_t options)
{
    RegexCompileResult out;
    memset(&out, 0, sizeof(out));
    out.prefixByte = -1;
    out.groupNames = calloc(1, sizeof(char *));
    if (!out.groupNames) {
        out.ok = false;
        out.errorMsg = strdup("out of memory");
        return out;
    }

    ResultSinkCtx sc = {
        .res = &out,
        .instCap = 0,
        .classCap = 0,
        .groupCap = out.groupNames ? 1 : 0,
    };
    RegexCompileSink sink = {
        .ctx = &sc,
        .emitInst = resultEmitInst,
        .patchInst = resultPatchInst,
        .addClass = resultAddClass,
        .addGroup = resultAddGroup,
        .onError = resultOnError,
    };

    RegexCompileStatus status =
        regexCompileWithSink(pattern, len, options, NULL, &sink);
    if (!status.ok) {
        out.ok = false;
        if (!out.errorMsg)
            out.errorMsg = strdup("regex syntax error");
        free(out.insts);
        out.insts = NULL;
        out.instCount = 0;
        free(out.classes);
        out.classes = NULL;
        out.classCount = 0;
        for (size_t i = 0; i <= out.groupCount && i < sc.groupCap; i++)
            free(out.groupNames[i]);
        free(out.groupNames);
        out.groupNames = NULL;
        out.groupCount = 0;
        return out;
    }

    out.ok = true;
    out.groupCount = status.groupCount;
    out.prefixByte = status.prefixByte;
    return out;
}

void regexFreeResult(RegexCompileResult *res)
{
    if (!res)
        return;
    free(res->insts);
    free(res->classes);
    if (res->groupNames) {
        for (size_t i = 0; i <= res->groupCount; i++)
            free(res->groupNames[i]);
        free(res->groupNames);
    }
    free(res->errorMsg);
    memset(res, 0, sizeof(*res));
    res->prefixByte = -1;
}
