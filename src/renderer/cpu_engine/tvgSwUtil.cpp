/*
 * Copyright (c) 2020 - 2026 ThorVG project. All rights reserved.

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "tvgMath.h"
#include "tvgSwCommon.h"

/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

void utilExport(SwOutline* outline, const Matrix& transform, BBox& bbox)
{
    // the range in which rle neither overflows nor exceeds its subdivision stacks
#ifdef THORVG_64BIT_SUPPORT
    // int64: 63 - 8 (fraction) - 1 (point difference) - 2 (hypot) = 52 bits, but the depth of the rle stacks limits it first,
    // 31 line splits: 2^36 * 2 (point difference) * 1.375 (hypot) / 2^31 <= 2^7 (SHRT_MAX)
    constexpr auto LIMIT = static_cast<float>(1LL << 36);
#else
    // int32: 31 - 8 (fraction) - 1 (point difference) = 22 bits
    constexpr auto LIMIT = static_cast<float>((1 << 22) - 1);
#endif

    outline->out.reserve(outline->path->pts.count);

    bbox = {{FLT_MAX, FLT_MAX}, {-FLT_MAX, -FLT_MAX}};

    for (auto& pt : outline->path->pts) {
        auto t = tvg::min({LIMIT, LIMIT}, tvg::max({-LIMIT, -LIMIT}, pt * transform));
        if (bbox.min.x > t.x) bbox.min.x = t.x;
        if (bbox.max.x < t.x) bbox.max.x = t.x;
        if (bbox.min.y > t.y) bbox.min.y = t.y;
        if (bbox.max.y < t.y) bbox.max.y = t.y;
        outline->out.push({static_cast<int_t>(t.x * 64.0f), static_cast<int_t>(t.y * 64.0f)});
    }
}

bool utilBBox(const BBox& box, const RenderRegion& clipBox, RenderRegion& renderBox, bool fastTrack)
{
#ifdef THORVG_64BIT_SUPPORT
    // the path coordinates may exceed the int32_t range of the region
    Point min = {static_cast<float>(clipBox.xMin), static_cast<float>(clipBox.yMin)};
    Point max = {static_cast<float>(clipBox.xMax), static_cast<float>(clipBox.yMax)};
    BBox bbox = {tvg::min(max, tvg::max(min, box.min)), tvg::min(max, tvg::max(min, box.max))};
#else
    auto& bbox = box;
#endif

    if (fastTrack) {
        renderBox.xMin = (int32_t)round(bbox.min.x);
        renderBox.yMin = (int32_t)round(bbox.min.y);
        renderBox.xMax = (int32_t)round(bbox.max.x);
        renderBox.yMax = (int32_t)round(bbox.max.y);
    } else {
        renderBox.xMin = (int32_t)floorf(bbox.min.x);
        renderBox.yMin = (int32_t)floorf(bbox.min.y);
        renderBox.xMax = (int32_t)ceilf(bbox.max.x);
        renderBox.yMax = (int32_t)ceilf(bbox.max.y);
    }
    renderBox.intersect(clipBox);
    return renderBox.valid();
}