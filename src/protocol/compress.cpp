#include <okn/network/protocol/compress.hpp>
#include <cstring>
#include <algorithm>

namespace okn::network {

auto RleCompressor::compress(const u8* src, usize src_size,
                             u8* dst, usize dst_capacity) -> usize
{
    if (src_size == 0 || dst_capacity < 2) return 0;

    usize write_pos = 0;
    usize read_pos = 0;

    while (read_pos < src_size && write_pos + 2 <= dst_capacity) {
        u8 value = src[read_pos];
        usize run = 1;

        while (read_pos + run < src_size && src[read_pos + run] == value
               && run < 255 && write_pos + run + 2 <= dst_capacity) {
            ++run;
            if (dst_capacity < write_pos + run + 2) break;
        }

        dst[write_pos++] = value;
        dst[write_pos++] = static_cast<u8>(run);
        read_pos += run;
    }

    return write_pos;
}

auto RleCompressor::decompress(const u8* src, usize src_size,
                               u8* dst, usize dst_capacity) -> usize
{
    if (src_size < 2) return 0;

    usize write_pos = 0;
    usize read_pos = 0;

    while (read_pos + 1 < src_size && write_pos < dst_capacity) {
        u8 value = src[read_pos++];
        u8 count = src[read_pos++];

        usize to_write = std::min(static_cast<usize>(count), dst_capacity - write_pos);
        std::memset(dst + write_pos, value, to_write);
        write_pos += to_write;
    }

    return write_pos;
}

auto RleCompressor::max_compressed_size(usize src_size) const -> usize
{
    return src_size == 0 ? 0 : src_size * 2;
}

} // namespace okn::network
