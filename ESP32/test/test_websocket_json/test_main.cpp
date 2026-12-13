// WebSocketJson builds every message the firmware sends to the web UI. These
// tests pin the output format and, more importantly, that it never writes
// past the caller's buffer or reads past the end of the input string.

#include <unity.h>
#include <string.h>
#include <string>
#include "HTTP/WebSocketJson.h"

using namespace WebSocketJson;

void setUp() {}
void tearDown() {}

static std::string escaped(const char *in, size_t len)
{
    char out[256];
    size_t n = escape(out, sizeof(out), in, len);
    TEST_ASSERT_EQUAL_size_t(strlen(out), n);
    return std::string(out, n);
}

void test_escape_plain_text_is_unchanged()
{
    TEST_ASSERT_EQUAL_STRING("hello world", escaped("hello world", 11).c_str());
}

void test_escape_json_special_characters()
{
    TEST_ASSERT_EQUAL_STRING("a\\\"b", escaped("a\"b", 3).c_str());
    TEST_ASSERT_EQUAL_STRING("a\\\\b", escaped("a\\b", 3).c_str());
    TEST_ASSERT_EQUAL_STRING("\\n\\r\\t\\b\\f", escaped("\n\r\t\b\f", 5).c_str());
}

void test_escape_other_control_characters_as_unicode()
{
    const char in[] = {'x', 0x01, 0x1f, 'y'};
    TEST_ASSERT_EQUAL_STRING("x\\u0001\\u001fy", escaped(in, sizeof(in)).c_str());
}

void test_escape_passes_utf8_bytes_through()
{
    const char *in = "temp 21\xC2\xB0" "C"; // "21°C"
    TEST_ASSERT_EQUAL_STRING(in, escaped(in, strlen(in)).c_str());
}

void test_escape_stops_at_nul_even_if_length_is_larger()
{
    // Callers often pass MAX_WS_MESSAGE instead of the real length.
    char buf[64];
    memset(buf, 'Z', sizeof(buf));
    memcpy(buf, "short", 6); // includes the NUL; 'Z' garbage follows
    TEST_ASSERT_EQUAL_STRING("short", escaped(buf, sizeof(buf)).c_str());
    TEST_ASSERT_EQUAL_size_t(5, escapedLength(buf, sizeof(buf)));
}

void test_escape_exact_fit_and_one_byte_short()
{
    // "a\"b" escapes to 4 chars, so it needs 5 bytes with the terminator.
    char out[5];
    TEST_ASSERT_EQUAL_size_t(4, escape(out, 5, "a\"b", 3));
    TEST_ASSERT_EQUAL_STRING("a\\\"b", out);
    TEST_ASSERT_EQUAL_size_t(0, escape(out, 4, "a\"b", 3));
    TEST_ASSERT_EQUAL_STRING("", out);
}

void test_compile_command_only()
{
    char buf[64];
    size_t n = compileCommand(buf, sizeof(buf), "restart", 7);
    TEST_ASSERT_EQUAL_STRING("{\"command\":\"restart\"}", buf);
    TEST_ASSERT_EQUAL_size_t(strlen(buf), n);
}

void test_compile_command_with_text_message_is_escaped()
{
    char buf[128];
    compileCommand(buf, sizeof(buf), "debug", 5, "say \"hi\"\n", 9);
    TEST_ASSERT_EQUAL_STRING("{\"command\":\"debug\",\"message\":\"say \\\"hi\\\"\\n\"}", buf);
}

void test_compile_command_with_json_message_is_embedded_raw()
{
    char buf[128];
    const char *json = "{\"batteryVoltage\":12.1}";
    compileCommand(buf, sizeof(buf), "batteryStatus", 13, json, strlen(json));
    TEST_ASSERT_EQUAL_STRING("{\"command\":\"batteryStatus\",\"message\":{\"batteryVoltage\":12.1}}", buf);
}

void test_compile_command_rejects_empty_command()
{
    char buf[32] = "junk";
    TEST_ASSERT_EQUAL_size_t(0, compileCommand(buf, sizeof(buf), "", 0));
    TEST_ASSERT_EQUAL_STRING("", buf);
    TEST_ASSERT_EQUAL_size_t(0, compileCommand(buf, sizeof(buf), nullptr, 0));
}

void test_buffer_size_is_exact()
{
    const char *msg = "a\"b\\c";
    const size_t size = commandBufferSize("info", 4, msg, strlen(msg));
    char buf[128];
    TEST_ASSERT_TRUE(size <= sizeof(buf));
    size_t n = compileCommand(buf, size, "info", 4, msg, strlen(msg));
    TEST_ASSERT_EQUAL_size_t(size - 1, n);
    TEST_ASSERT_EQUAL_size_t(0, compileCommand(buf, size - 1, "info", 4, msg, strlen(msg)));
}

void test_never_writes_past_the_buffer()
{
    // Worst case for the old fixed 512-byte escape buffer: a maximum-length
    // message made entirely of characters that expand to six bytes each.
    std::string msg(512, '\x01');
    const size_t size = commandBufferSize("error", 5, msg.c_str(), msg.size());
    TEST_ASSERT_EQUAL_size_t(sizeof("{\"command\":\"error\",\"message\":\"\"}") - 1 + 512 * 6 + 1, size);

    std::string storage(size + 16, '#'); // 16 canary bytes after the buffer
    // One byte short: must refuse and leave the canaries alone.
    TEST_ASSERT_EQUAL_size_t(0, compileCommand(&storage[0], size - 1, "error", 5, msg.c_str(), msg.size()));
    TEST_ASSERT_EQUAL_STRING("################", storage.c_str() + size);
    // Exact size: fits and still leaves the canaries alone.
    TEST_ASSERT_EQUAL_size_t(size - 1, compileCommand(&storage[0], size, "error", 5, msg.c_str(), msg.size()));
    TEST_ASSERT_EQUAL_STRING("################", storage.c_str() + size);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_escape_plain_text_is_unchanged);
    RUN_TEST(test_escape_json_special_characters);
    RUN_TEST(test_escape_other_control_characters_as_unicode);
    RUN_TEST(test_escape_passes_utf8_bytes_through);
    RUN_TEST(test_escape_stops_at_nul_even_if_length_is_larger);
    RUN_TEST(test_escape_exact_fit_and_one_byte_short);
    RUN_TEST(test_compile_command_only);
    RUN_TEST(test_compile_command_with_text_message_is_escaped);
    RUN_TEST(test_compile_command_with_json_message_is_embedded_raw);
    RUN_TEST(test_compile_command_rejects_empty_command);
    RUN_TEST(test_buffer_size_is_exact);
    RUN_TEST(test_never_writes_past_the_buffer);
    return UNITY_END();
}
