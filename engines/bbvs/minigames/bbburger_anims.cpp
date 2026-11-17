/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "bbvs/minigames/bbburger.h"

namespace Bbvs {

static const int kAnim0FrameIndices[] = {0};
static const int16 kAnim0FrameTicks[] = {6};
static const BBRect kAnim0FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim1FrameIndices[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
static const int16 kAnim1FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim1FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim2FrameIndices[] = {12};
static const int16 kAnim2FrameTicks[] = {1};
static const BBRect kAnim2FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim3FrameIndices[] = {13};
static const int16 kAnim3FrameTicks[] = {1};
static const BBRect kAnim3FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim4FrameIndices[] = {14, 15};
static const int16 kAnim4FrameTicks[] = {6, 6};
static const BBRect kAnim4FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim5FrameIndices[] = {16};
static const int16 kAnim5FrameTicks[] = {6};
static const BBRect kAnim5FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim6FrameIndices[] = {17, 18, 19, 20, 21, 22};
static const int16 kAnim6FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim6FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim7FrameIndices[] = {23, 24, 25, 26, 27, 28};
static const int16 kAnim7FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim7FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim8FrameIndices[] = {29};
static const int16 kAnim8FrameTicks[] = {5};
static const BBRect kAnim8FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim9FrameIndices[] = {30, 31};
static const int16 kAnim9FrameTicks[] = {6, 6};
static const BBRect kAnim9FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim10FrameIndices[] = {32, 33, 34, 35, 36, 37, 38, 39, 38, 37, 38, 39, 38, 37, 36, 35, 34, 33, 32, 40, 41, 42, 40, 41, 42, 41, 40, 40, 32};
static const int16 kAnim10FrameTicks[] = {6, 6, 6, 6, 6, 12, 6, 12, 6, 18, 24, 18, 6, 6, 6, 6, 12, 6, 24, 8, 8, 12, 12, 8, 8, 6, 6, 24, 6};
static const BBRect kAnim10FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim11FrameIndices[] = {32, 43, 44, 45, 46, 45, 46, 45, 44, 43, 32};
static const int16 kAnim11FrameTicks[] = {8, 8, 8, 8, 18, 12, 12, 8, 8, 8, 8};
static const BBRect kAnim11FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim12FrameIndices[] = {32, 47, 48, 49, 50, 51, 52, 49, 51, 50, 52, 49, 48, 47, 32};
static const int16 kAnim12FrameTicks[] = {6, 6, 6, 12, 6, 6, 6, 12, 6, 6, 6, 24, 6, 6, 6};
static const BBRect kAnim12FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim13FrameIndices[] = {53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 81, 80, 83};
static const int16 kAnim13FrameTicks[] = {6, 6, 6, 6, 6, 32, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 14, 14, 16, 6, 6, 6, 6, 6, 6, 40};
static const BBRect kAnim13FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim14FrameIndices[] = {83};
static const int16 kAnim14FrameTicks[] = {10};
static const BBRect kAnim14FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim15FrameIndices[] = {84};
static const int16 kAnim15FrameTicks[] = {10};
static const BBRect kAnim15FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim16FrameIndices[] = {85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 94};
static const int16 kAnim16FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 48, 30, 24, 99};
static const BBRect kAnim16FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim17FrameIndices[] = {94};
static const int16 kAnim17FrameTicks[] = {10};
static const BBRect kAnim17FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim18FrameIndices[] = {96, 97, 98, 99};
static const int16 kAnim18FrameTicks[] = {4, 4, 4, 4};
static const BBRect kAnim18FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim19FrameIndices[] = {100, 101, 102};
static const int16 kAnim19FrameTicks[] = {4, 4, 4};
static const BBRect kAnim19FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim20FrameIndices[] = {103, 104, 105, 106};
static const int16 kAnim20FrameTicks[] = {4, 4, 4, 4};
static const BBRect kAnim20FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim21FrameIndices[] = {107, 108, 109};
static const int16 kAnim21FrameTicks[] = {4, 4, 4};
static const BBRect kAnim21FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim22FrameIndices[] = {110};
static const int16 kAnim22FrameTicks[] = {10};
static const BBRect kAnim22FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim23FrameIndices[] = {111};
static const int16 kAnim23FrameTicks[] = {10};
static const BBRect kAnim23FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim24FrameIndices[] = {112, 113, 114, 96};
static const int16 kAnim24FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim24FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim25FrameIndices[] = {115, 116, 117, 118};
static const int16 kAnim25FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim25FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim26FrameIndices[] = {119, 120, 121, 122, 123, 86};
static const int16 kAnim26FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim26FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim27FrameIndices[] = {115, 124, 125, 126, 127, 128};
static const int16 kAnim27FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim27FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim28FrameIndices[] = {129, 130, 114, 96};
static const int16 kAnim28FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim28FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim29FrameIndices[] = {111, 131, 117, 118};
static const int16 kAnim29FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim29FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim30FrameIndices[] = {132, 133, 122, 123, 134, 86};
static const int16 kAnim30FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim30FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim31FrameIndices[] = {111, 135, 136, 137, 138, 118};
static const int16 kAnim31FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim31FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim32FrameIndices[] = {139};
static const int16 kAnim32FrameTicks[] = {6};
static const BBRect kAnim32FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim33FrameIndices[] = {140};
static const int16 kAnim33FrameTicks[] = {6};
static const BBRect kAnim33FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim34FrameIndices[] = {141, 142, 141, 143, 141, 143};
static const int16 kAnim34FrameTicks[] = {6, 6, 10, 10, 6, 10};
static const BBRect kAnim34FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim35FrameIndices[] = {140, 141, 142, 141, 143, 144, 145, 146, 147, 146, 145, 144, 143, 141, 143, 141, 143, 141};
static const int16 kAnim35FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim35FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim36FrameIndices[] = {148, 149, 150, 151, 152, 141};
static const int16 kAnim36FrameTicks[] = {12, 6, 6, 6, 6, 12};
static const BBRect kAnim36FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim37FrameIndices[] = {153, 154, 155, 156, 157, 141};
static const int16 kAnim37FrameTicks[] = {12, 6, 6, 6, 6, 12};
static const BBRect kAnim37FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim38FrameIndices[] = {141, 142, 141, 143, 158, 159, 160, 159, 158, 141, 142, 141, 143, 161, 162, 163, 164, 165, 166, 167, 168};
static const int16 kAnim38FrameTicks[] = {12, 12, 12, 6, 6, 6, 6, 6, 6, 6, 12, 12, 6, 6, 6, 6, 6, 12, 6, 12, 6};
static const BBRect kAnim38FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim39FrameIndices[] = {169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181};
static const int16 kAnim39FrameTicks[] = {4, 4, 4, 4, 4, 4, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim39FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim40FrameIndices[] = {182, 183, 184, 185, 186, 187, 188, 189};
static const int16 kAnim40FrameTicks[] = {4, 4, 4, 4, 4, 4, 4, 4};
static const BBRect kAnim40FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim41FrameIndices[] = {190, 191, 192, 193, 194, 195, 196, 197};
static const int16 kAnim41FrameTicks[] = {4, 4, 4, 4, 4, 4, 4, 4};
static const BBRect kAnim41FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim42FrameIndices[] = {198};
static const int16 kAnim42FrameTicks[] = {30};
static const BBRect kAnim42FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim43FrameIndices[] = {199};
static const int16 kAnim43FrameTicks[] = {30};
static const BBRect kAnim43FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim44FrameIndices[] = {200};
static const int16 kAnim44FrameTicks[] = {30};
static const BBRect kAnim44FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim45FrameIndices[] = {201};
static const int16 kAnim45FrameTicks[] = {10};
static const BBRect kAnim45FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim46FrameIndices[] = {202, 203, 204};
static const int16 kAnim46FrameTicks[] = {8, 8, 8};
static const BBRect kAnim46FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim47FrameIndices[] = {204};
static const int16 kAnim47FrameTicks[] = {99};
static const BBRect kAnim47FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim48FrameIndices[] = {205};
static const int16 kAnim48FrameTicks[] = {6};
static const BBRect kAnim48FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim49FrameIndices[] = {206};
static const int16 kAnim49FrameTicks[] = {6};
static const BBRect kAnim49FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim50FrameIndices[] = {207};
static const int16 kAnim50FrameTicks[] = {6};
static const BBRect kAnim50FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim51FrameIndices[] = {208};
static const int16 kAnim51FrameTicks[] = {6};
static const BBRect kAnim51FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim52FrameIndices[] = {209, 210, 211, 212};
static const int16 kAnim52FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim52FrameRects[] = {{-2, -4, 5, 4}, {-2, -6, 5, 6}, {-6, -7, 11, 7}, {-7, -6, 14, 6}};
static const int kAnim53FrameIndices[] = {213, 214, 215, 216};
static const int16 kAnim53FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim53FrameRects[] = {{-5, -7, 10, 7}, {-3, -7, 7, 7}, {-2, -5, 5, 5}, {-2, -2, 5, 2}};
static const int kAnim54FrameIndices[] = {217, 218, 219, 220};
static const int16 kAnim54FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim54FrameRects[] = {{-8, -8, 18, 8}, {-4, -10, 10, 10}, {-4, -10, 9, 10}, {-7, -8, 17, 8}};
static const int kAnim55FrameIndices[] = {220, 221, 222, 217};
static const int16 kAnim55FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim55FrameRects[] = {{-7, -8, 17, 8}, {-5, -10, 9, 10}, {-3, -10, 9, 10}, {-8, -8, 18, 8}};
static const int kAnim56FrameIndices[] = {223, 224, 225, 226};
static const int16 kAnim56FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim56FrameRects[] = {{-7, -7, 17, 7}, {-6, -7, 16, 7}, {-7, -7, 17, 7}, {-5, -7, 15, 7}};
static const int kAnim57FrameIndices[] = {227, 228, 229, 230};
static const int16 kAnim57FrameTicks[] = {6, 6, 6, 6};
static const BBRect kAnim57FrameRects[] = {{-8, -7, 18, 7}, {-8, -7, 17, 7}, {-8, -7, 17, 7}, {-8, -7, 16, 7}};
static const int kAnim58FrameIndices[] = {226};
static const int16 kAnim58FrameTicks[] = {6};
static const BBRect kAnim58FrameRects[] = {{-5, -7, 15, 7}};
static const int kAnim59FrameIndices[] = {230};
static const int16 kAnim59FrameTicks[] = {6};
static const BBRect kAnim59FrameRects[] = {{-8, -7, 16, 7}};
static const int kAnim60FrameIndices[] = {231, 232, 233, 234, 235, 236, 237};
static const int16 kAnim60FrameTicks[] = {10, 10, 10, 10, 10, 10, 10};
static const BBRect kAnim60FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim61FrameIndices[] = {238};
static const int16 kAnim61FrameTicks[] = {10};
static const BBRect kAnim61FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim62FrameIndices[] = {239, 240, 241, 242, 243};
static const int16 kAnim62FrameTicks[] = {10, 10, 10, 10, 10};
static const BBRect kAnim62FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim63FrameIndices[] = {244, 245, 246, 247, 248, 249, 250, 251, 252};
static const int16 kAnim63FrameTicks[] = {10, 10, 10, 10, 10, 10, 10, 10, 10};
static const BBRect kAnim63FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim64FrameIndices[] = {253};
static const int16 kAnim64FrameTicks[] = {10};
static const BBRect kAnim64FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim65FrameIndices[] = {254, 255, 256, 257, 258, 259};
static const int16 kAnim65FrameTicks[] = {10, 10, 10, 10, 10, 10};
static const BBRect kAnim65FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim66FrameIndices[] = {260, 261, 262, 263, 264, 265, 266};
static const int16 kAnim66FrameTicks[] = {10, 10, 10, 10, 10, 10, 10};
static const BBRect kAnim66FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim67FrameIndices[] = {267};
static const int16 kAnim67FrameTicks[] = {10};
static const BBRect kAnim67FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim68FrameIndices[] = {268, 269, 270, 271, 272};
static const int16 kAnim68FrameTicks[] = {10, 10, 10, 10, 10};
static const BBRect kAnim68FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim69FrameIndices[] = {273, 274, 275, 276, 277, 278, 279, 280};
static const int16 kAnim69FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim69FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim70FrameIndices[] = {281, 282, 283, 284, 285, 286, 287};
static const int16 kAnim70FrameTicks[] = {30, 6, 6, 6, 8, 8, 20};
static const BBRect kAnim70FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim71FrameIndices[] = {285};
static const int16 kAnim71FrameTicks[] = {10};
static const BBRect kAnim71FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim72FrameIndices[] = {288, 289, 290, 291, 292, 293, 294, 295};
static const int16 kAnim72FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim72FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim73FrameIndices[] = {296, 297, 298, 299, 300, 301, 302};
static const int16 kAnim73FrameTicks[] = {30, 6, 6, 6, 8, 8, 20};
static const BBRect kAnim73FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim74FrameIndices[] = {303};
static const int16 kAnim74FrameTicks[] = {10};
static const BBRect kAnim74FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim75FrameIndices[] = {304, 305, 306, 307, 308, 309, 310, 311};
static const int16 kAnim75FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim75FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim76FrameIndices[] = {312, 313, 314, 315, 316, 317, 318, 319, 319};
static const int16 kAnim76FrameTicks[] = {30, 6, 6, 6, 6, 8, 8, 4, 4};
static const BBRect kAnim76FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim77FrameIndices[] = {317};
static const int16 kAnim77FrameTicks[] = {10};
static const BBRect kAnim77FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim78FrameIndices[] = {320, 321, 322, 323, 324, 325, 326, 327};
static const int16 kAnim78FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim78FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim79FrameIndices[] = {328};
static const int16 kAnim79FrameTicks[] = {10};
static const BBRect kAnim79FrameRects[] = {{-11, -84, 23, 84}};
static const int kAnim80FrameIndices[] = {329};
static const int16 kAnim80FrameTicks[] = {10};
static const BBRect kAnim80FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim81FrameIndices[] = {330, 331, 332, 333, 334, 335, 336, 337};
static const int16 kAnim81FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim81FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim82FrameIndices[] = {338};
static const int16 kAnim82FrameTicks[] = {10};
static const BBRect kAnim82FrameRects[] = {{-12, -84, 23, 84}};
static const int kAnim83FrameIndices[] = {339};
static const int16 kAnim83FrameTicks[] = {10};
static const BBRect kAnim83FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim84FrameIndices[] = {340, 341, 342, 343, 344, 345, 346, 347};
static const int16 kAnim84FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim84FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim85FrameIndices[] = {348};
static const int16 kAnim85FrameTicks[] = {10};
static const BBRect kAnim85FrameRects[] = {{-8, -92, 20, 92}};
static const int kAnim86FrameIndices[] = {349};
static const int16 kAnim86FrameTicks[] = {10};
static const BBRect kAnim86FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim87FrameIndices[] = {350, 351, 352, 353, 354, 355, 356, 357};
static const int16 kAnim87FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim87FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim88FrameIndices[] = {358};
static const int16 kAnim88FrameTicks[] = {10};
static const BBRect kAnim88FrameRects[] = {{-11, -92, 20, 92}};
static const int kAnim89FrameIndices[] = {359};
static const int16 kAnim89FrameTicks[] = {10};
static const BBRect kAnim89FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim90FrameIndices[] = {360, 361, 362, 363, 364, 365, 366, 367};
static const int16 kAnim90FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim90FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim91FrameIndices[] = {368};
static const int16 kAnim91FrameTicks[] = {10};
static const BBRect kAnim91FrameRects[] = {{-9, -94, 18, 94}};
static const int kAnim92FrameIndices[] = {369};
static const int16 kAnim92FrameTicks[] = {10};
static const BBRect kAnim92FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim93FrameIndices[] = {370, 371, 372, 373, 374, 375, 376, 377};
static const int16 kAnim93FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim93FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim94FrameIndices[] = {378};
static const int16 kAnim94FrameTicks[] = {10};
static const BBRect kAnim94FrameRects[] = {{-8, -94, 18, 94}};
static const int kAnim95FrameIndices[] = {379};
static const int16 kAnim95FrameTicks[] = {10};
static const BBRect kAnim95FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim96FrameIndices[] = {380, 381, 382, 383, 384, 385, 386, 387};
static const int16 kAnim96FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim96FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim97FrameIndices[] = {388};
static const int16 kAnim97FrameTicks[] = {10};
static const BBRect kAnim97FrameRects[] = {{-17, -92, 29, 92}};
static const int kAnim98FrameIndices[] = {389};
static const int16 kAnim98FrameTicks[] = {10};
static const BBRect kAnim98FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim99FrameIndices[] = {390, 391, 392, 393, 394, 395, 396, 397};
static const int16 kAnim99FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim99FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim100FrameIndices[] = {398};
static const int16 kAnim100FrameTicks[] = {10};
static const BBRect kAnim100FrameRects[] = {{-12, -92, 29, 92}};
static const int kAnim101FrameIndices[] = {399};
static const int16 kAnim101FrameTicks[] = {10};
static const BBRect kAnim101FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim102FrameIndices[] = {400, 401, 402, 403, 404, 405, 406, 407};
static const int16 kAnim102FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim102FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim103FrameIndices[] = {408};
static const int16 kAnim103FrameTicks[] = {20};
static const BBRect kAnim103FrameRects[] = {{-7, -78, 17, 78}};
static const int kAnim104FrameIndices[] = {409};
static const int16 kAnim104FrameTicks[] = {10};
static const BBRect kAnim104FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim105FrameIndices[] = {410, 411, 412, 413, 414, 415, 416, 417};
static const int16 kAnim105FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim105FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim106FrameIndices[] = {418};
static const int16 kAnim106FrameTicks[] = {20};
static const BBRect kAnim106FrameRects[] = {{-9, -78, 17, 78}};
static const int kAnim107FrameIndices[] = {419};
static const int16 kAnim107FrameTicks[] = {10};
static const BBRect kAnim107FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim108FrameIndices[] = {420, 421, 422, 423, 424, 425, 426, 427};
static const int16 kAnim108FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim108FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim109FrameIndices[] = {428};
static const int16 kAnim109FrameTicks[] = {10};
static const BBRect kAnim109FrameRects[] = {{-7, -75, 17, 75}};
static const int kAnim110FrameIndices[] = {429};
static const int16 kAnim110FrameTicks[] = {10};
static const BBRect kAnim110FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim111FrameIndices[] = {430, 431, 432, 433, 434, 435, 436, 437};
static const int16 kAnim111FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim111FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim112FrameIndices[] = {438};
static const int16 kAnim112FrameTicks[] = {10};
static const BBRect kAnim112FrameRects[] = {{-10, -75, 18, 75}};
static const int kAnim113FrameIndices[] = {439};
static const int16 kAnim113FrameTicks[] = {10};
static const BBRect kAnim113FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim114FrameIndices[] = {440, 441, 442, 443, 444, 445, 446, 447};
static const int16 kAnim114FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim114FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim115FrameIndices[] = {448};
static const int16 kAnim115FrameTicks[] = {10};
static const BBRect kAnim115FrameRects[] = {{-8, -89, 17, 89}};
static const int kAnim116FrameIndices[] = {449};
static const int16 kAnim116FrameTicks[] = {10};
static const BBRect kAnim116FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim117FrameIndices[] = {450, 451, 452, 453, 454, 455, 456, 457};
static const int16 kAnim117FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim117FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim118FrameIndices[] = {458};
static const int16 kAnim118FrameTicks[] = {10};
static const BBRect kAnim118FrameRects[] = {{-8, -89, 17, 89}};
static const int kAnim119FrameIndices[] = {459};
static const int16 kAnim119FrameTicks[] = {10};
static const BBRect kAnim119FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim120FrameIndices[] = {460, 461, 462, 463, 464, 465, 466, 467};
static const int16 kAnim120FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim120FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim121FrameIndices[] = {468};
static const int16 kAnim121FrameTicks[] = {10};
static const BBRect kAnim121FrameRects[] = {{-7, -76, 19, 76}};
static const int kAnim122FrameIndices[] = {469};
static const int16 kAnim122FrameTicks[] = {10};
static const BBRect kAnim122FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim123FrameIndices[] = {470, 471, 472, 473, 474, 475, 476, 477};
static const int16 kAnim123FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim123FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim124FrameIndices[] = {478};
static const int16 kAnim124FrameTicks[] = {10};
static const BBRect kAnim124FrameRects[] = {{-11, -76, 19, 76}};
static const int kAnim125FrameIndices[] = {479};
static const int16 kAnim125FrameTicks[] = {10};
static const BBRect kAnim125FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim126FrameIndices[] = {480, 481, 482, 483, 484, 485, 486, 487};
static const int16 kAnim126FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim126FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim127FrameIndices[] = {488};
static const int16 kAnim127FrameTicks[] = {10};
static const BBRect kAnim127FrameRects[] = {{-7, -89, 21, 89}};
static const int kAnim128FrameIndices[] = {489};
static const int16 kAnim128FrameTicks[] = {10};
static const BBRect kAnim128FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim129FrameIndices[] = {490, 491, 492, 493, 494, 495, 496, 497};
static const int16 kAnim129FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim129FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim130FrameIndices[] = {498};
static const int16 kAnim130FrameTicks[] = {10};
static const BBRect kAnim130FrameRects[] = {{-13, -89, 21, 89}};
static const int kAnim131FrameIndices[] = {499};
static const int16 kAnim131FrameTicks[] = {10};
static const BBRect kAnim131FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim132FrameIndices[] = {500, 501, 502, 503, 504, 505, 506, 507};
static const int16 kAnim132FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim132FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim133FrameIndices[] = {508};
static const int16 kAnim133FrameTicks[] = {10};
static const BBRect kAnim133FrameRects[] = {{-14, -82, 22, 82}};
static const int kAnim134FrameIndices[] = {509};
static const int16 kAnim134FrameTicks[] = {10};
static const BBRect kAnim134FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim135FrameIndices[] = {510, 511, 512, 513, 514, 515, 516, 517};
static const int16 kAnim135FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim135FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim136FrameIndices[] = {518};
static const int16 kAnim136FrameTicks[] = {10};
static const BBRect kAnim136FrameRects[] = {{-7, -82, 22, 82}};
static const int kAnim137FrameIndices[] = {519};
static const int16 kAnim137FrameTicks[] = {10};
static const BBRect kAnim137FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim138FrameIndices[] = {520, 521, 522, 523, 524, 525, 526, 527};
static const int16 kAnim138FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim138FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim139FrameIndices[] = {528};
static const int16 kAnim139FrameTicks[] = {10};
static const BBRect kAnim139FrameRects[] = {{-8, -86, 22, 86}};
static const int kAnim140FrameIndices[] = {529};
static const int16 kAnim140FrameTicks[] = {10};
static const BBRect kAnim140FrameRects[] = {{0, 0, 0, 0}};
static const int kAnim141FrameIndices[] = {530, 531, 532, 533, 534, 535, 536, 537};
static const int16 kAnim141FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim141FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim142FrameIndices[] = {538};
static const int16 kAnim142FrameTicks[] = {10};
static const BBRect kAnim142FrameRects[] = {{-13, -86, 22, 86}};
static const int kAnim143FrameIndices[] = {539};
static const int16 kAnim143FrameTicks[] = {10};
static const BBRect kAnim143FrameRects[] = {{0, 0, 0, 0}};
static const ObjAnimation kAnimations[] = {
	{1, kAnim0FrameIndices, kAnim0FrameTicks, kAnim0FrameRects},
	{11, kAnim1FrameIndices, kAnim1FrameTicks, kAnim1FrameRects},
	{1, kAnim2FrameIndices, kAnim2FrameTicks, kAnim2FrameRects},
	{1, kAnim3FrameIndices, kAnim3FrameTicks, kAnim3FrameRects},
	{2, kAnim4FrameIndices, kAnim4FrameTicks, kAnim4FrameRects},
	{1, kAnim5FrameIndices, kAnim5FrameTicks, kAnim5FrameRects},
	{6, kAnim6FrameIndices, kAnim6FrameTicks, kAnim6FrameRects},
	{6, kAnim7FrameIndices, kAnim7FrameTicks, kAnim7FrameRects},
	{1, kAnim8FrameIndices, kAnim8FrameTicks, kAnim8FrameRects},
	{2, kAnim9FrameIndices, kAnim9FrameTicks, kAnim9FrameRects},
	{29, kAnim10FrameIndices, kAnim10FrameTicks, kAnim10FrameRects},
	{11, kAnim11FrameIndices, kAnim11FrameTicks, kAnim11FrameRects},
	{15, kAnim12FrameIndices, kAnim12FrameTicks, kAnim12FrameRects},
	{33, kAnim13FrameIndices, kAnim13FrameTicks, kAnim13FrameRects},
	{1, kAnim14FrameIndices, kAnim14FrameTicks, kAnim14FrameRects},
	{1, kAnim15FrameIndices, kAnim15FrameTicks, kAnim15FrameRects},
	{12, kAnim16FrameIndices, kAnim16FrameTicks, kAnim16FrameRects},
	{1, kAnim17FrameIndices, kAnim17FrameTicks, kAnim17FrameRects},
	{4, kAnim18FrameIndices, kAnim18FrameTicks, kAnim18FrameRects},
	{3, kAnim19FrameIndices, kAnim19FrameTicks, kAnim19FrameRects},
	{4, kAnim20FrameIndices, kAnim20FrameTicks, kAnim20FrameRects},
	{3, kAnim21FrameIndices, kAnim21FrameTicks, kAnim21FrameRects},
	{1, kAnim22FrameIndices, kAnim22FrameTicks, kAnim22FrameRects},
	{1, kAnim23FrameIndices, kAnim23FrameTicks, kAnim23FrameRects},
	{4, kAnim24FrameIndices, kAnim24FrameTicks, kAnim24FrameRects},
	{4, kAnim25FrameIndices, kAnim25FrameTicks, kAnim25FrameRects},
	{6, kAnim26FrameIndices, kAnim26FrameTicks, kAnim26FrameRects},
	{6, kAnim27FrameIndices, kAnim27FrameTicks, kAnim27FrameRects},
	{4, kAnim28FrameIndices, kAnim28FrameTicks, kAnim28FrameRects},
	{4, kAnim29FrameIndices, kAnim29FrameTicks, kAnim29FrameRects},
	{6, kAnim30FrameIndices, kAnim30FrameTicks, kAnim30FrameRects},
	{6, kAnim31FrameIndices, kAnim31FrameTicks, kAnim31FrameRects},
	{1, kAnim32FrameIndices, kAnim32FrameTicks, kAnim32FrameRects},
	{1, kAnim33FrameIndices, kAnim33FrameTicks, kAnim33FrameRects},
	{6, kAnim34FrameIndices, kAnim34FrameTicks, kAnim34FrameRects},
	{18, kAnim35FrameIndices, kAnim35FrameTicks, kAnim35FrameRects},
	{6, kAnim36FrameIndices, kAnim36FrameTicks, kAnim36FrameRects},
	{6, kAnim37FrameIndices, kAnim37FrameTicks, kAnim37FrameRects},
	{21, kAnim38FrameIndices, kAnim38FrameTicks, kAnim38FrameRects},
	{13, kAnim39FrameIndices, kAnim39FrameTicks, kAnim39FrameRects},
	{8, kAnim40FrameIndices, kAnim40FrameTicks, kAnim40FrameRects},
	{8, kAnim41FrameIndices, kAnim41FrameTicks, kAnim41FrameRects},
	{1, kAnim42FrameIndices, kAnim42FrameTicks, kAnim42FrameRects},
	{1, kAnim43FrameIndices, kAnim43FrameTicks, kAnim43FrameRects},
	{1, kAnim44FrameIndices, kAnim44FrameTicks, kAnim44FrameRects},
	{1, kAnim45FrameIndices, kAnim45FrameTicks, kAnim45FrameRects},
	{3, kAnim46FrameIndices, kAnim46FrameTicks, kAnim46FrameRects},
	{1, kAnim47FrameIndices, kAnim47FrameTicks, kAnim47FrameRects},
	{1, kAnim48FrameIndices, kAnim48FrameTicks, kAnim48FrameRects},
	{1, kAnim49FrameIndices, kAnim49FrameTicks, kAnim49FrameRects},
	{1, kAnim50FrameIndices, kAnim50FrameTicks, kAnim50FrameRects},
	{1, kAnim51FrameIndices, kAnim51FrameTicks, kAnim51FrameRects},
	{4, kAnim52FrameIndices, kAnim52FrameTicks, kAnim52FrameRects},
	{4, kAnim53FrameIndices, kAnim53FrameTicks, kAnim53FrameRects},
	{4, kAnim54FrameIndices, kAnim54FrameTicks, kAnim54FrameRects},
	{4, kAnim55FrameIndices, kAnim55FrameTicks, kAnim55FrameRects},
	{4, kAnim56FrameIndices, kAnim56FrameTicks, kAnim56FrameRects},
	{4, kAnim57FrameIndices, kAnim57FrameTicks, kAnim57FrameRects},
	{1, kAnim58FrameIndices, kAnim58FrameTicks, kAnim58FrameRects},
	{1, kAnim59FrameIndices, kAnim59FrameTicks, kAnim59FrameRects},
	{7, kAnim60FrameIndices, kAnim60FrameTicks, kAnim60FrameRects},
	{1, kAnim61FrameIndices, kAnim61FrameTicks, kAnim61FrameRects},
	{5, kAnim62FrameIndices, kAnim62FrameTicks, kAnim62FrameRects},
	{9, kAnim63FrameIndices, kAnim63FrameTicks, kAnim63FrameRects},
	{1, kAnim64FrameIndices, kAnim64FrameTicks, kAnim64FrameRects},
	{6, kAnim65FrameIndices, kAnim65FrameTicks, kAnim65FrameRects},
	{7, kAnim66FrameIndices, kAnim66FrameTicks, kAnim66FrameRects},
	{1, kAnim67FrameIndices, kAnim67FrameTicks, kAnim67FrameRects},
	{5, kAnim68FrameIndices, kAnim68FrameTicks, kAnim68FrameRects},
	{8, kAnim69FrameIndices, kAnim69FrameTicks, kAnim69FrameRects},
	{7, kAnim70FrameIndices, kAnim70FrameTicks, kAnim70FrameRects},
	{1, kAnim71FrameIndices, kAnim71FrameTicks, kAnim71FrameRects},
	{8, kAnim72FrameIndices, kAnim72FrameTicks, kAnim72FrameRects},
	{7, kAnim73FrameIndices, kAnim73FrameTicks, kAnim73FrameRects},
	{1, kAnim74FrameIndices, kAnim74FrameTicks, kAnim74FrameRects},
	{8, kAnim75FrameIndices, kAnim75FrameTicks, kAnim75FrameRects},
	{9, kAnim76FrameIndices, kAnim76FrameTicks, kAnim76FrameRects},
	{1, kAnim77FrameIndices, kAnim77FrameTicks, kAnim77FrameRects},
	{8, kAnim78FrameIndices, kAnim78FrameTicks, kAnim78FrameRects},
	{1, kAnim79FrameIndices, kAnim79FrameTicks, kAnim79FrameRects},
	{1, kAnim80FrameIndices, kAnim80FrameTicks, kAnim80FrameRects},
	{8, kAnim81FrameIndices, kAnim81FrameTicks, kAnim81FrameRects},
	{1, kAnim82FrameIndices, kAnim82FrameTicks, kAnim82FrameRects},
	{1, kAnim83FrameIndices, kAnim83FrameTicks, kAnim83FrameRects},
	{8, kAnim84FrameIndices, kAnim84FrameTicks, kAnim84FrameRects},
	{1, kAnim85FrameIndices, kAnim85FrameTicks, kAnim85FrameRects},
	{1, kAnim86FrameIndices, kAnim86FrameTicks, kAnim86FrameRects},
	{8, kAnim87FrameIndices, kAnim87FrameTicks, kAnim87FrameRects},
	{1, kAnim88FrameIndices, kAnim88FrameTicks, kAnim88FrameRects},
	{1, kAnim89FrameIndices, kAnim89FrameTicks, kAnim89FrameRects},
	{8, kAnim90FrameIndices, kAnim90FrameTicks, kAnim90FrameRects},
	{1, kAnim91FrameIndices, kAnim91FrameTicks, kAnim91FrameRects},
	{1, kAnim92FrameIndices, kAnim92FrameTicks, kAnim92FrameRects},
	{8, kAnim93FrameIndices, kAnim93FrameTicks, kAnim93FrameRects},
	{1, kAnim94FrameIndices, kAnim94FrameTicks, kAnim94FrameRects},
	{1, kAnim95FrameIndices, kAnim95FrameTicks, kAnim95FrameRects},
	{8, kAnim96FrameIndices, kAnim96FrameTicks, kAnim96FrameRects},
	{1, kAnim97FrameIndices, kAnim97FrameTicks, kAnim97FrameRects},
	{1, kAnim98FrameIndices, kAnim98FrameTicks, kAnim98FrameRects},
	{8, kAnim99FrameIndices, kAnim99FrameTicks, kAnim99FrameRects},
	{1, kAnim100FrameIndices, kAnim100FrameTicks, kAnim100FrameRects},
	{1, kAnim101FrameIndices, kAnim101FrameTicks, kAnim101FrameRects},
	{8, kAnim102FrameIndices, kAnim102FrameTicks, kAnim102FrameRects},
	{1, kAnim103FrameIndices, kAnim103FrameTicks, kAnim103FrameRects},
	{1, kAnim104FrameIndices, kAnim104FrameTicks, kAnim104FrameRects},
	{8, kAnim105FrameIndices, kAnim105FrameTicks, kAnim105FrameRects},
	{1, kAnim106FrameIndices, kAnim106FrameTicks, kAnim106FrameRects},
	{1, kAnim107FrameIndices, kAnim107FrameTicks, kAnim107FrameRects},
	{8, kAnim108FrameIndices, kAnim108FrameTicks, kAnim108FrameRects},
	{1, kAnim109FrameIndices, kAnim109FrameTicks, kAnim109FrameRects},
	{1, kAnim110FrameIndices, kAnim110FrameTicks, kAnim110FrameRects},
	{8, kAnim111FrameIndices, kAnim111FrameTicks, kAnim111FrameRects},
	{1, kAnim112FrameIndices, kAnim112FrameTicks, kAnim112FrameRects},
	{1, kAnim113FrameIndices, kAnim113FrameTicks, kAnim113FrameRects},
	{8, kAnim114FrameIndices, kAnim114FrameTicks, kAnim114FrameRects},
	{1, kAnim115FrameIndices, kAnim115FrameTicks, kAnim115FrameRects},
	{1, kAnim116FrameIndices, kAnim116FrameTicks, kAnim116FrameRects},
	{8, kAnim117FrameIndices, kAnim117FrameTicks, kAnim117FrameRects},
	{1, kAnim118FrameIndices, kAnim118FrameTicks, kAnim118FrameRects},
	{1, kAnim119FrameIndices, kAnim119FrameTicks, kAnim119FrameRects},
	{8, kAnim120FrameIndices, kAnim120FrameTicks, kAnim120FrameRects},
	{1, kAnim121FrameIndices, kAnim121FrameTicks, kAnim121FrameRects},
	{1, kAnim122FrameIndices, kAnim122FrameTicks, kAnim122FrameRects},
	{8, kAnim123FrameIndices, kAnim123FrameTicks, kAnim123FrameRects},
	{1, kAnim124FrameIndices, kAnim124FrameTicks, kAnim124FrameRects},
	{1, kAnim125FrameIndices, kAnim125FrameTicks, kAnim125FrameRects},
	{8, kAnim126FrameIndices, kAnim126FrameTicks, kAnim126FrameRects},
	{1, kAnim127FrameIndices, kAnim127FrameTicks, kAnim127FrameRects},
	{1, kAnim128FrameIndices, kAnim128FrameTicks, kAnim128FrameRects},
	{8, kAnim129FrameIndices, kAnim129FrameTicks, kAnim129FrameRects},
	{1, kAnim130FrameIndices, kAnim130FrameTicks, kAnim130FrameRects},
	{1, kAnim131FrameIndices, kAnim131FrameTicks, kAnim131FrameRects},
	{8, kAnim132FrameIndices, kAnim132FrameTicks, kAnim132FrameRects},
	{1, kAnim133FrameIndices, kAnim133FrameTicks, kAnim133FrameRects},
	{1, kAnim134FrameIndices, kAnim134FrameTicks, kAnim134FrameRects},
	{8, kAnim135FrameIndices, kAnim135FrameTicks, kAnim135FrameRects},
	{1, kAnim136FrameIndices, kAnim136FrameTicks, kAnim136FrameRects},
	{1, kAnim137FrameIndices, kAnim137FrameTicks, kAnim137FrameRects},
	{8, kAnim138FrameIndices, kAnim138FrameTicks, kAnim138FrameRects},
	{1, kAnim139FrameIndices, kAnim139FrameTicks, kAnim139FrameRects},
	{1, kAnim140FrameIndices, kAnim140FrameTicks, kAnim140FrameRects},
	{8, kAnim141FrameIndices, kAnim141FrameTicks, kAnim141FrameRects},
	{1, kAnim142FrameIndices, kAnim142FrameTicks, kAnim142FrameRects},
	{1, kAnim143FrameIndices, kAnim143FrameTicks, kAnim143FrameRects}
};

const ObjAnimation *MinigameBbBurger::getAnimation(int animIndex) const {
	assert(animIndex >= 0 && animIndex < ARRAYSIZE(kAnimations));
	return &kAnimations[animIndex];
}

} // End of namespace Bbvs
