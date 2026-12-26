#include "pgl_context.h"
#include "pgl_format.h"
#include "ee_hw_regs.h"

int __formatHex(int (*emit)(int), int flags, int width, int precision,
                unsigned long value, int format)
{
    char buffer[24];
    int length = 0;
    const char *digits = format == 'x' ? "0123456789abcdef" : "0123456789ABCDEF";
    int started = 0;
    int shift;

    for (shift = 60; shift >= 0; shift -= 4) {
        int digit = (value >> shift) & 15;
        if (started || digit) {
            started = 1;
            buffer[length++] = digits[digit];
        }
    }
    return __formatDigits(emit, flags, width, precision, 0, buffer, length,
                          format == 'X' ? 17 : 16);
}

unsigned int __parseFormatNumber(const char **format)
{
    const char *p = *format;
    int c = *p;
    unsigned int value = 0;

    while (c >= '0' && c <= '9') {
        unsigned int scaled = value * 10 - '0';
        value = scaled + c;
        c = *++p;
    }
    *format = p;
    return value;
}

int __format_output(int (*emit)(int), const char *fmt, va_list args)
{
    int count = 0, flags, width, precision, length, n, escaped;
    const char *start;
    char c;
    char sign;
    long value;
    unsigned long magnitude;

    while ((c = *fmt++) != 0) {
        escaped = c == '%';
        if (*fmt != '%')
            escaped = 0;
        if (c != '%' || escaped) {
            fmt += escaped;
            if ((*emit)(c))
                return -1;
            count++;
            continue;
        }
        start = fmt;
        flags = 0;
        for (;; fmt++) {
            c = *fmt;
            switch (*fmt) {
            case '-':
                flags |= FORMAT_LEFT;
                continue;
            case '+':
                flags |= FORMAT_PLUS;
                continue;
            case '0':
                flags |= FORMAT_ZEROS;
                continue;
            case ' ':
                flags |= FORMAT_SPACE;
                continue;
            case '#':
                flags |= FORMAT_ALTERNATE;
                continue;
            }
            break;
        }
        width = -1;
        if ((unsigned int)(c - '0') < 10) {
            width = __parseFormatNumber(&fmt);
            c = *fmt;
        } else if (c == '*') {
            width = va_arg(args, int);
            c = *++fmt;
        }
        precision = -1;
        if (c == '.') {
            c = *++fmt;
            if ((unsigned int)(c - '0') < 10)
                precision = __parseFormatNumber(&fmt);
            else if (c == '*') {
                /* The precision star updates width in this formatter. */
                width = va_arg(args, int);
                fmt++;
            }
        }
        switch (*fmt++) {
        case 'h':
            length = FORMAT_LENGTH_SHORT;
            break;
        case 'l':
            length = FORMAT_LENGTH_LONG;
            break;
        case 'L':
            length = FORMAT_LENGTH_EXTENDED;
            break;
        default:
            length = FORMAT_LENGTH_DEFAULT;
            fmt--;
            break;
        }
        switch (c = *fmt++) {
        case 'd': case 'i': case 'u': case 't': case 'o': case 'x': case 'X':
            switch (length) {
            case FORMAT_LENGTH_SHORT:
                value = (short)va_arg(args, int);
                magnitude = value & 0xffff;
                break;
            case FORMAT_LENGTH_EXTENDED:
                value = va_arg(args, long);
                magnitude = value;
                break;
            default:
                value = va_arg(args, int);
                magnitude = value & 0xffffffffU;
                break;
            }
            sign = 0;
            if (value < 0 && (c == 'd' || c == 'i' || c == 't')) {
                magnitude = -value;
                sign = '-';
            }
            switch ((char)c) {
            case 'd': case 'u':
                n = __formatDecimal(emit, flags, width, precision, magnitude, sign, 0);
                break;
            case 't':
                n = __formatDecimal(emit, flags, width, precision, magnitude, sign, 1);
                break;
            case 'i': case 'o':         /* the original prints %i in octal, too */
                n = __formatOctal(emit, flags, width, precision, magnitude, sign);
                break;
            case 'x': case 'X':
                n = __formatHex(emit, flags, width, precision, magnitude, c);
                break;
            default: n = 0;
            }
            if (n < 0)
                return -1;
            count += n;
            break;
        case 'E': case 'G': case 'e': case 'f': case 'g':
            /* Float and double both arrive as double; no floating output. */
            if (length < FORMAT_LENGTH_LONG)
                (void)va_arg(args, double);
            else if (length < FORMAT_LENGTH_EXTENDED)
                (void)va_arg(args, double);
            else
                (void)va_arg(args, long double);
            break;
        case 'c':
            if ((*emit)((char)va_arg(args, int)) < 0)
                return -1;
            break;
        case 's':
            if (__formatString(emit, flags, width, precision, va_arg(args, char *)) < 0)
                return -1;
            break;
        case 'n': case 'p':
            (void)va_arg(args, void *);
            break;
        default:
            fmt = start;
        }
    }
    return count;
}

void pglLightVertices(struct PglContext *ctx, unsigned int *out, float *vertex, float *normal,
                      unsigned int *colors, unsigned int count)
{
    struct PgluMaterial *m = ctx->material;
    float baseR, baseG, baseB, baseA;
    float scale = ctx->colorScale;
    unsigned int red, green, blue, alpha;
    float r, g, b, a, nx, ny, nz;
    struct PglLight *light;
    baseR = m->emission[0] + ctx->globalAmbient[0] * m->ambient[0];
    baseG = m->emission[1] + ctx->globalAmbient[1] * m->ambient[1];
    baseB = m->emission[2] + ctx->globalAmbient[2] * m->ambient[2];
    baseA = m->emission[3] + ctx->globalAmbient[3] * m->ambient[3];
    for (;;) {
        unsigned int remaining = count--;
        if (!remaining)
            break;
        /* A vertex color either updates the material before lighting or
           adds to the initial color. Never apply it through both paths. */
        if (colors && ctx->colorMaterial) {
            pglApplyColorMaterial(ctx->colorMaterialFace, ctx->colorMaterialProperty, *colors);
            baseR = m->emission[0] + ctx->globalAmbient[0] * m->ambient[0];
            baseG = m->emission[1] + ctx->globalAmbient[1] * m->ambient[1];
            baseB = m->emission[2] + ctx->globalAmbient[2] * m->ambient[2];
            baseA = m->emission[3] + ctx->globalAmbient[3] * m->ambient[3];
        }
        r = baseR;
        g = baseG;
        b = baseB;
        a = baseA;
        if (colors && !ctx->colorMaterial) {
            r += (*colors & 255) / 255.0f;
            g += ((*colors >> 8) & 255) / 255.0f;
            b += ((*colors >> 16) & 255) / 255.0f;
            a += ((*colors >> 24) & 255) / 255.0f;
        }
        nx = normal[0];
        ny = normal[1];
        nz = normal[2];
        for (light = ctx->enabledLights; light; light = light->next) {
            float x, y, z, attenuation, spot, dot, ndotl;
            float ar, ag, ab, dr, dg, db, sr, sg, sb;
            float hx, hy, hz, len, inv;
            if (light->modelPosition[3] == 0.0f) {
                x = light->modelPosition[0];
                y = light->modelPosition[1];
                z = light->modelPosition[2];
                spot = attenuation = 1.0f;
            } else {
                x = light->modelPosition[0] - vertex[0];
                y = light->modelPosition[1] - vertex[1];
                z = light->modelPosition[2] - vertex[2];
                len = squareRoot(x*x + y*y + z*z);
                if (len > 0.0001f) {
                    inv = 1.0f / len;
                    x *= inv;
                    y *= inv;
                    z *= inv;
                }
                attenuation =
                    1.0f / (light->constant + len * (light->linear + len * light->quadratic));
                if (light->cutoff == 180.0f)
                    spot = 1.0f;
                else {
                    dot = -x * light->direction[0] + -y * light->direction[1] +
                          -z * light->direction[2];
                    if (dot <= 0.0f || dot < light->cosCutoff)
                        spot = 0.0f;
                    else if (light->spotTable) {
                        int index = ({
                            float value = clampFloat(dot, 1.0f, 0.0f) * light->spotScale;
                            float converted;
                            int result;
                            __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                                              : "=f"(converted), "=r"(result) : "f"(value));
                            result;
                        });
                        spot = light->spotTable[index];
                    } else
                        spot = pglPowEncoded(light->encodedExponent, dot);
                }
            }
            ndotl = nx*x + ny*y + nz*z;
            ar = m->ambient[0] * light->ambient[0];
            ag = m->ambient[1] * light->ambient[1];
            ab = m->ambient[2] * light->ambient[2];
            /* Back-facing lights still contribute ambient illumination. */
            if (ndotl <= 0.0f) {
                dot = attenuation * spot;
                r += dot * ar;
                g += dot * ag;
                b += dot * ab;
                continue;
            }
            dr = ndotl * m->diffuse[0] * light->diffuse[0];
            dg = ndotl * m->diffuse[1] * light->diffuse[1];
            db = ndotl * m->diffuse[2] * light->diffuse[2];
            if (ctx->lightState & PGL_LOCAL_VIEWER) {
                float len, inv;
                hx = vertex[0] - ctx->eyePosition[0];
                hy = vertex[1] - ctx->eyePosition[1];
                hz = vertex[2] - ctx->eyePosition[2];
                len = squareRoot(hx*hx + hy*hy + hz*hz);
                if (len > 0.0001f) {
                    inv = 1.0f / len;
                    hx *= inv;
                    hy *= inv;
                    hz *= inv;
                }
                hx = x - hx;
                hy = y - hy;
                hz = z - hz;
            } else {
                hx = x - ctx->viewDirection[0];
                hy = y - ctx->viewDirection[1];
                hz = z - ctx->viewDirection[2];
            }
            dot = nx*hx + ny*hy + nz*hz;
            if (dot <= 0.0f) {
                sg = 0.0f;
                sr = 0.0f;
                sb = 0.0f;
            } else {
                dot *= inverseSquareRoot(hx*hx + hy*hy + hz*hz);
                dot = minFloat(dot, 1.0f);
                if (m->highlightTable) {
                    int index = ({
                        float value = dot * m->highlightScale + 0.5f, converted;
                        int result;
                        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                                          : "=f"(converted), "=r"(result) : "f"(value));
                        result;
                    });
                    dot = m->highlightTable[index];
                } else
                    dot = pglPowEncoded(m->exponent, dot);
                sr = dot * m->specular[0] * light->specular[0];
                sg = dot * m->specular[1] * light->specular[1];
                sb = dot * m->specular[2] * light->specular[2];
            }
            dot = attenuation * spot;
            r += dot * (ar + dr + sr);
            g += dot * (ag + dg + sg);
            b += dot * (ab + db + sb);
        }
        red = ({
            float value = clampFloat(r * scale, 255.0f, 0.0f), converted;
            int result;
            __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                              : "=f"(converted), "=r"(result) : "f"(value));
            result;
        });
        green = ({
            float value = clampFloat(g * scale, 255.0f, 0.0f), converted;
            int result;
            __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                              : "=f"(converted), "=r"(result) : "f"(value));
            result;
        });
        blue = ({
            float value = clampFloat(b * scale, 255.0f, 0.0f), converted;
            int result;
            __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                              : "=f"(converted), "=r"(result) : "f"(value));
            result;
        });
        alpha = ({
            float value = clampFloat(a * scale, scale, 0.0f), converted;
            int result;
            __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                              : "=f"(converted), "=r"(result) : "f"(value));
            result;
        });
        *out++ = (alpha << 24) | (blue << 16) | (green << 8) | red;
        vertex += 3;
        normal += 3;
        if (colors)
            ++colors;
    }
}

#define SHADING_ERROR(message) do { \
    printf("%s: " message "\n", "__pglShading"); \
} while (0)

unsigned int *__pglShading(struct PglContext *ctx, const float *vertices, const float *normals,
                           const unsigned int *colors, int count)
{
    unsigned int *result;

    result = (unsigned int *)(ctx->packetEnd -= (count + 3) >> 2);
    if (!normals) {
        float x = ctx->normal[0];
        float y = ctx->normal[1];
        float z = ctx->normal[2];
        float *dst = (float *)EE_SCRATCHPAD;
        int i;

        normals = dst;
        for (i = 0; i < count; ++i) {
            *dst++ = x;
            *dst++ = y;
            *dst++ = z;
        }
    }

    switch (ctx->shadingMode) {
    case PGL_SHADE_DEFAULT:
    case PGL_SHADE_DIFFUSE:
    case PGL_SHADE_SPECULAR:
    case PGL_SHADE_SOFTWARE:
        pglLightVertices(ctx, result, (float *)vertices, (float *)normals,
                         (unsigned int *)colors, count);
        break;
    case PGL_SHADE_UNIMPLEMENTED:
        SHADING_ERROR("Sorry, Not yet implemented.");
        break;
    default:
        SHADING_ERROR("Invalid enumerate.");
        break;
    }
    return result;
}

#undef SHADING_ERROR
