
#ifndef QES_PP_H
#define QES_PP_H

/*
 * QES 预处理器工具
 *
 * 支持：
 *   MSVC 2017
 *   GCC
 *   Clang
 *
 * C++11
 * 最多支持 16 个宏参数
 */

/* ============================================================
  * 1. 编译器兼容层
  * ============================================================ */

#if defined(_MSC_VER) && !defined(__clang__)
// MSVC 传统预处理器兼容展开
#define QES_PP_EXPAND(x) x
#define QES_PP_EXPAND_ARGS(args) QES_PP_EXPAND args
#else
#define QES_PP_EXPAND(x) x
#define QES_PP_EXPAND_ARGS(args) args
#endif


/* ============================================================
 * 2. 宏拼接
 * ============================================================ */

#define QES_PP_CAT(a, b) QES_PP_CAT_I(a, b)
#define QES_PP_CAT_I(a, b) a##b

#define QES_PP_CAT3(a, b, c) QES_PP_CAT(a, QES_PP_CAT(b, c))

#define QES_PP_CAT5(a, b, c, d, e) \
    QES_PP_CAT(a, QES_PP_CAT(b, QES_PP_CAT(c, QES_PP_CAT(d, e))))


/* ============================================================
 * 3. 参数数量计算
 *
 * 支持 1~16 个参数
 * ============================================================ */

#define QES_PP_ARG_N( \
    _1,  _2,  _3,  _4,  _5,  _6,  _7,  _8, \
    _9,  _10, _11, _12, _13, _14, _15, _16, N, ...) N

#define QES_PP_RSEQ_N() \
    16, 15, 14, 13, 12, 11, 10, 9, \
    8, 7, 6, 5, 4, 3, 2, 1, 0

#define QES_PP_NARG(...) \
    QES_PP_NARG_I(__VA_ARGS__, QES_PP_RSEQ_N())

#define QES_PP_NARG_I(...) \
    QES_PP_EXPAND(QES_PP_ARG_N(__VA_ARGS__))


/* ============================================================
 * 4. 逗号控制
 * ============================================================ */

#define QES_PP_COMMA()

#define QES_PP_COMMA_IF_0
#define QES_PP_COMMA_IF_1 ,
#define QES_PP_COMMA_IF_2 ,
#define QES_PP_COMMA_IF_3 ,
#define QES_PP_COMMA_IF_4 ,
#define QES_PP_COMMA_IF_5 ,
#define QES_PP_COMMA_IF_6 ,
#define QES_PP_COMMA_IF_7 ,
#define QES_PP_COMMA_IF_8 ,
#define QES_PP_COMMA_IF_9 ,
#define QES_PP_COMMA_IF_10 ,
#define QES_PP_COMMA_IF_11 ,
#define QES_PP_COMMA_IF_12 ,
#define QES_PP_COMMA_IF_13 ,
#define QES_PP_COMMA_IF_14 ,
#define QES_PP_COMMA_IF_15 ,

#define QES_PP_COMMA_IF(n) \
    QES_PP_CAT(QES_PP_COMMA_IF_, n)


/* ============================================================
 * 4.1 空参数检测
 *
 * QES_PP_IS_EMPTY(...)：__VA_ARGS__ 为空时展开为 1，否则为 0
 *
 * 用于 PB(eventName) 这类"无参数事件"的分派。
 * 注意：NARG 无法区分"空"与"1 个空参数"，必须走这里的探测。
 * ============================================================ */

// 参数列表含逗号（>=2 个参数）时为 1，单参数/空为 0
#define QES_PP_HAS_COMMA(...) \
    QES_PP_EXPAND(QES_PP_ARG_N(__VA_ARGS__, \
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0))

#define QES_PP_TRIGGER_PARENTHESIS(...) ,

#define QES_PP_IS_EMPTY(...) \
    QES_PP_IS_EMPTY_I( \
        QES_PP_HAS_COMMA(__VA_ARGS__), \
        QES_PP_HAS_COMMA(QES_PP_TRIGGER_PARENTHESIS __VA_ARGS__), \
        QES_PP_HAS_COMMA(__VA_ARGS__ (/*empty*/)), \
        QES_PP_HAS_COMMA(QES_PP_TRIGGER_PARENTHESIS __VA_ARGS__ (/*empty*/)))

#define QES_PP_IS_EMPTY_I(_0, _1, _2, _3) \
    QES_PP_HAS_COMMA(QES_PP_CAT5(QES_PP_IS_EMPTY_CASE_, _0, _1, _2, _3))

#define QES_PP_IS_EMPTY_CASE_0001 ,


/* ============================================================
 * 5. FOR_EACH_I
 *
 * 回调格式：
 *
 *   m(r, data, index, element)
 *
 * 例如：
 *
 *   QES_PP_FOR_EACH_I(MACRO, _, int, double, float)
 *
 * 展开：
 *
 *   MACRO(0, _, 0, int)
 *   MACRO(0, _, 1, double)
 *   MACRO(0, _, 2, float)
 *
 * ============================================================ */

#define QES_PP_FOR_EACH_I(m, d, ...) \
    QES_PP_EXPAND( \
        QES_PP_CAT(QES_PP_FOR_EACH_I_, QES_PP_NARG(__VA_ARGS__))(m, d, __VA_ARGS__) \
    )


/* ============================================================
 * 6. FOR_EACH_I 具体展开
 * ============================================================ */

#define QES_PP_FOR_EACH_I_1(m, d, a1) \
    m(0, d, 0, a1)

#define QES_PP_FOR_EACH_I_2(m, d, a1, a2) \
    m(0, d, 0, a1) m(0, d, 1, a2)

#define QES_PP_FOR_EACH_I_3(m, d, a1, a2, a3) \
    m(0, d, 0, a1) m(0, d, 1, a2) m(0, d, 2, a3)

#define QES_PP_FOR_EACH_I_4(m, d, a1, a2, a3, a4) \
    m(0, d, 0, a1) m(0, d, 1, a2) m(0, d, 2, a3) m(0, d, 3, a4)

#define QES_PP_FOR_EACH_I_5(m, d, a1, a2, a3, a4, a5) \
    QES_PP_FOR_EACH_I_4(m, d, a1, a2, a3, a4) m(0, d, 4, a5)

#define QES_PP_FOR_EACH_I_6(m, d, a1, a2, a3, a4, a5, a6) \
    QES_PP_FOR_EACH_I_5(m, d, a1, a2, a3, a4, a5) m(0, d, 5, a6)

#define QES_PP_FOR_EACH_I_7(m, d, a1, a2, a3, a4, a5, a6, a7) \
    QES_PP_FOR_EACH_I_6(m, d, a1, a2, a3, a4, a5, a6) m(0, d, 6, a7)

#define QES_PP_FOR_EACH_I_8(m, d, a1, a2, a3, a4, a5, a6, a7, a8) \
    QES_PP_FOR_EACH_I_7(m, d, a1, a2, a3, a4, a5, a6, a7) m(0, d, 7, a8)

#define QES_PP_FOR_EACH_I_9(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9) \
    QES_PP_FOR_EACH_I_8(m, d, a1, a2, a3, a4, a5, a6, a7, a8) m(0, d, 8, a9)

#define QES_PP_FOR_EACH_I_10(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10) \
    QES_PP_FOR_EACH_I_9(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9) m(0, d, 9, a10)

#define QES_PP_FOR_EACH_I_11(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11) \
    QES_PP_FOR_EACH_I_10(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10) m(0, d, 10, a11)

#define QES_PP_FOR_EACH_I_12(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12) \
    QES_PP_FOR_EACH_I_11(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11) m(0, d, 11, a12)

#define QES_PP_FOR_EACH_I_13(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13) \
    QES_PP_FOR_EACH_I_12(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12) m(0, d, 12, a13)

#define QES_PP_FOR_EACH_I_14(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14) \
    QES_PP_FOR_EACH_I_13(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13) m(0, d, 13, a14)

#define QES_PP_FOR_EACH_I_15(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15) \
    QES_PP_FOR_EACH_I_14(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14) m(0, d, 14, a15)

#define QES_PP_FOR_EACH_I_16(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16) \
    QES_PP_FOR_EACH_I_15(m, d, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15) m(0, d, 15, a16)


#endif // QES_PP_H
