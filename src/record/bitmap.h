/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#pragma once

#include <cinttypes>
#include <cstring>
#include <vector>

static constexpr int BITMAP_WIDTH = 8;
static constexpr unsigned BITMAP_HIGHEST_BIT = 0x80u;  // 128 (2^7)

class Bitmap {
   public:
    // 从地址bm开始的size个字节全部置0
    static void init(char *bm, int size) { memset(bm, 0, size); }

    // pos位 置1
    static void set(char *bm, int pos) { bm[get_bucket(pos)] |= get_bit(pos); }

    // pos位 置0
    static void reset(char *bm, int pos) { bm[get_bucket(pos)] &= static_cast<char>(~get_bit(pos)); }

    // 如果pos位是1，则返回true
    static bool is_set(const char *bm, int pos) { return (bm[get_bucket(pos)] & get_bit(pos)) != 0; }

    /**
     * @brief 找下一个为0 or 1的位
     * @param bit false表示要找下一个为0的位，true表示要找下一个为1的位
     * @param bm 要找的起始地址为bm
     * @param max_n 要找的从起始地址开始的偏移为[curr+1,max_n)
     * @param curr 要找的从起始地址开始的偏移为[curr+1,max_n)
     * @return 找到了就返回偏移位置，没找到就返回max_n
     */
    static int next_bit(bool bit, const char *bm, int max_n, int curr) {
        int start = curr + 1;
        if (start >= max_n) return max_n;
        
        // 计算起始字节和位置
        int start_byte = start / BITMAP_WIDTH;
        int start_bit = start % BITMAP_WIDTH;
        int max_byte = (max_n - 1) / BITMAP_WIDTH;
        
        // 处理第一个不完整的字节
        if (start_bit != 0) {
            unsigned char byte_val = static_cast<unsigned char>(bm[start_byte]);
            for (int i = start_bit; i < BITMAP_WIDTH && start_byte * BITMAP_WIDTH + i < max_n; i++) {
                bool is_bit_set = (byte_val & (BITMAP_HIGHEST_BIT >> i)) != 0;
                if (is_bit_set == bit) {
                    return start_byte * BITMAP_WIDTH + i;
                }
            }
            start_byte++;
        }
        
        // 按字节批量处理完整字节
        unsigned char target_byte = bit ? 0xFF : 0x00;
        for (int byte_idx = start_byte; byte_idx <= max_byte; byte_idx++) {
            unsigned char byte_val = static_cast<unsigned char>(bm[byte_idx]);
            
            // 快速跳过全0或全1的字节
            if ((bit && byte_val == 0) || (!bit && byte_val == 0xFF)) {
                continue;
            }
            
            // 在当前字节中查找目标位
            int end_bit = (byte_idx == max_byte) ? 
                        ((max_n - 1) % BITMAP_WIDTH + 1) : BITMAP_WIDTH;
            
            for (int i = 0; i < end_bit; i++) {
                bool is_bit_set = (byte_val & (BITMAP_HIGHEST_BIT >> i)) != 0;
                if (is_bit_set == bit) {
                    return byte_idx * BITMAP_WIDTH + i;
                }
            }
        }
        
        return max_n;
    }

    /**
     * @brief 找下num个为0 or 1的位
     * @param bit false表示要找下一个为0的位，true表示要找下一个为1的位
     * @param bm 要找的起始地址为bm
     * @param max_n 最大偏移位置
     * @param curr 要找的从起始地址开始的偏移为[curr+1,max_n)
     * @return 找到了就返回若干个偏移位置
     */
    static std::vector<int> next_multi_bit(bool bit, const char *bm, int max_n, int num, int curr=-1)
    {
        std::vector<int> result;
        result.clear();
        // result.reserve(num);
        if(num < 0){
            // throw InternalError("Bitmap::next_multi_bit: num must be non-negative");
            return result; // 如果num小于0，直接返回空结果
        }
        for (int i = 0; curr < max_n && i < num; i++)
        {
            curr = next_bit(bit, bm, max_n, curr);
            if( curr < max_n )
            {
                result.push_back(curr);
            }
        }
        return result;
    }

    // 找第一个为0 or 1的位
    static int first_bit(bool bit, const char *bm, int max_n) { return next_bit(bit, bm, max_n, -1); }

    // for example:
    // rid_.slot_no = Bitmap::next_bit(true, page_handle.bitmap, file_handle_->file_hdr_.num_records_per_page,
    // rid_.slot_no); int slot_no = Bitmap::first_bit(false, page_handle.bitmap, file_hdr_.num_records_per_page);

   private:
    static int get_bucket(int pos) { return pos / BITMAP_WIDTH; }

    static char get_bit(int pos) { return BITMAP_HIGHEST_BIT >> static_cast<char>(pos % BITMAP_WIDTH); }
};
