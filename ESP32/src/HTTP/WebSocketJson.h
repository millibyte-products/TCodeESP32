#pragma once

// Builds the websocket envelope sent to the web UI:
//   {"command":"<command>"}
//   {"command":"<command>","message":"<escaped text>"}
//   {"command":"<command>","message":<raw JSON>}      (message contains '{')
//
// Everything here is bounded by the caller's buffer size and stops at the
// first NUL even when the caller passes a larger length (several callers pass
// MAX_WS_MESSAGE rather than the real string length). Hardware-free so it can
// be unit tested on a PC: test/test_websocket_json.

#include <stddef.h>
#include <string.h>

namespace WebSocketJson
{
    // Bytes `c` takes once escaped inside a JSON string.
    inline size_t escapedCharLength(unsigned char c)
    {
        switch (c)
        {
        case '"': case '\\': case '\b': case '\f': case '\n': case '\r': case '\t':
            return 2;
        default:
            return c < 0x20 ? 6 : 1; // \u00XX
        }
    }

    // Length of in[0..inLen) once escaped, stopping at the first NUL.
    inline size_t escapedLength(const char *in, size_t inLen)
    {
        if (!in)
            return 0;
        const size_t n = strnlen(in, inLen);
        size_t total = 0;
        for (size_t i = 0; i < n; i++)
            total += escapedCharLength(static_cast<unsigned char>(in[i]));
        return total;
    }

    // Escapes in[0..inLen) (stopping at the first NUL) into out, which holds
    // outSize bytes including the terminator. Returns the length written, or 0
    // with out set to "" when the result would not fit.
    inline size_t escape(char *out, size_t outSize, const char *in, size_t inLen)
    {
        if (!out || outSize == 0)
            return 0;
        out[0] = '\0';
        if (!in)
            return 0;
        if (escapedLength(in, inLen) + 1 > outSize)
            return 0;
        static const char hex[] = "0123456789abcdef";
        const size_t n = strnlen(in, inLen);
        size_t o = 0;
        for (size_t i = 0; i < n; i++)
        {
            const unsigned char c = static_cast<unsigned char>(in[i]);
            switch (c)
            {
            case '"':  out[o++] = '\\'; out[o++] = '"';  break;
            case '\\': out[o++] = '\\'; out[o++] = '\\'; break;
            case '\b': out[o++] = '\\'; out[o++] = 'b';  break;
            case '\f': out[o++] = '\\'; out[o++] = 'f';  break;
            case '\n': out[o++] = '\\'; out[o++] = 'n';  break;
            case '\r': out[o++] = '\\'; out[o++] = 'r';  break;
            case '\t': out[o++] = '\\'; out[o++] = 't';  break;
            default:
                if (c < 0x20)
                {
                    out[o++] = '\\'; out[o++] = 'u'; out[o++] = '0'; out[o++] = '0';
                    out[o++] = hex[c >> 4];
                    out[o++] = hex[c & 0x0f];
                }
                else
                {
                    out[o++] = static_cast<char>(c);
                }
            }
        }
        out[o] = '\0';
        return o;
    }

    // True when the message is sent as raw JSON rather than as a string.
    // Matches the existing rule: the message contains a '{' anywhere.
    inline bool isRawJson(const char *message, size_t messageLen)
    {
        return message && memchr(message, '{', strnlen(message, messageLen)) != nullptr;
    }

    // Exact buffer size (including the terminator) compileCommand needs.
    inline size_t commandBufferSize(const char *command, size_t commandLen,
                                    const char *message, size_t messageLen)
    {
        static const size_t kCommandOnly = sizeof("{\"command\":\"\"}") - 1;
        static const size_t kWithString = sizeof("{\"command\":\"\",\"message\":\"\"}") - 1;
        static const size_t kWithRaw = sizeof("{\"command\":\"\",\"message\":}") - 1;
        const size_t cmd = escapedLength(command, commandLen);
        if (!message)
            return kCommandOnly + cmd + 1;
        if (isRawJson(message, messageLen))
            return kWithRaw + cmd + strnlen(message, messageLen) + 1;
        return kWithString + cmd + escapedLength(message, messageLen) + 1;
    }

    // Writes the envelope into buf (bufSize bytes including the terminator).
    // Returns the length written, or 0 with buf set to "" if the command is
    // empty or the envelope does not fit. Never writes past bufSize.
    inline size_t compileCommand(char *buf, size_t bufSize,
                                 const char *command, size_t commandLen,
                                 const char *message = nullptr, size_t messageLen = 0)
    {
        if (!buf || bufSize == 0)
            return 0;
        buf[0] = '\0';
        if (!command || strnlen(command, commandLen) == 0)
            return 0;
        const size_t needed = commandBufferSize(command, commandLen, message, messageLen);
        if (needed > bufSize)
            return 0;

        size_t o = 0;
        auto put = [&](const char *s, size_t n) { memcpy(buf + o, s, n); o += n; };
        put("{\"command\":\"", 12);
        o += escape(buf + o, bufSize - o, command, commandLen);
        if (!message)
        {
            put("\"}", 2);
        }
        else if (isRawJson(message, messageLen))
        {
            put("\",\"message\":", 12);
            put(message, strnlen(message, messageLen));
            put("}", 1);
        }
        else
        {
            put("\",\"message\":\"", 13);
            o += escape(buf + o, bufSize - o, message, messageLen);
            put("\"}", 2);
        }
        buf[o] = '\0';
        return o;
    }
} // namespace WebSocketJson
