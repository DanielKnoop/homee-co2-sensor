#include <unity.h>
#include "mhz19b.hpp"

using namespace mhz19b;
namespace {
const uint8_t sample[] = {0xff, 0x86, 0x02, 0x58, 0x3e, 0, 0, 0, 0xe2};

void test_valid_frame() {
    Reading result{};
    TEST_ASSERT_TRUE(decode(sample, sizeof(sample), result));
    TEST_ASSERT_EQUAL(600, result.ppm);
    TEST_ASSERT_EQUAL(22, result.temperature);
}

void test_invalid_frame_preserves_last_reading() {
    Reading result{888, 21};
    uint8_t data[9] = {};
    TEST_ASSERT_FALSE(decode(data, 9, result));
    for (size_t length = 0; length < 9; ++length)
        TEST_ASSERT_FALSE(decode(sample, length, result));
    for (size_t i = 0; i < 9; ++i) {
        for (size_t j = 0; j < 9; ++j) data[j] = sample[j];
        data[i] ^= 1;
        TEST_ASSERT_FALSE(decode(data, 9, result));
    }
    TEST_ASSERT_EQUAL(888, result.ppm);
    TEST_ASSERT_EQUAL(21, result.temperature);
}

void test_limits() {
    Reading result{};
    uint8_t frame[] = {0xff, 0x86, 0x13, 0x88, 35, 0, 0, 0, 0xbc};
    TEST_ASSERT_TRUE(decode(frame, 9, result));
    TEST_ASSERT_EQUAL(5000, result.ppm);
    TEST_ASSERT_EQUAL(-5, result.temperature);
    ++frame[3];
    --frame[8];
    TEST_ASSERT_FALSE(decode(frame, 9, result));
    frame[2] = frame[3] = 0;
    frame[8] = 0x57;
    TEST_ASSERT_FALSE(decode(frame, 9, result));
}

void test_partial_and_noise() {
    Reading result{};
    Poller poller;
    TEST_ASSERT_TRUE(poller.start(warmupMs));
    const uint8_t noise[] = {0, 0xff, 0x80, 0xff, 0x86, 1};
    for (auto byte : noise) TEST_ASSERT_FALSE(poller.receive(byte, result));
    for (size_t i = 0; i < 8; ++i) TEST_ASSERT_FALSE(poller.receive(sample[i], result));
    TEST_ASSERT_TRUE(poller.receive(sample[8], result));
    TEST_ASSERT_EQUAL(600, result.ppm);
    for (auto byte : sample) TEST_ASSERT_FALSE(poller.receive(byte, result));
}

void test_timeout_and_retry() {
    Poller poller;
    Reading result{};
    TEST_ASSERT_FALSE(poller.start(warmupMs - 1));
    TEST_ASSERT_TRUE(poller.start(warmupMs));
    TEST_ASSERT_FALSE(poller.receive(0xff, result));
    TEST_ASSERT_FALSE(poller.expire(warmupMs + timeoutMs - 1));
    TEST_ASSERT_TRUE(poller.expire(warmupMs + timeoutMs));
    for (auto byte : sample) TEST_ASSERT_FALSE(poller.receive(byte, result));
    TEST_ASSERT_FALSE(poller.start(warmupMs + intervalMs - 1));
    TEST_ASSERT_TRUE(poller.start(warmupMs + intervalMs));
}

void test_clock_wrap() {
    Poller poller;
    const uint32_t sent = UINT32_MAX - 1000;
    TEST_ASSERT_TRUE(poller.start(sent));
    TEST_ASSERT_FALSE(poller.expire(sent + timeoutMs - 1));
    TEST_ASSERT_TRUE(poller.expire(sent + timeoutMs));
    TEST_ASSERT_TRUE(poller.start(sent + intervalMs));
}
} // namespace

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_valid_frame);
    RUN_TEST(test_invalid_frame_preserves_last_reading);
    RUN_TEST(test_limits);
    RUN_TEST(test_partial_and_noise);
    RUN_TEST(test_timeout_and_retry);
    RUN_TEST(test_clock_wrap);
    return UNITY_END();
}
