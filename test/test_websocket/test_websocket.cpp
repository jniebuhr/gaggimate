#include <display/plugins/WebSocketMessage.h>
#include <string>
#include <unity.h>

using Message = WebSocketMessage<std::string>;
using Result = Message::Result;

void setUp() {
    // Each test creates its own message buffers.
}
void tearDown() {
    // Local buffers are released when the test returns.
}

static Result feed(Message &msg, bool continuation, bool isFinal, size_t index, size_t total, const std::string &bytes,
                   std::string &out) {
    return msg.append(continuation, isFinal, index, total, reinterpret_cast<const uint8_t *>(bytes.data()), bytes.size(), out);
}

static void test_interleaved_clients_and_split_frames() {
    Message a;
    Message b;
    std::string first;
    std::string second;
    TEST_ASSERT_TRUE(feed(a, false, false, 0, 3, "ab", first) == Result::Pending);
    TEST_ASSERT_TRUE(feed(b, false, true, 0, 1, "x", second) == Result::Complete);
    TEST_ASSERT_TRUE(feed(a, false, false, 2, 3, "c", first) == Result::Pending);
    TEST_ASSERT_TRUE(feed(a, true, false, 0, 0, "", first) == Result::Pending);
    TEST_ASSERT_TRUE(feed(a, true, true, 0, 2, "d", first) == Result::Pending);
    TEST_ASSERT_TRUE(first.empty());
    TEST_ASSERT_TRUE(feed(a, true, true, 1, 2, "e", first) == Result::Complete);
    TEST_ASSERT_EQUAL_STRING("abcde", first.c_str());
    TEST_ASSERT_EQUAL_STRING("x", second.c_str());
}

static void test_message_limit_across_frames() {
    Message msg;
    std::string out;
    const std::string full(Message::maxBytes, 'x');
    TEST_ASSERT_TRUE(feed(msg, false, true, 0, Message::maxBytes + 1, "", out) == Result::TooLarge);
    TEST_ASSERT_TRUE(feed(msg, false, false, 0, full.size(), full, out) == Result::Pending);
    TEST_ASSERT_TRUE(feed(msg, true, true, 0, 1, "x", out) == Result::TooLarge);
    TEST_ASSERT_TRUE(out.empty());
    TEST_ASSERT_TRUE(feed(msg, false, true, 0, full.size(), full, out) == Result::Complete);
    TEST_ASSERT_EQUAL_UINT32(Message::maxBytes, out.size());
}

static void test_invalid_sequences_and_recovery() {
    Message msg;
    std::string out;
    TEST_ASSERT_TRUE(feed(msg, true, true, 0, 1, "x", out) == Result::Invalid);
    TEST_ASSERT_TRUE(feed(msg, false, true, 0, 4, "x", out) == Result::Pending);
    TEST_ASSERT_TRUE(feed(msg, false, true, 2, 4, "yz", out) == Result::Invalid);
    TEST_ASSERT_TRUE(feed(msg, false, false, 0, 1, "x", out) == Result::Pending);
    TEST_ASSERT_TRUE(feed(msg, false, true, 0, 1, "y", out) == Result::Invalid);
    TEST_ASSERT_TRUE(feed(msg, false, true, 0, 1, "z", out) == Result::Complete);
    TEST_ASSERT_EQUAL_STRING("z", out.c_str());
}

static void test_binary_must_not_interrupt_text() {
    Message msg;
    std::string out;
    TEST_ASSERT_TRUE(msg.ignoreBinary() == Result::Pending);
    TEST_ASSERT_TRUE(feed(msg, false, false, 0, 1, "a", out) == Result::Pending);
    TEST_ASSERT_TRUE(msg.ignoreBinary() == Result::Invalid);
    TEST_ASSERT_TRUE(feed(msg, true, true, 0, 1, "b", out) == Result::Invalid);
    TEST_ASSERT_TRUE(out.empty());
    TEST_ASSERT_TRUE(feed(msg, false, true, 0, 1, "c", out) == Result::Complete);
    TEST_ASSERT_EQUAL_STRING("c", out.c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_binary_must_not_interrupt_text);
    RUN_TEST(test_interleaved_clients_and_split_frames);
    RUN_TEST(test_message_limit_across_frames);
    RUN_TEST(test_invalid_sequences_and_recovery);
    return UNITY_END();
}
