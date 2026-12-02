/*
 * text.c — 문자열 도우미 (설명은 text.h)
 */
#include "text.h"

#include <string.h>

/* UTF-8 바이트열 검사: 잘린 글자, 너무 긴 표현, 서로게이트, 제어 문자를 거부합니다 */
int text_is_valid_name(const char *name, int32_t max_bytes) { /* 문자열 is 유효성 이름 관련 처리를 수행함 */
    const unsigned char *s = (const unsigned char *)name;
    int32_t length = 0; /* 길이(length): 초기값으로 0 이용 */

    while (length < max_bytes && s[length] != '\0') {
        length++; /* 길이(length)를 1 증가시킴 */
    }
    if (length == 0 || length >= max_bytes) {
        return 0; /* 비어 있거나 '\0' 자리가 없음 */
    }
    while (*s != '\0') {
        unsigned char c = *s; /* c: 초기값으로 s 이용 */
        int extra;
        uint32_t code;
        int i; /* i 저장 공간을 선언함 */
        if (c < 0x20 || c == 0x7F) {
            return 0; /* 줄바꿈 등 제어 문자 (저장 파일은 한 줄에 한 값) */
        }
        if (c < 0x80) {
            s++; /* s를 1 증가시킴 */
            continue;
        }
        if ((c & 0xE0) == 0xC0) { /* (c & 0xE0) == 0xC0 조건에 따라 분기함 */
            extra = 1;
            code = c & 0x1F;
        } else if ((c & 0xF0) == 0xE0) { /* 앞 조건이 아니면 (c & 0xF0) == 0xE0 조건에 따라 분기함 */
            extra = 2;
            code = c & 0x0F;
        } else if ((c & 0xF8) == 0xF0) { /* 앞 조건이 아니면 (c & 0xF8) == 0xF0 조건에 따라 분기함 */
            extra = 3;
            code = c & 0x07;
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            return 0;
        }
        for (i = 1; i <= extra; i++) { /* i = 1부터 i <= extra 동안 반복함 */
            if ((s[i] & 0xC0) != 0x80) {
                return 0; /* 이어지는 바이트가 아님 ('\0' 도 여기서 걸러짐) */
            }
            code = (code << 6) | (s[i] & 0x3F); /* 코드(code): (code << 6) | (s[i] & 0x3F) 저장 */
        }
        if ((extra == 1 && code < 0x80) || (extra == 2 && code < 0x800) || (extra == 3 && code < 0x10000) ||
            code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) { /* if의 조건식에 code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) { 항목을 결합함 */
            return 0;
        }
        s += extra + 1; /* s: extra + 1 더함 */
    }
    return 1; /* 1 반환 */
}

int text_copy(char *dst, size_t dst_size, const char *src) { /* 문자열 처리를 복사함 */
    size_t length = strlen(src); /* 길이(length): 초기값으로 문자열 바이트 길이 이용 */
    if (dst_size == 0) {
        return 0; /* 0 반환 */
    }
    if (length >= dst_size) {
        dst[0] = '\0'; /* dst[0]: '\0' 저장 */
        return 0;
    }
    memcpy(dst, src, length + 1); /* 원본(src) 내용을 대상(dst)로 복사함 */
    return 1;
}

char *text_trim(char *s) { /* 문자열 공백제거 관련 처리를 수행함 */
    size_t length;
    while (*s == ' ' || *s == '\t' || *s == '\r') {
        s++; /* s를 1 증가시킴 */
    }
    length = strlen(s);
    while (length > 0 && (s[length - 1] == ' ' || s[length - 1] == '\t' || s[length - 1] == '\r')) { /* length > 0 && (s[length - 1] == ' ' || s[length - 1] == '\t' || s[length - 1] == '\r')인 동안 반복함 */
        s[--length] = '\0';
    }
    return s; /* s 반환 */
}
