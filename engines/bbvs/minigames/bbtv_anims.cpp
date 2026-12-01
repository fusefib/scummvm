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

#include "bbvs/minigames/bbtv.h"

namespace Bbvs {

static const int kAnim0FrameIndices[] = {0};
static const int16 kAnim0FrameTicks[] = {6};
static const int kAnim1FrameIndices[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
static const int16 kAnim1FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim2FrameIndices[] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20};
static const int16 kAnim2FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim3FrameIndices[] = {21};
static const int16 kAnim3FrameTicks[] = {1};
static const int kAnim4FrameIndices[] = {22};
static const int16 kAnim4FrameTicks[] = {1};
static const int kAnim5FrameIndices[] = {23};
static const int16 kAnim5FrameTicks[] = {2};
static const int kAnim6FrameIndices[] = {24};
static const int16 kAnim6FrameTicks[] = {1};
static const int kAnim7FrameIndices[] = {25, 26};
static const int16 kAnim7FrameTicks[] = {6, 6};
static const int kAnim8FrameIndices[] = {27, 28, 29, 30, 31, 32};
static const int16 kAnim8FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const int kAnim9FrameIndices[] = {33, 34, 35, 36, 37, 38};
static const int16 kAnim9FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const int kAnim10FrameIndices[] = {39};
static const int16 kAnim10FrameTicks[] = {5};
static const int kAnim11FrameIndices[] = {40, 41, 42, 43, 44, 41, 42, 40, 44, 43, 41};
static const int16 kAnim11FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim12FrameIndices[] = {45, 46};
static const int16 kAnim12FrameTicks[] = {8, 8};
static const int kAnim13FrameIndices[] = {47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60};
static const int16 kAnim13FrameTicks[] = {26, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim14FrameIndices[] = {61, 62, 63, 64, 63, 64, 65, 66, 62, 61, 65, 61, 66, 63, 66, 64, 66, 65, 62, 64};
static const int16 kAnim14FrameTicks[] = {46, 27, 24, 25, 19, 20, 22, 17, 16, 51, 25, 23, 17, 15, 15, 19, 15, 35, 23, 23};
static const int kAnim15FrameIndices[] = {61, 67, 68, 69, 70, 71, 72, 73};
static const int16 kAnim15FrameTicks[] = {8, 8, 8, 8, 8, 8, 8, 8};
static const int kAnim16FrameIndices[] = {74, 75, 76, 77, 78, 79, 80, 79, 78, 77, 76, 75};
static const int16 kAnim16FrameTicks[] = {42, 6, 6, 6, 6, 8, 12, 6, 6, 7, 8, 9};
static const int kAnim17FrameIndices[] = {81, 82, 83, 84, 85, 86, 85, 84, 83, 82, 81, 82, 83, 84, 85, 86, 85, 84, 83, 82, 81, 82, 83, 84, 85, 86, 85, 84, 83, 82, 81, 87, 88, 87, 89, 88, 87, 88, 87, 88, 89, 90, 91, 90, 91, 90, 91, 90, 91, 87, 88, 89, 87, 81, 82, 83, 84, 85, 86, 85, 84, 83, 82, 81, 82, 83, 84, 85, 86, 85, 84, 92, 93, 92, 94, 92, 93, 92, 94, 93, 92, 95, 96, 94, 92, 93, 97, 98, 99, 100, 101, 102, 103, 104};
static const int16 kAnim17FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 6, 6, 8, 8, 6, 8, 8, 6, 6, 8, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim18FrameIndices[] = {105, 106, 107, 108, 107, 109, 110, 111, 112, 113, 109, 105, 111, 114, 115, 116, 110, 106, 111, 112, 108, 107, 113, 105, 110, 115, 114, 110, 117, 118, 119, 117, 119, 118, 117, 119, 118, 120, 121, 122, 121, 122, 120, 121, 122, 120, 121, 120, 122, 123, 124, 125, 123, 125, 124, 123, 125, 124, 125, 123, 125, 124, 126, 127, 128, 127, 126, 128, 127, 128, 126, 127, 126, 128, 126, 129, 130, 131, 130, 129, 131, 130, 131, 129, 130, 131, 129, 131, 132, 133, 134, 133, 132, 134, 132, 133, 134, 133, 132};
static const int16 kAnim18FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim19FrameIndices[] = {135, 136, 137, 138, 139, 140, 138, 136, 137, 138, 136, 137, 138, 139, 140, 138, 139, 140, 138, 136, 137, 138, 139, 140, 141, 142, 143, 144, 142, 141, 143, 142, 141, 144, 143, 142, 144, 143, 141, 145, 146, 147, 145, 146, 147, 145, 146, 147, 145};
static const int16 kAnim19FrameTicks[] = {60, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim20FrameIndices[] = {148, 149, 150, 149, 148, 150, 149, 148, 149, 148, 150, 148, 149, 150, 149, 150, 148, 149, 148, 151, 152, 153, 151, 153, 152, 151, 153, 152, 151, 153, 152, 151, 153, 152, 151, 154, 155, 156, 157, 158, 157, 159, 155, 154, 157, 156, 155, 158, 155, 159, 157, 158, 155, 156, 158, 155, 160, 161, 162, 163, 160, 161, 162, 163, 162, 161, 160, 163, 162, 161, 162, 163, 160, 161, 162, 163};
static const int16 kAnim20FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim21FrameIndices[] = {164, 165, 164, 165, 164, 165, 164, 165, 164, 165, 164, 165, 164, 165, 166, 167, 168, 167, 166, 167, 166, 168, 167, 168, 166, 167, 168, 167, 166, 168, 166, 167, 166, 168, 164, 165, 164, 165, 164, 165, 164, 165, 164, 165, 164, 165, 164, 165, 169, 170, 169, 170, 169, 170, 169, 170, 169, 170, 169, 170, 169, 170, 168, 166, 167, 168, 167, 166, 168, 166, 167, 168, 167, 166, 167, 166, 171, 165, 171, 165, 171, 165, 171, 165, 171, 165, 171, 165, 172, 173, 174, 173, 172, 174, 173, 172, 174, 173, 172};
static const int16 kAnim21FrameTicks[] = {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
static const int kAnim22FrameIndices[] = {175, 176, 177, 176, 175, 177, 176, 175, 177, 176, 175, 176, 175, 177, 175, 177, 176, 175, 177, 175, 176, 177, 178, 179, 180, 178, 179, 180, 179, 178, 180, 179, 180, 178, 181, 182, 183, 184, 185, 186, 187, 188, 189, 188, 187, 189, 187, 188, 187, 188, 189, 187};
static const int16 kAnim22FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim23FrameIndices[] = {190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 199, 198, 200, 199, 198, 199, 200, 198, 199, 200, 198, 200, 199, 198, 200, 199, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 206, 207, 208, 207, 206, 208, 207, 208, 206, 207, 208, 206, 207, 206, 208, 207, 206, 207, 208, 206};
static const int16 kAnim23FrameTicks[] = {98, 98, 98, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
static const int kAnim24FrameIndices[] = {209, 210, 211, 209, 211, 210, 209, 210, 211, 210, 211, 209, 210, 209, 211, 210, 211, 210, 211, 210, 209, 212, 213, 214, 212, 214, 213, 212, 213, 214, 212, 213, 214, 213, 212, 213, 215, 216, 217, 218, 219, 220, 221, 222, 223, 221, 223, 222, 223, 221, 223, 222, 223, 221, 222, 221, 223, 220, 219, 218, 217, 216, 215, 214, 224, 225, 226, 224, 226, 225, 226, 225, 225, 224, 226, 225, 226, 225, 224, 226, 225};
static const int16 kAnim24FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim25FrameIndices[] = {227, 228, 229, 228, 229, 228, 229, 228, 229, 228, 230, 229, 230, 229, 230, 229, 230, 229, 230, 227, 231, 232, 233, 234, 233, 229, 233, 229, 233, 229, 233, 229, 233, 235, 236, 237, 236, 235, 236, 237, 236, 237, 236, 235, 238, 239, 238, 235, 236, 237, 236, 235, 238, 239, 238, 239, 238, 235, 236};
static const int16 kAnim25FrameTicks[] = {86, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 86, 8, 8, 8, 8, 10, 10, 10, 10, 10, 10, 10, 10, 10, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
static const int kAnim26FrameIndices[] = {240, 241, 242, 243, 244, 245, 246, 247, 248, 240, 241, 242, 243, 244, 245, 246, 247, 248, 240, 241, 242, 243, 244, 245, 246, 247, 248, 240, 241, 242, 243, 244, 249, 250, 250, 251, 249, 251, 250, 249, 251, 250, 249, 250, 251, 250, 249, 250, 249, 251, 249, 250, 252, 253, 254, 253, 252, 253, 254, 252, 253, 254, 252, 254, 253, 252};
static const int16 kAnim26FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim27FrameIndices[] = {255, 256, 257, 256, 255, 256, 257, 256, 255, 256, 257, 256, 255, 256, 257, 256, 255, 256, 257, 256, 255, 256, 258, 259, 260, 261, 262, 259, 262, 259, 262, 259, 262, 259, 262, 259, 262, 263, 264, 265, 266, 265, 264, 265, 266, 265, 264, 265, 266, 265, 264, 265, 266};
static const int16 kAnim27FrameTicks[] = {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 78, 22, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 78, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
static const int kAnim28FrameIndices[] = {267, 268, 269, 267, 269, 268, 267, 268, 269, 268, 267, 269, 268, 267, 268, 269, 267, 269, 267, 270, 271, 272, 271, 272, 270, 271, 272, 270, 272, 271, 273, 274, 275, 273, 275, 274, 275, 273, 275, 274, 273, 274, 275, 274, 267, 268, 269, 268, 269, 268, 267, 269, 276, 277, 278, 279, 280, 281, 282, 283, 282, 281, 283, 282, 281, 283, 282, 284, 285, 286, 284, 286, 285, 284, 285, 284, 286, 284, 287, 288, 289, 288, 287, 289, 287, 288, 289, 287, 290, 291, 292, 290, 291, 292, 290, 291, 292, 290, 291};
static const int16 kAnim28FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim29FrameIndices[] = {293, 294, 295, 296, 297, 298, 299, 300, 299, 298, 299, 300, 299, 298, 299, 300, 299, 298, 299, 300, 299, 298, 299, 300, 299, 298, 299, 300, 299, 298, 299, 301, 302, 303, 301, 303, 302, 301, 303, 302, 301, 302, 301, 303, 302, 303, 301, 302, 303, 302, 301, 303, 302, 303, 302, 301, 303, 302, 304, 305, 306, 307, 306, 305, 304, 305, 306, 307, 306, 305, 304, 305, 306, 307, 306, 305, 304};
static const int16 kAnim29FrameTicks[] = {84, 6, 6, 6, 24, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
static const int kAnim30FrameIndices[] = {308, 309, 310, 311, 312, 313, 314, 308, 309, 315, 316, 313, 312, 311, 314, 308, 312, 311, 317, 318, 319, 317, 319, 318, 319, 317, 318, 317, 319, 313, 309, 314, 315, 316, 309, 312, 313, 311, 314, 313, 315, 314, 312, 320, 321, 322, 320, 321, 322, 321, 320, 322, 321, 320, 323, 324, 325, 324, 325, 323, 325, 324, 323, 325, 324, 308, 312, 313, 312, 308, 313, 308, 312, 313, 312, 308, 313, 326, 327, 328, 326, 327, 328, 326, 327, 326, 328, 327, 329, 330, 331, 330, 329, 331, 329, 330, 331, 330, 329};
static const int16 kAnim30FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim31FrameIndices[] = {332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345, 346, 347, 348, 349, 350, 351, 352, 353, 352, 354, 352, 353, 352, 354, 352, 353, 352, 355, 356, 357, 358};
static const int16 kAnim31FrameTicks[] = {24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 14, 12, 12, 12, 18, 30, 36, 50, 36, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim32FrameIndices[] = {359, 360, 361, 362, 363, 364, 365, 361, 366, 361, 364, 367, 368, 359, 361, 365, 366, 360, 364, 367, 362, 359, 360, 360, 369, 370, 371, 369, 370, 371, 369, 370, 369, 371, 370, 369, 371, 372, 373, 374, 373, 372, 374, 373, 374, 372, 374, 373, 374, 372, 373, 372, 373, 374, 373, 375, 376, 375, 377, 376, 375, 377, 375, 376, 375, 377, 375, 376, 375, 377, 378, 379, 378, 380, 378, 379, 380, 379, 378, 380, 379, 380, 378, 379, 378, 381, 382, 383, 382, 381, 383, 381, 382, 381, 383, 382, 381, 383, 382};
static const int16 kAnim32FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim33FrameIndices[] = {384, 385, 386, 387, 385, 386, 384, 387, 386, 385, 388, 389, 390, 391, 392, 393, 394, 395, 396, 397, 398, 396, 395, 397, 398, 399, 400, 401, 400, 399, 400, 401, 401, 400, 399, 402, 403, 404, 402, 404, 403, 402, 403, 404, 405, 405, 406, 407, 408, 407, 405, 407, 408, 407, 409, 410, 411, 412, 410, 411, 413, 414, 415, 413, 415, 414, 415, 414, 413, 416, 416, 417, 418, 419, 420, 420, 421, 422, 423, 424, 425, 426, 427, 428, 429, 430, 428, 429, 427, 426, 429, 427, 428};
static const int16 kAnim33FrameTicks[] = {8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 62, 62, 66, 62, 66, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
static const int kAnim34FrameIndices[] = {431, 432, 433, 434, 435, 436, 437, 438, 439, 440, 441, 442, 443, 443, 435, 436, 437, 438, 439, 440, 441, 442, 443, 443, 444, 445, 446, 447, 435, 436, 437, 438, 439, 440, 441, 442, 443, 443, 448, 449, 450, 451, 452, 453, 454, 455, 456, 457, 458, 459, 460, 461, 462, 463, 464, 465, 466, 467, 468, 461, 462, 463, 464, 465, 466, 467, 468, 461, 462, 463, 464};
static const int16 kAnim34FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int kAnim35FrameIndices[] = {469, 470, 471, 472, 473, 474, 475, 476, 477, 478, 479, 480, 481, 482, 483, 484, 485, 486, 487, 488, 489, 490, 491, 492, 493, 494, 495, 496, 497, 498, 499, 500, 491, 492, 493, 494, 495, 498, 496, 497, 498, 499, 500, 491, 490, 489, 488, 487, 486, 485, 484, 483, 482, 481, 473, 472, 471, 470, 469};
static const int16 kAnim35FrameTicks[] = {9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 20};
static const int kAnim36FrameIndices[] = {501};
static const int16 kAnim36FrameTicks[] = {6};
static const int kAnim37FrameIndices[] = {502};
static const int16 kAnim37FrameTicks[] = {6};
static const int kAnim38FrameIndices[] = {503};
static const int16 kAnim38FrameTicks[] = {6};
static const int kAnim39FrameIndices[] = {504};
static const int16 kAnim39FrameTicks[] = {6};
static const int kAnim40FrameIndices[] = {505};
static const int16 kAnim40FrameTicks[] = {6};
static const int kAnim41FrameIndices[] = {506};
static const int16 kAnim41FrameTicks[] = {6};
static const int kAnim42FrameIndices[] = {507};
static const int16 kAnim42FrameTicks[] = {6};
static const int kAnim43FrameIndices[] = {508};
static const int16 kAnim43FrameTicks[] = {6};
static const int kAnim44FrameIndices[] = {509};
static const int16 kAnim44FrameTicks[] = {6};
static const int kAnim45FrameIndices[] = {510};
static const int16 kAnim45FrameTicks[] = {6};
static const int kAnim46FrameIndices[] = {511};
static const int16 kAnim46FrameTicks[] = {6};
static const int kAnim47FrameIndices[] = {512};
static const int16 kAnim47FrameTicks[] = {6};
static const int kAnim48FrameIndices[] = {513};
static const int16 kAnim48FrameTicks[] = {6};
static const int kAnim49FrameIndices[] = {514};
static const int16 kAnim49FrameTicks[] = {6};
static const int kAnim50FrameIndices[] = {515, 516, 517, 518, 519, 520, 521, 522, 520, 523, 524};
static const int16 kAnim50FrameTicks[] = {24, 8, 18, 10, 10, 18, 8, 8, 8, 16, 20};
static const int kAnim51FrameIndices[] = {525};
static const int16 kAnim51FrameTicks[] = {1};
static const int kAnim52FrameIndices[] = {526};
static const int16 kAnim52FrameTicks[] = {1};
static const int kAnim53FrameIndices[] = {526, 527, 528, 529, 530};
static const int16 kAnim53FrameTicks[] = {8, 8, 8, 8, 8};
static const int kAnim54FrameIndices[] = {530, 529, 528, 527, 526};
static const int16 kAnim54FrameTicks[] = {8, 8, 8, 8, 8};

static const ObjAnimation kAnimations[] = {
	{1, kAnim0FrameIndices, kAnim0FrameTicks, nullptr},
	{9, kAnim1FrameIndices, kAnim1FrameTicks, nullptr},
	{11, kAnim2FrameIndices, kAnim2FrameTicks, nullptr},
	{1, kAnim3FrameIndices, kAnim3FrameTicks, nullptr},
	{1, kAnim4FrameIndices, kAnim4FrameTicks, nullptr},
	{1, kAnim5FrameIndices, kAnim5FrameTicks, nullptr},
	{1, kAnim6FrameIndices, kAnim6FrameTicks, nullptr},
	{2, kAnim7FrameIndices, kAnim7FrameTicks, nullptr},
	{6, kAnim8FrameIndices, kAnim8FrameTicks, nullptr},
	{6, kAnim9FrameIndices, kAnim9FrameTicks, nullptr},
	{1, kAnim10FrameIndices, kAnim10FrameTicks, nullptr},
	{11, kAnim11FrameIndices, kAnim11FrameTicks, nullptr},
	{2, kAnim12FrameIndices, kAnim12FrameTicks, nullptr},
	{14, kAnim13FrameIndices, kAnim13FrameTicks, nullptr},
	{20, kAnim14FrameIndices, kAnim14FrameTicks, nullptr},
	{8, kAnim15FrameIndices, kAnim15FrameTicks, nullptr},
	{12, kAnim16FrameIndices, kAnim16FrameTicks, nullptr},
	{94, kAnim17FrameIndices, kAnim17FrameTicks, nullptr},
	{99, kAnim18FrameIndices, kAnim18FrameTicks, nullptr},
	{49, kAnim19FrameIndices, kAnim19FrameTicks, nullptr},
	{76, kAnim20FrameIndices, kAnim20FrameTicks, nullptr},
	{99, kAnim21FrameIndices, kAnim21FrameTicks, nullptr},
	{52, kAnim22FrameIndices, kAnim22FrameTicks, nullptr},
	{58, kAnim23FrameIndices, kAnim23FrameTicks, nullptr},
	{81, kAnim24FrameIndices, kAnim24FrameTicks, nullptr},
	{59, kAnim25FrameIndices, kAnim25FrameTicks, nullptr},
	{66, kAnim26FrameIndices, kAnim26FrameTicks, nullptr},
	{53, kAnim27FrameIndices, kAnim27FrameTicks, nullptr},
	{99, kAnim28FrameIndices, kAnim28FrameTicks, nullptr},
	{77, kAnim29FrameIndices, kAnim29FrameTicks, nullptr},
	{99, kAnim30FrameIndices, kAnim30FrameTicks, nullptr},
	{35, kAnim31FrameIndices, kAnim31FrameTicks, nullptr},
	{99, kAnim32FrameIndices, kAnim32FrameTicks, nullptr},
	{93, kAnim33FrameIndices, kAnim33FrameTicks, nullptr},
	{71, kAnim34FrameIndices, kAnim34FrameTicks, nullptr},
	{59, kAnim35FrameIndices, kAnim35FrameTicks, nullptr},
	{1, kAnim36FrameIndices, kAnim36FrameTicks, nullptr},
	{1, kAnim37FrameIndices, kAnim37FrameTicks, nullptr},
	{1, kAnim38FrameIndices, kAnim38FrameTicks, nullptr},
	{1, kAnim39FrameIndices, kAnim39FrameTicks, nullptr},
	{1, kAnim40FrameIndices, kAnim40FrameTicks, nullptr},
	{1, kAnim41FrameIndices, kAnim41FrameTicks, nullptr},
	{1, kAnim42FrameIndices, kAnim42FrameTicks, nullptr},
	{1, kAnim43FrameIndices, kAnim43FrameTicks, nullptr},
	{1, kAnim44FrameIndices, kAnim44FrameTicks, nullptr},
	{1, kAnim45FrameIndices, kAnim45FrameTicks, nullptr},
	{1, kAnim46FrameIndices, kAnim46FrameTicks, nullptr},
	{1, kAnim47FrameIndices, kAnim47FrameTicks, nullptr},
	{1, kAnim48FrameIndices, kAnim48FrameTicks, nullptr},
	{1, kAnim49FrameIndices, kAnim49FrameTicks, nullptr},
	{11, kAnim50FrameIndices, kAnim50FrameTicks, nullptr},
	{1, kAnim51FrameIndices, kAnim51FrameTicks, nullptr},
	{1, kAnim52FrameIndices, kAnim52FrameTicks, nullptr},
	{5, kAnim53FrameIndices, kAnim53FrameTicks, nullptr},
	{5, kAnim54FrameIndices, kAnim54FrameTicks, nullptr}
};

const ObjAnimation *MinigameBbTv::getAnimation(int animIndex) {
	return &kAnimations[animIndex];
}

} // End of namespace Bbvs
