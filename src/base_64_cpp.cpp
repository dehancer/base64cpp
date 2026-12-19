//
// Created by denn nevera on 2019-08-18.
//

#include "base64cpp.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace base64 {

    namespace {
        /*
        ** RFC 4648 standard Base64 alphabet.
        */
        constexpr char kEncodeTable[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        /*
        ** Strict 256-entry decode lookup table: 0..63 for [A-Za-z0-9+/], -1 for all other bytes.
        */
        constexpr std::array<std::int8_t, 256> make_decode_table() noexcept {
            std::array<std::int8_t, 256> table{};
            for (auto& entry : table) {
                entry = -1;
            }
            for (std::size_t i = 0; i < 64; ++i) {
                table[static_cast<unsigned char>(kEncodeTable[i])] = static_cast<std::int8_t>(i);
            }
            return table;
        }

        constexpr std::array<std::int8_t, 256> kDecodeTable = make_decode_table();
    }  // namespace

    void encode(const std::vector<std::uint8_t>& input, std::vector<std::uint8_t>& outdata, int linesize)
    {
        if (input.empty()) {
            outdata.clear();
            return;
        }

        const bool wrap_lines = (linesize > 0);
        const std::size_t blocks_per_line = wrap_lines
            ? static_cast<std::size_t>(std::max(1, linesize / 4))
            : 0;

        const std::size_t in_size = input.size();
        const std::size_t total_blocks = (in_size + 2U) / 3U;
        const std::size_t line_breaks = (wrap_lines && total_blocks > blocks_per_line)
            ? ((total_blocks - 1U) / blocks_per_line)
            : 0U;

        std::vector<std::uint8_t> result;
        result.reserve(total_blocks * 4U + line_breaks * 2U);

        std::size_t blocks_in_line = 0U;
        for (std::size_t pos = 0U; pos < in_size; pos += 3U) {
            const std::size_t remaining = in_size - pos;
            const std::uint8_t b0 = input[pos];
            const std::uint8_t b1 = (remaining > 1U) ? input[pos + 1U] : 0U;
            const std::uint8_t b2 = (remaining > 2U) ? input[pos + 2U] : 0U;

            result.push_back(static_cast<std::uint8_t>(kEncodeTable[b0 >> 2U]));
            result.push_back(static_cast<std::uint8_t>(
                kEncodeTable[((b0 & 0x03U) << 4U) | ((b1 & 0xF0U) >> 4U)]));
            result.push_back(static_cast<std::uint8_t>(
                remaining > 1U ? kEncodeTable[((b1 & 0x0FU) << 2U) | ((b2 & 0xC0U) >> 6U)] : '='));
            result.push_back(static_cast<std::uint8_t>(
                remaining > 2U ? kEncodeTable[b2 & 0x3FU] : '='));

            // Emit CRLF only between lines (never after the final block).
            if (wrap_lines && (pos + 3U < in_size)) {
                ++blocks_in_line;
                if (blocks_in_line >= blocks_per_line) {
                    result.push_back('\r');
                    result.push_back('\n');
                    blocks_in_line = 0U;
                }
            }
        }

        outdata = std::move(result);
    }

    void decode(const std::vector<std::uint8_t>& input, std::vector<std::uint8_t>& outdata)
    {
        std::vector<std::uint8_t> cleaned;
        cleaned.reserve(input.size());
        std::copy_if(input.begin(), input.end(), std::back_inserter(cleaned),
                     [](std::uint8_t ch) { return ch != '\r' && ch != '\n'; });

        if (cleaned.empty()) {
            outdata.clear();
            return;
        }

        const std::size_t n = cleaned.size();
        if ((n % 4U) != 0U) {
            outdata.clear();
            return;
        }

        // Sequential std::all_of: CMakeLists.txt does not link TBB/pstl and Apple libc++
        // lacks portable <execution> parallel policies across all target platforms.
        const bool prefix_valid = std::all_of(
            cleaned.begin(),
            cleaned.end() - 2,
            [](std::uint8_t ch) { return kDecodeTable[ch] >= 0; });
        if (!prefix_valid) {
            outdata.clear();
            return;
        }

        const std::uint8_t c2 = cleaned[n - 2U];
        const std::uint8_t c3 = cleaned[n - 1U];
        const std::int8_t v1_last = kDecodeTable[cleaned[n - 3U]];

        std::size_t pad = 0U;
        if (c2 == '=') {
            if (c3 != '=') {
                outdata.clear();
                return;
            }
            // RFC 4648 §3.5: 4 unused low bits before "==" padding must be zero.
            if ((static_cast<std::uint8_t>(v1_last) & 0x0FU) != 0U) {
                outdata.clear();
                return;
            }
            pad = 2U;
        } else {
            const std::int8_t v2_last = kDecodeTable[c2];
            if (v2_last < 0) {
                outdata.clear();
                return;
            }
            if (c3 == '=') {
                // RFC 4648 §3.5: 2 unused low bits before "=" padding must be zero.
                if ((static_cast<std::uint8_t>(v2_last) & 0x03U) != 0U) {
                    outdata.clear();
                    return;
                }
                pad = 1U;
            } else if (kDecodeTable[c3] < 0) {
                outdata.clear();
                return;
            }
        }

        const std::size_t out_size = (n / 4U) * 3U - pad;
        std::vector<std::uint8_t> result;
        result.reserve(out_size);

        const std::size_t full_limit = (pad == 0U) ? n : (n - 4U);
        for (std::size_t pos = 0U; pos < full_limit; pos += 4U) {
            const std::uint32_t v0 = static_cast<std::uint8_t>(kDecodeTable[cleaned[pos]]);
            const std::uint32_t v1 = static_cast<std::uint8_t>(kDecodeTable[cleaned[pos + 1U]]);
            const std::uint32_t v2 = static_cast<std::uint8_t>(kDecodeTable[cleaned[pos + 2U]]);
            const std::uint32_t v3 = static_cast<std::uint8_t>(kDecodeTable[cleaned[pos + 3U]]);

            result.push_back(static_cast<std::uint8_t>((v0 << 2U) | (v1 >> 4U)));
            result.push_back(static_cast<std::uint8_t>(((v1 & 0x0FU) << 4U) | (v2 >> 2U)));
            result.push_back(static_cast<std::uint8_t>(((v2 & 0x03U) << 6U) | v3));
        }

        if (pad == 1U) {
            const std::uint32_t v0 = static_cast<std::uint8_t>(kDecodeTable[cleaned[n - 4U]]);
            const std::uint32_t v1 = static_cast<std::uint8_t>(v1_last);
            const std::uint32_t v2 = static_cast<std::uint8_t>(kDecodeTable[c2]);

            result.push_back(static_cast<std::uint8_t>((v0 << 2U) | (v1 >> 4U)));
            result.push_back(static_cast<std::uint8_t>(((v1 & 0x0FU) << 4U) | (v2 >> 2U)));
        } else if (pad == 2U) {
            const std::uint32_t v0 = static_cast<std::uint8_t>(kDecodeTable[cleaned[n - 4U]]);
            const std::uint32_t v1 = static_cast<std::uint8_t>(v1_last);

            result.push_back(static_cast<std::uint8_t>((v0 << 2U) | (v1 >> 4U)));
        }

        outdata = std::move(result);
    }

    void encode(const std::string& input, std::string& outdata, int linesize)
    {
        std::vector<std::uint8_t> out;
        std::vector<std::uint8_t> in(input.begin(), input.end());
        encode(in, out, linesize);
        outdata.assign(out.begin(), out.end());
    }

    void decode(const std::string& input, std::string& outdata)
    {
        std::vector<std::uint8_t> in(input.begin(), input.end());
        std::vector<std::uint8_t> out;
        decode(in, out);
        outdata.assign(out.begin(), out.end());
    }
}
