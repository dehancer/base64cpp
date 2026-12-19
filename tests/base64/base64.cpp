//
// Created by denn nevera on 2019-08-14.
//

#include "gtest/gtest.h"
#include "base64cpp.hpp"

#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

GTEST_TEST(Base64, Base64Test) {

    std::string str = "1234567890-=asdfghjkl;'zxcvbnm,./1234567890-=asdfghjkl;'zxcvbnm,./1234567890-=asdfghjkl;'zxcvbnm,./1234567890-=asdfghjkl;'zxcvbnm,./1234567890-=asdfghjkl;'zxcvbnm,./1234567890-=asdfghjkl;'zxcvbnm,./";
    std::string base64;

    base64::encode(str, base64, 24);

    std::cout << ">" << base64 << std::endl;

    std::string from_base64;

    base64::decode(base64, from_base64);

    std::cout << "<" << from_base64 << std::endl;

    EXPECT_TRUE(from_base64 == str);

}

GTEST_TEST(Base64, Rfc4648Section10Vectors) {
    const std::vector<std::pair<std::string, std::string>> vectors = {
        {"", ""},
        {"f", "Zg=="},
        {"fo", "Zm8="},
        {"foo", "Zm9v"},
        {"foob", "Zm9vYg=="},
        {"fooba", "Zm9vYmE="},
        {"foobar", "Zm9vYmFy"},
    };

    for (const auto& [plain, encoded_expected] : vectors) {
        std::string encoded_str;
        base64::encode(plain, encoded_str, 0);
        EXPECT_EQ(encoded_str, encoded_expected);

        std::string decoded_str = "stale";
        base64::decode(encoded_expected, decoded_str);
        EXPECT_EQ(decoded_str, plain);

        const std::vector<std::uint8_t> plain_vec(plain.begin(), plain.end());
        const std::vector<std::uint8_t> expected_vec(encoded_expected.begin(), encoded_expected.end());

        std::vector<std::uint8_t> encoded_vec;
        base64::encode(plain_vec, encoded_vec, 0);
        EXPECT_EQ(encoded_vec, expected_vec);

        std::vector<std::uint8_t> decoded_vec = {0xAA, 0xBB};
        base64::decode(expected_vec, decoded_vec);
        EXPECT_EQ(decoded_vec, plain_vec);
    }
}

GTEST_TEST(Base64, EmptyAndLineWrappingBehavior) {
    for (int linesize : {-10, -1, 0, 1, 4, 24, 76}) {
        std::vector<std::uint8_t> empty_in;
        std::vector<std::uint8_t> empty_out = {0x01};
        base64::encode(empty_in, empty_out, linesize);
        EXPECT_TRUE(empty_out.empty());

        std::string empty_str_out = "stale";
        base64::encode(std::string{}, empty_str_out, linesize);
        EXPECT_TRUE(empty_str_out.empty());
    }

    // CRLF-only input strips to empty and yields valid empty output.
    std::string decoded_crlf = "stale";
    base64::decode("\r\n\n\r", decoded_crlf);
    EXPECT_TRUE(decoded_crlf.empty());

    // linesize <= 0 emits no line breaks regardless of input length.
    const std::string long_input(200, 'A');
    for (int linesize : {-5, 0}) {
        std::string encoded;
        base64::encode(long_input, encoded, linesize);
        EXPECT_EQ(encoded.find('\r'), std::string::npos);
        EXPECT_EQ(encoded.find('\n'), std::string::npos);
    }

    // linesize > 0 never emits a trailing CRLF, even for multiples of 3 or exact line boundaries.
    for (std::size_t len : {std::size_t{3}, std::size_t{4}, std::size_t{57}, std::size_t{58}, std::size_t{114}}) {
        std::string input(len, 'x');
        std::string encoded;
        base64::encode(input, encoded, 76);
        ASSERT_FALSE(encoded.empty());
        EXPECT_NE(encoded.back(), '\n');
        EXPECT_NE(encoded.back(), '\r');

        std::string decoded;
        base64::decode(encoded, decoded);
        EXPECT_EQ(decoded, input);
    }

    // linesize = 4 (1 block per line) inserts CRLF between blocks, not after final block.
    std::string wrapped_two_blocks;
    base64::encode(std::string("foobar"), wrapped_two_blocks, 4);
    EXPECT_EQ(wrapped_two_blocks, "Zm9v\r\nYmFy");

    std::string wrapped_one_block;
    base64::encode(std::string("foo"), wrapped_one_block, 1);
    EXPECT_EQ(wrapped_one_block, "Zm9v");
}

GTEST_TEST(Base64, RoundtripRandomBinaryZeroToThousandBytes) {
    std::mt19937 rng(0x5EED1234U);
    std::uniform_int_distribution<unsigned int> byte_dist(0U, 255U);

    for (std::size_t len = 0; len <= 1000; ++len) {
        std::vector<std::uint8_t> raw(len);
        for (std::size_t i = 0; i < len; ++i) {
            raw[i] = static_cast<std::uint8_t>(byte_dist(rng));
        }

        for (int linesize : {0, 76}) {
            std::vector<std::uint8_t> encoded;
            base64::encode(raw, encoded, linesize);

            if (linesize == 0) {
                for (std::uint8_t ch : encoded) {
                    EXPECT_NE(ch, '\r');
                    EXPECT_NE(ch, '\n');
                }
            } else if (!encoded.empty()) {
                EXPECT_NE(encoded.back(), '\n');
                EXPECT_NE(encoded.back(), '\r');
            }

            std::vector<std::uint8_t> decoded;
            base64::decode(encoded, decoded);
            EXPECT_EQ(decoded, raw) << "Failed roundtrip at len=" << len << " linesize=" << linesize;
        }
    }
}

GTEST_TEST(Base64, RejectsInvalidInputs) {
    const std::vector<std::string> invalid_inputs = {
        "Zm9v YmFy",
        "Zm9v\tYmFy",
        "Zm9v-_",
        "Zm9v-_==",
        "Zm9",
        "Zm=v",
        "Zh==",
        "Zm9=",
        "====",
        "Z===",
        "Zm9v=YmFy",
        "Zm9vYmF ",
    };

    for (const auto& bad : invalid_inputs) {
        std::string decoded_str = "must_be_cleared";
        base64::decode(bad, decoded_str);
        EXPECT_TRUE(decoded_str.empty()) << "Expected rejection for string input: " << bad;

        const std::vector<std::uint8_t> bad_vec(bad.begin(), bad.end());
        std::vector<std::uint8_t> decoded_vec = {0xDE, 0xAD};
        base64::decode(bad_vec, decoded_vec);
        EXPECT_TRUE(decoded_vec.empty()) << "Expected rejection for vector input: " << bad;
    }
}

GTEST_TEST(Base64, AliasingInputAndOutput) {
    std::string str_buf = "foobar";
    base64::encode(str_buf, str_buf, 0);
    EXPECT_EQ(str_buf, "Zm9vYmFy");
    base64::decode(str_buf, str_buf);
    EXPECT_EQ(str_buf, "foobar");

    std::vector<std::uint8_t> vec_buf = {'f', 'o', 'o'};
    base64::encode(vec_buf, vec_buf, 76);
    EXPECT_EQ(vec_buf, (std::vector<std::uint8_t>{'Z', 'm', '9', 'v'}));
    base64::decode(vec_buf, vec_buf);
    EXPECT_EQ(vec_buf, (std::vector<std::uint8_t>{'f', 'o', 'o'}));
}
