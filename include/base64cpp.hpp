//
// Created by denn nevera on 2019-08-18.
//

#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace base64 {
    /***
     * Encode string to base64 string
     * @param input - source string
     * @param outdata - target base64 string
     * @param linesize - max line length in base64 chars (<= 0 disables CRLF wrapping;
     *                   > 0 inserts "\r\n" after every max(1, linesize / 4) blocks, never trailing)
     */
    void encode(const std::string& input, std::string& outdata, int linesize = 76);

    /***
     * Decode base64 string to source (strict RFC 4648 with CR/LF tolerance;
     * clears outdata on invalid input)
     * @param input - base64 string
     * @param outdata - source string
     */
    void decode(const std::string& input, std::string& outdata);

    /***
     * Encode binary data to base64 buffer
     * @param input - source data
     * @param outdata - target base64 buffer
     * @param linesize - max line length in base64 chars (<= 0 disables CRLF wrapping;
     *                   > 0 inserts "\r\n" after every max(1, linesize / 4) blocks, never trailing)
     */
    void encode(const std::vector<std::uint8_t>& input, std::vector<std::uint8_t>& outdata, int linesize = 76);

    /***
     * Decode base64 buffer to source binary data (strict RFC 4648 with CR/LF tolerance;
     * clears outdata on invalid input)
     * @param input - base64 buffer
     * @param outdata - source binary data
     */
    void decode(const std::vector<std::uint8_t>& input, std::vector<std::uint8_t>& outdata);
}