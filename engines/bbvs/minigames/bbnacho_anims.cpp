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

#include "bbvs/minigames/bbnacho.h"

namespace Bbvs {

static const int kAnim0FrameIndices[] = {14, 15};
static const int16 kAnim0FrameTicks[] = {6, 6};
static const BBRect kAnim0FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim0HitFrameRects[] = {{-9, -9, 17, 15}, {-11, -10, 19, 16}};
static const int kAnim1FrameIndices[] = {16, 17, 18, 19, 20, 21};
static const int16 kAnim1FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim1FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim1HitFrameRects[] = {{-22, -91, 45, 93}, {-21, -92, 43, 95}, {-21, -92, 43, 95}, {-21, -92, 43, 95}, {-21, -92, 43, 95}, {-21, -92, 43, 95}};
static const int kAnim2FrameIndices[] = {22, 23, 24, 25, 26, 27};
static const int16 kAnim2FrameTicks[] = {6, 6, 6, 6, 6, 6};
static const BBRect kAnim2FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim2HitFrameRects[] = {{-21, -85, 38, 86}, {-21, -85, 38, 86}, {-21, -85, 38, 86}, {-21, -85, 38, 86}, {-21, -85, 38, 86}, {-21, -85, 38, 86}};
static const int kAnim3FrameIndices[] = {28};
static const int16 kAnim3FrameTicks[] = {5};
static const BBRect kAnim3FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim3HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim4FrameIndices[] = {29};
static const int16 kAnim4FrameTicks[] = {1};
static const BBRect kAnim4FrameRects[] = {{-21, -16, 44, 33}};
static const BBRect kAnim4HitFrameRects[] = {{-13, -22, 28, 45}};
static const int kAnim5FrameIndices[] = {30};
static const int16 kAnim5FrameTicks[] = {10};
static const BBRect kAnim5FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim5HitFrameRects[] = {{-8, -24, 17, 24}};
static const int kAnim6FrameIndices[] = {31};
static const int16 kAnim6FrameTicks[] = {10};
static const BBRect kAnim6FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim6HitFrameRects[] = {{-15, -24, 31, 25}};
static const int kAnim7FrameIndices[] = {32};
static const int16 kAnim7FrameTicks[] = {10};
static const BBRect kAnim7FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim7HitFrameRects[] = {{-34, -27, 46, 27}};
static const int kAnim8FrameIndices[] = {33};
static const int16 kAnim8FrameTicks[] = {10};
static const BBRect kAnim8FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim8HitFrameRects[] = {{-34, -56, 49, 56}};
static const int kAnim9FrameIndices[] = {34};
static const int16 kAnim9FrameTicks[] = {10};
static const BBRect kAnim9FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim9HitFrameRects[] = {{-28, -23, 43, 23}};
static const int kAnim10FrameIndices[] = {35};
static const int16 kAnim10FrameTicks[] = {10};
static const BBRect kAnim10FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim10HitFrameRects[] = {{-30, -26, 46, 25}};
static const int kAnim11FrameIndices[] = {36};
static const int16 kAnim11FrameTicks[] = {10};
static const BBRect kAnim11FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim11HitFrameRects[] = {{-9, -39, 17, 39}};
static const int kAnim12FrameIndices[] = {37};
static const int16 kAnim12FrameTicks[] = {10};
static const BBRect kAnim12FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim12HitFrameRects[] = {{-4, -41, 9, 40}};
static const int kAnim13FrameIndices[] = {38};
static const int16 kAnim13FrameTicks[] = {10};
static const BBRect kAnim13FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim13HitFrameRects[] = {{-3, -12, 7, 14}};
static const int kAnim14FrameIndices[] = {39};
static const int16 kAnim14FrameTicks[] = {10};
static const BBRect kAnim14FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim14HitFrameRects[] = {{-6, -21, 13, 16}};
static const int kAnim15FrameIndices[] = {40};
static const int16 kAnim15FrameTicks[] = {10};
static const BBRect kAnim15FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim15HitFrameRects[] = {{-4, -7, 7, 8}};
static const int kAnim16FrameIndices[] = {41};
static const int16 kAnim16FrameTicks[] = {10};
static const BBRect kAnim16FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim16HitFrameRects[] = {{-5, -5, 9, 6}};
static const int kAnim17FrameIndices[] = {42};
static const int16 kAnim17FrameTicks[] = {10};
static const BBRect kAnim17FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim17HitFrameRects[] = {{-5, -7, 12, 6}};
static const int kAnim18FrameIndices[] = {43};
static const int16 kAnim18FrameTicks[] = {10};
static const BBRect kAnim18FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim18HitFrameRects[] = {{-4, -7, 9, 6}};
static const int kAnim19FrameIndices[] = {44};
static const int16 kAnim19FrameTicks[] = {10};
static const BBRect kAnim19FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim19HitFrameRects[] = {{-6, -7, 12, 6}};
static const int kAnim20FrameIndices[] = {45};
static const int16 kAnim20FrameTicks[] = {10};
static const BBRect kAnim20FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim20HitFrameRects[] = {{-4, -7, 10, 6}};
static const int kAnim21FrameIndices[] = {46};
static const int16 kAnim21FrameTicks[] = {10};
static const BBRect kAnim21FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim21HitFrameRects[] = {{-3, -10, 6, 10}};
static const int kAnim22FrameIndices[] = {47};
static const int16 kAnim22FrameTicks[] = {10};
static const BBRect kAnim22FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim22HitFrameRects[] = {{-1, -12, 6, 12}};
static const int kAnim23FrameIndices[] = {48};
static const int16 kAnim23FrameTicks[] = {10};
static const BBRect kAnim23FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim23HitFrameRects[] = {{-3, -4, 5, 5}};
static const int kAnim24FrameIndices[] = {49};
static const int16 kAnim24FrameTicks[] = {10};
static const BBRect kAnim24FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim24HitFrameRects[] = {{-5, -12, 11, 12}};
static const int kAnim25FrameIndices[] = {50};
static const int16 kAnim25FrameTicks[] = {10};
static const BBRect kAnim25FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim25HitFrameRects[] = {{-3, -14, 11, 15}};
static const int kAnim26FrameIndices[] = {51};
static const int16 kAnim26FrameTicks[] = {10};
static const BBRect kAnim26FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim26HitFrameRects[] = {{-16, -74, 39, 74}};
static const int kAnim27FrameIndices[] = {52};
static const int16 kAnim27FrameTicks[] = {10};
static const BBRect kAnim27FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim27HitFrameRects[] = {{-23, -35, 37, 16}};
static const int kAnim28FrameIndices[] = {53};
static const int16 kAnim28FrameTicks[] = {10};
static const BBRect kAnim28FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim28HitFrameRects[] = {{-10, -28, 21, 19}};
static const int kAnim29FrameIndices[] = {54};
static const int16 kAnim29FrameTicks[] = {10};
static const BBRect kAnim29FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim29HitFrameRects[] = {{-21, -33, 42, 34}};
static const int kAnim30FrameIndices[] = {55};
static const int16 kAnim30FrameTicks[] = {10};
static const BBRect kAnim30FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim30HitFrameRects[] = {{-6, -7, 12, 7}};
static const int kAnim31FrameIndices[] = {56};
static const int16 kAnim31FrameTicks[] = {10};
static const BBRect kAnim31FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim31HitFrameRects[] = {{-8, -8, 16, 8}};
static const int kAnim32FrameIndices[] = {57};
static const int16 kAnim32FrameTicks[] = {10};
static const BBRect kAnim32FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim32HitFrameRects[] = {{-3, -14, 8, 15}};
static const int kAnim33FrameIndices[] = {58};
static const int16 kAnim33FrameTicks[] = {10};
static const BBRect kAnim33FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim33HitFrameRects[] = {{-11, -5, 23, 6}};
static const int kAnim34FrameIndices[] = {59};
static const int16 kAnim34FrameTicks[] = {10};
static const BBRect kAnim34FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim34HitFrameRects[] = {{-4, -14, 10, 10}};
static const int kAnim35FrameIndices[] = {60};
static const int16 kAnim35FrameTicks[] = {10};
static const BBRect kAnim35FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim35HitFrameRects[] = {{-10, -32, 22, 31}};
static const int kAnim36FrameIndices[] = {61};
static const int16 kAnim36FrameTicks[] = {10};
static const BBRect kAnim36FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim36HitFrameRects[] = {{-14, -14, 28, 14}};
static const int kAnim37FrameIndices[] = {62};
static const int16 kAnim37FrameTicks[] = {10};
static const BBRect kAnim37FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim37HitFrameRects[] = {{-10, -24, 14, 24}};
static const int kAnim38FrameIndices[] = {63};
static const int16 kAnim38FrameTicks[] = {10};
static const BBRect kAnim38FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim38HitFrameRects[] = {{-9, -9, 19, 8}};
static const int kAnim39FrameIndices[] = {64};
static const int16 kAnim39FrameTicks[] = {10};
static const BBRect kAnim39FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim39HitFrameRects[] = {{-11, -14, 22, 13}};
static const int kAnim40FrameIndices[] = {65, 66};
static const int16 kAnim40FrameTicks[] = {8, 8};
static const BBRect kAnim40FrameRects[] = {{0, 0, 0, 0}, {-9, -14, 17, 15}};
static const BBRect kAnim40HitFrameRects[] = {{-10, -16, 20, 16}, {0, 0, 0, 0}};
static const int kAnim41FrameIndices[] = {67};
static const int16 kAnim41FrameTicks[] = {10};
static const BBRect kAnim41FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim41HitFrameRects[] = {{-3, -17, 8, 16}};
static const int kAnim42FrameIndices[] = {68};
static const int16 kAnim42FrameTicks[] = {10};
static const BBRect kAnim42FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim42HitFrameRects[] = {{-4, -14, 10, 11}};
static const int kAnim43FrameIndices[] = {69};
static const int16 kAnim43FrameTicks[] = {10};
static const BBRect kAnim43FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim43HitFrameRects[] = {{-6, -14, 11, 11}};
static const int kAnim44FrameIndices[] = {70};
static const int16 kAnim44FrameTicks[] = {10};
static const BBRect kAnim44FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim44HitFrameRects[] = {{-4, -15, 10, 13}};
static const int kAnim45FrameIndices[] = {71};
static const int16 kAnim45FrameTicks[] = {10};
static const BBRect kAnim45FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim45HitFrameRects[] = {{-8, -13, 13, 11}};
static const int kAnim46FrameIndices[] = {72};
static const int16 kAnim46FrameTicks[] = {10};
static const BBRect kAnim46FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim46HitFrameRects[] = {{-5, -13, 13, 11}};
static const int kAnim47FrameIndices[] = {73};
static const int16 kAnim47FrameTicks[] = {10};
static const BBRect kAnim47FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim47HitFrameRects[] = {{-4, -13, 15, 11}};
static const int kAnim48FrameIndices[] = {74};
static const int16 kAnim48FrameTicks[] = {10};
static const BBRect kAnim48FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim48HitFrameRects[] = {{-11, -14, 15, 12}};
static const int kAnim49FrameIndices[] = {75};
static const int16 kAnim49FrameTicks[] = {10};
static const BBRect kAnim49FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim49HitFrameRects[] = {{-12, -24, 15, 21}};
static const int kAnim50FrameIndices[] = {76};
static const int16 kAnim50FrameTicks[] = {10};
static const BBRect kAnim50FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim50HitFrameRects[] = {{-2, -24, 14, 21}};
static const int kAnim51FrameIndices[] = {77};
static const int16 kAnim51FrameTicks[] = {10};
static const BBRect kAnim51FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim51HitFrameRects[] = {{-8, -22, 13, 19}};
static const int kAnim52FrameIndices[] = {78};
static const int16 kAnim52FrameTicks[] = {10};
static const BBRect kAnim52FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim52HitFrameRects[] = {{-4, -25, 14, 22}};
static const int kAnim53FrameIndices[] = {67, 79, 80, 81, 82, 83};
static const int16 kAnim53FrameTicks[] = {10, 10, 10, 10, 10, 10};
static const BBRect kAnim53FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim53HitFrameRects[] = {{-3, -16, 8, 15}, {-4, -14, 12, 12}, {-6, -13, 12, 11}, {-3, -14, 13, 12}, {-5, -11, 14, 9}, {-4, -15, 13, 14}};
static const int kAnim54FrameIndices[] = {84, 85, 86, 87, 88, 67};
static const int16 kAnim54FrameTicks[] = {10, 10, 10, 10, 10, 10};
static const BBRect kAnim54FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim54HitFrameRects[] = {{-5, -16, 13, 14}, {-5, -16, 14, 13}, {-7, -15, 17, 12}, {-6, -13, 13, 11}, {-5, -15, 12, 13}, {-4, -16, 10, 15}};
static const int kAnim55FrameIndices[] = {89};
static const int16 kAnim55FrameTicks[] = {10};
static const BBRect kAnim55FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim55HitFrameRects[] = {{-10, -31, 20, 28}};
static const int kAnim56FrameIndices[] = {90};
static const int16 kAnim56FrameTicks[] = {10};
static const BBRect kAnim56FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim56HitFrameRects[] = {{-9, -34, 21, 30}};
static const int kAnim57FrameIndices[] = {91};
static const int16 kAnim57FrameTicks[] = {10};
static const BBRect kAnim57FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim57HitFrameRects[] = {{-8, -32, 24, 26}};
static const int kAnim58FrameIndices[] = {92};
static const int16 kAnim58FrameTicks[] = {10};
static const BBRect kAnim58FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim58HitFrameRects[] = {{-12, -21, 20, 17}};
static const int kAnim59FrameIndices[] = {93};
static const int16 kAnim59FrameTicks[] = {10};
static const BBRect kAnim59FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim59HitFrameRects[] = {{-8, -18, 17, 15}};
static const int kAnim60FrameIndices[] = {94};
static const int16 kAnim60FrameTicks[] = {10};
static const BBRect kAnim60FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim60HitFrameRects[] = {{-10, -24, 19, 21}};
static const int kAnim61FrameIndices[] = {95};
static const int16 kAnim61FrameTicks[] = {10};
static const BBRect kAnim61FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim61HitFrameRects[] = {{-10, -20, 20, 17}};
static const int kAnim62FrameIndices[] = {96};
static const int16 kAnim62FrameTicks[] = {10};
static const BBRect kAnim62FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim62HitFrameRects[] = {{-6, -30, 12, 27}};
static const int kAnim63FrameIndices[] = {97};
static const int16 kAnim63FrameTicks[] = {10};
static const BBRect kAnim63FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim63HitFrameRects[] = {{-12, -19, 18, 14}};
static const int kAnim64FrameIndices[] = {98};
static const int16 kAnim64FrameTicks[] = {10};
static const BBRect kAnim64FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim64HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim65FrameIndices[] = {99};
static const int16 kAnim65FrameTicks[] = {10};
static const BBRect kAnim65FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim65HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim66FrameIndices[] = {100};
static const int16 kAnim66FrameTicks[] = {10};
static const BBRect kAnim66FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim66HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim67FrameIndices[] = {101};
static const int16 kAnim67FrameTicks[] = {10};
static const BBRect kAnim67FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim67HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim68FrameIndices[] = {102};
static const int16 kAnim68FrameTicks[] = {10};
static const BBRect kAnim68FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim68HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim69FrameIndices[] = {103};
static const int16 kAnim69FrameTicks[] = {10};
static const BBRect kAnim69FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim69HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim70FrameIndices[] = {104};
static const int16 kAnim70FrameTicks[] = {10};
static const BBRect kAnim70FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim70HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim71FrameIndices[] = {105};
static const int16 kAnim71FrameTicks[] = {10};
static const BBRect kAnim71FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim71HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim72FrameIndices[] = {106, 107, 106};
static const int16 kAnim72FrameTicks[] = {6, 12, 6};
static const BBRect kAnim72FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim72HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim73FrameIndices[] = {108, 109, 110, 111, 112, 113, 114, 115, 116, 117};
static const int16 kAnim73FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim73FrameRects[] = {{-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}};
static const BBRect kAnim73HitFrameRects[] = {{-6, -48, 19, 79}, {-6, -49, 19, 80}, {-6, -49, 19, 80}, {-6, -48, 19, 79}, {-6, -48, 19, 79}, {-6, -48, 19, 79}, {-6, -49, 19, 80}, {-6, -49, 19, 80}, {-6, -48, 19, 79}, {-6, -48, 19, 79}};
static const int kAnim74FrameIndices[] = {118, 119, 120, 121, 122, 123, 124, 125, 126, 127};
static const int16 kAnim74FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim74FrameRects[] = {{-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}, {-9, 28, 19, 3}};
static const BBRect kAnim74HitFrameRects[] = {{-12, -48, 19, 79}, {-12, -49, 19, 80}, {-12, -49, 19, 80}, {-12, -48, 19, 79}, {-12, -48, 19, 79}, {-12, -48, 19, 79}, {-12, -49, 19, 80}, {-12, -49, 19, 80}, {-12, -48, 19, 79}, {-12, -48, 19, 79}};
static const int kAnim75FrameIndices[] = {106, 128, 129, 128, 106};
static const int16 kAnim75FrameTicks[] = {4, 5, 6, 5, 4};
static const BBRect kAnim75FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim75HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim76FrameIndices[] = {130, 131, 132, 133, 134, 135, 136, 137};
static const int16 kAnim76FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim76FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim76HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim77FrameIndices[] = {138, 139, 140, 141, 142, 143, 144, 145};
static const int16 kAnim77FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim77FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim77HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim78FrameIndices[] = {130};
static const int16 kAnim78FrameTicks[] = {30};
static const BBRect kAnim78FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim78HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim79FrameIndices[] = {146};
static const int16 kAnim79FrameTicks[] = {10};
static const BBRect kAnim79FrameRects[] = {{-24, -44, 32, 38}};
static const BBRect kAnim79HitFrameRects[] = {{-14, -46, 25, 19}};
static const int kAnim80FrameIndices[] = {147};
static const int16 kAnim80FrameTicks[] = {10};
static const BBRect kAnim80FrameRects[] = {{-9, -41, 31, 34}};
static const BBRect kAnim80HitFrameRects[] = {{-10, -46, 23, 22}};
static const int kAnim81FrameIndices[] = {148};
static const int16 kAnim81FrameTicks[] = {10};
static const BBRect kAnim81FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim81HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim82FrameIndices[] = {149};
static const int16 kAnim82FrameTicks[] = {10};
static const BBRect kAnim82FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim82HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim83FrameIndices[] = {150, 151};
static const int16 kAnim83FrameTicks[] = {3, 3};
static const BBRect kAnim83FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim83HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim84FrameIndices[] = {152, 153};
static const int16 kAnim84FrameTicks[] = {3, 3};
static const BBRect kAnim84FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim84HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim85FrameIndices[] = {154};
static const int16 kAnim85FrameTicks[] = {10};
static const BBRect kAnim85FrameRects[] = {{-5, -14, 36, 14}};
static const BBRect kAnim85HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim86FrameIndices[] = {155};
static const int16 kAnim86FrameTicks[] = {10};
static const BBRect kAnim86FrameRects[] = {{-31, -13, 40, 13}};
static const BBRect kAnim86HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim87FrameIndices[] = {156, 157};
static const int16 kAnim87FrameTicks[] = {3, 3};
static const BBRect kAnim87FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim87HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim88FrameIndices[] = {158, 159};
static const int16 kAnim88FrameTicks[] = {3, 3};
static const BBRect kAnim88FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim88HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim89FrameIndices[] = {160};
static const int16 kAnim89FrameTicks[] = {40};
static const BBRect kAnim89FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim89HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim90FrameIndices[] = {161};
static const int16 kAnim90FrameTicks[] = {40};
static const BBRect kAnim90FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim90HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim91FrameIndices[] = {162, 163, 164, 163};
static const int16 kAnim91FrameTicks[] = {5, 5, 40, 5};
static const BBRect kAnim91FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim91HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim92FrameIndices[] = {165, 166, 167, 166};
static const int16 kAnim92FrameTicks[] = {5, 5, 40, 5};
static const BBRect kAnim92FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim92HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim93FrameIndices[] = {168, 169, 170, 171, 172};
static const int16 kAnim93FrameTicks[] = {5, 5, 5, 60, 5};
static const BBRect kAnim93FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim93HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim94FrameIndices[] = {173, 174, 175, 176, 177};
static const int16 kAnim94FrameTicks[] = {5, 5, 5, 60, 5};
static const BBRect kAnim94FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim94HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim95FrameIndices[] = {178, 179, 180, 181, 157};
static const int16 kAnim95FrameTicks[] = {5, 5, 60, 5, 5};
static const BBRect kAnim95FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim95HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim96FrameIndices[] = {182, 183, 184, 185, 159};
static const int16 kAnim96FrameTicks[] = {5, 5, 60, 5, 5};
static const BBRect kAnim96FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim96HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim97FrameIndices[] = {148, 186, 187, 188, 187, 188, 187, 189};
static const int16 kAnim97FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim97FrameRects[] = {{-22, -44, 29, 33}, {-22, -44, 29, 33}, {-22, -44, 29, 33}, {-22, -44, 29, 33}, {-22, -44, 29, 33}, {-22, -44, 29, 33}, {-22, -44, 29, 33}, {-22, -44, 29, 33}};
static const BBRect kAnim97HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim98FrameIndices[] = {149, 190, 191, 192, 191, 192, 191, 193};
static const int16 kAnim98FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim98FrameRects[] = {{-4, -45, 29, 36}, {-4, -45, 29, 36}, {-4, -45, 29, 36}, {-4, -45, 29, 36}, {-4, -45, 29, 36}, {-4, -45, 29, 36}, {-4, -45, 29, 36}, {-4, -45, 29, 36}};
static const BBRect kAnim98HitFrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int kAnim99FrameIndices[] = {194, 195, 196, 197, 198, 199};
static const int16 kAnim99FrameTicks[] = {10, 10, 10, 10, 10, 10};
static const BBRect kAnim99FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim99HitFrameRects[] = {{-14, -44, 26, 33}, {-8, -44, 20, 33}, {-8, -44, 20, 33}, {-8, -44, 20, 33}, {-8, -44, 20, 33}, {0, 0, 0, 0}};
static const int kAnim100FrameIndices[] = {200, 201, 202, 203, 204, 205};
static const int16 kAnim100FrameTicks[] = {10, 10, 10, 10, 10, 10};
static const BBRect kAnim100FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim100HitFrameRects[] = {{-10, -44, 29, 36}, {-12, -50, 18, 41}, {-12, -50, 18, 41}, {-12, -50, 18, 41}, {-10, -46, 20, 39}, {-11, -45, 26, 39}};
static const int kAnim101FrameIndices[] = {206};
static const int16 kAnim101FrameTicks[] = {10};
static const BBRect kAnim101FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim101HitFrameRects[] = {{-26, -35, 43, 22}};
static const int kAnim102FrameIndices[] = {207};
static const int16 kAnim102FrameTicks[] = {10};
static const BBRect kAnim102FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim102HitFrameRects[] = {{-15, -36, 43, 22}};
static const int kAnim103FrameIndices[] = {208};
static const int16 kAnim103FrameTicks[] = {10};
static const BBRect kAnim103FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim103HitFrameRects[] = {{-12, -37, 22, 27}};
static const int kAnim104FrameIndices[] = {209};
static const int16 kAnim104FrameTicks[] = {10};
static const BBRect kAnim104FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim104HitFrameRects[] = {{-6, -34, 21, 23}};
static const int kAnim105FrameIndices[] = {210, 211, 212, 211, 212, 211, 213, 214, 215, 216, 217, 216, 217, 218, 217, 218, 217, 216, 215, 219};
static const int16 kAnim105FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim105FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim105HitFrameRects[] = {{-11, -35, 23, 26}, {-11, -35, 23, 26}, {-11, -35, 23, 26}, {-11, -35, 23, 26}, {-11, -35, 23, 26}, {-11, -35, 23, 26}, {-11, -35, 23, 26}, {-11, -35, 23, 26}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-8, -35, 26, 32}, {-10, -35, 28, 32}};
static const int kAnim106FrameIndices[] = {220, 221, 222, 221, 222, 221, 223, 224, 225, 226, 227, 226, 227, 228, 227, 226, 225, 229};
static const int16 kAnim106FrameTicks[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const BBRect kAnim106FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim106HitFrameRects[] = {{-11, -34, 25, 24}, {-11, -34, 25, 24}, {-11, -34, 25, 24}, {-11, -34, 25, 24}, {-11, -34, 25, 24}, {-11, -34, 25, 24}, {-11, -34, 25, 24}, {-11, -34, 25, 24}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-13, -35, 20, 30}, {-14, -35, 28, 29}};
static const int kAnim107FrameIndices[] = {199, 198, 197, 196, 195, 194};
static const int16 kAnim107FrameTicks[] = {10, 10, 10, 10, 10, 10};
static const BBRect kAnim107FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim107HitFrameRects[] = {{0, 0, 0, 0}, {-8, -44, 20, 33}, {-8, -44, 20, 33}, {-8, -44, 20, 33}, {-8, -44, 20, 33}, {-14, -44, 26, 33}};
static const int kAnim108FrameIndices[] = {205, 204, 203, 202, 201, 200};
static const int16 kAnim108FrameTicks[] = {10, 10, 10, 10, 10, 10};
static const BBRect kAnim108FrameRects[] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const BBRect kAnim108HitFrameRects[] = {{-11, -45, 26, 39}, {-10, -46, 20, 39}, {-12, -50, 18, 41}, {-12, -50, 18, 41}, {-12, -50, 18, 41}, {-10, -44, 29, 36}};
static const int kAnim109FrameIndices[] = {230};
static const int16 kAnim109FrameTicks[] = {60};
static const BBRect kAnim109FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim109HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim110FrameIndices[] = {231};
static const int16 kAnim110FrameTicks[] = {60};
static const BBRect kAnim110FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim110HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim111FrameIndices[] = {232};
static const int16 kAnim111FrameTicks[] = {60};
static const BBRect kAnim111FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim111HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim112FrameIndices[] = {233};
static const int16 kAnim112FrameTicks[] = {60};
static const BBRect kAnim112FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim112HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim113FrameIndices[] = {234};
static const int16 kAnim113FrameTicks[] = {60};
static const BBRect kAnim113FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim113HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim114FrameIndices[] = {235};
static const int16 kAnim114FrameTicks[] = {60};
static const BBRect kAnim114FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim114HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim115FrameIndices[] = {236};
static const int16 kAnim115FrameTicks[] = {60};
static const BBRect kAnim115FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim115HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim116FrameIndices[] = {237};
static const int16 kAnim116FrameTicks[] = {60};
static const BBRect kAnim116FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim116HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim117FrameIndices[] = {238};
static const int16 kAnim117FrameTicks[] = {60};
static const BBRect kAnim117FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim117HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim118FrameIndices[] = {239};
static const int16 kAnim118FrameTicks[] = {60};
static const BBRect kAnim118FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim118HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim119FrameIndices[] = {240};
static const int16 kAnim119FrameTicks[] = {60};
static const BBRect kAnim119FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim119HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim120FrameIndices[] = {241};
static const int16 kAnim120FrameTicks[] = {60};
static const BBRect kAnim120FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim120HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim121FrameIndices[] = {242};
static const int16 kAnim121FrameTicks[] = {60};
static const BBRect kAnim121FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim121HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim122FrameIndices[] = {243};
static const int16 kAnim122FrameTicks[] = {60};
static const BBRect kAnim122FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim122HitFrameRects[] = {{0, 0, 0, 0}};
static const int kAnim123FrameIndices[] = {244};
static const int16 kAnim123FrameTicks[] = {60};
static const BBRect kAnim123FrameRects[] = {{0, 0, 0, 0}};
static const BBRect kAnim123HitFrameRects[] = {{0, 0, 0, 0}};

static const ObjAnimation kAnimations[] = {
	{2, kAnim0FrameIndices, kAnim0FrameTicks, kAnim0FrameRects},
	{6, kAnim1FrameIndices, kAnim1FrameTicks, kAnim1FrameRects},
	{6, kAnim2FrameIndices, kAnim2FrameTicks, kAnim2FrameRects},
	{1, kAnim3FrameIndices, kAnim3FrameTicks, kAnim3FrameRects},
	{1, kAnim4FrameIndices, kAnim4FrameTicks, kAnim4FrameRects},
	{1, kAnim5FrameIndices, kAnim5FrameTicks, kAnim5FrameRects},
	{1, kAnim6FrameIndices, kAnim6FrameTicks, kAnim6FrameRects},
	{1, kAnim7FrameIndices, kAnim7FrameTicks, kAnim7FrameRects},
	{1, kAnim8FrameIndices, kAnim8FrameTicks, kAnim8FrameRects},
	{1, kAnim9FrameIndices, kAnim9FrameTicks, kAnim9FrameRects},
	{1, kAnim10FrameIndices, kAnim10FrameTicks, kAnim10FrameRects},
	{1, kAnim11FrameIndices, kAnim11FrameTicks, kAnim11FrameRects},
	{1, kAnim12FrameIndices, kAnim12FrameTicks, kAnim12FrameRects},
	{1, kAnim13FrameIndices, kAnim13FrameTicks, kAnim13FrameRects},
	{1, kAnim14FrameIndices, kAnim14FrameTicks, kAnim14FrameRects},
	{1, kAnim15FrameIndices, kAnim15FrameTicks, kAnim15FrameRects},
	{1, kAnim16FrameIndices, kAnim16FrameTicks, kAnim16FrameRects},
	{1, kAnim17FrameIndices, kAnim17FrameTicks, kAnim17FrameRects},
	{1, kAnim18FrameIndices, kAnim18FrameTicks, kAnim18FrameRects},
	{1, kAnim19FrameIndices, kAnim19FrameTicks, kAnim19FrameRects},
	{1, kAnim20FrameIndices, kAnim20FrameTicks, kAnim20FrameRects},
	{1, kAnim21FrameIndices, kAnim21FrameTicks, kAnim21FrameRects},
	{1, kAnim22FrameIndices, kAnim22FrameTicks, kAnim22FrameRects},
	{1, kAnim23FrameIndices, kAnim23FrameTicks, kAnim23FrameRects},
	{1, kAnim24FrameIndices, kAnim24FrameTicks, kAnim24FrameRects},
	{1, kAnim25FrameIndices, kAnim25FrameTicks, kAnim25FrameRects},
	{1, kAnim26FrameIndices, kAnim26FrameTicks, kAnim26FrameRects},
	{1, kAnim27FrameIndices, kAnim27FrameTicks, kAnim27FrameRects},
	{1, kAnim28FrameIndices, kAnim28FrameTicks, kAnim28FrameRects},
	{1, kAnim29FrameIndices, kAnim29FrameTicks, kAnim29FrameRects},
	{1, kAnim30FrameIndices, kAnim30FrameTicks, kAnim30FrameRects},
	{1, kAnim31FrameIndices, kAnim31FrameTicks, kAnim31FrameRects},
	{1, kAnim32FrameIndices, kAnim32FrameTicks, kAnim32FrameRects},
	{1, kAnim33FrameIndices, kAnim33FrameTicks, kAnim33FrameRects},
	{1, kAnim34FrameIndices, kAnim34FrameTicks, kAnim34FrameRects},
	{1, kAnim35FrameIndices, kAnim35FrameTicks, kAnim35FrameRects},
	{1, kAnim36FrameIndices, kAnim36FrameTicks, kAnim36FrameRects},
	{1, kAnim37FrameIndices, kAnim37FrameTicks, kAnim37FrameRects},
	{1, kAnim38FrameIndices, kAnim38FrameTicks, kAnim38FrameRects},
	{1, kAnim39FrameIndices, kAnim39FrameTicks, kAnim39FrameRects},
	{2, kAnim40FrameIndices, kAnim40FrameTicks, kAnim40FrameRects},
	{1, kAnim41FrameIndices, kAnim41FrameTicks, kAnim41FrameRects},
	{1, kAnim42FrameIndices, kAnim42FrameTicks, kAnim42FrameRects},
	{1, kAnim43FrameIndices, kAnim43FrameTicks, kAnim43FrameRects},
	{1, kAnim44FrameIndices, kAnim44FrameTicks, kAnim44FrameRects},
	{1, kAnim45FrameIndices, kAnim45FrameTicks, kAnim45FrameRects},
	{1, kAnim46FrameIndices, kAnim46FrameTicks, kAnim46FrameRects},
	{1, kAnim47FrameIndices, kAnim47FrameTicks, kAnim47FrameRects},
	{1, kAnim48FrameIndices, kAnim48FrameTicks, kAnim48FrameRects},
	{1, kAnim49FrameIndices, kAnim49FrameTicks, kAnim49FrameRects},
	{1, kAnim50FrameIndices, kAnim50FrameTicks, kAnim50FrameRects},
	{1, kAnim51FrameIndices, kAnim51FrameTicks, kAnim51FrameRects},
	{1, kAnim52FrameIndices, kAnim52FrameTicks, kAnim52FrameRects},
	{6, kAnim53FrameIndices, kAnim53FrameTicks, kAnim53FrameRects},
	{6, kAnim54FrameIndices, kAnim54FrameTicks, kAnim54FrameRects},
	{1, kAnim55FrameIndices, kAnim55FrameTicks, kAnim55FrameRects},
	{1, kAnim56FrameIndices, kAnim56FrameTicks, kAnim56FrameRects},
	{1, kAnim57FrameIndices, kAnim57FrameTicks, kAnim57FrameRects},
	{1, kAnim58FrameIndices, kAnim58FrameTicks, kAnim58FrameRects},
	{1, kAnim59FrameIndices, kAnim59FrameTicks, kAnim59FrameRects},
	{1, kAnim60FrameIndices, kAnim60FrameTicks, kAnim60FrameRects},
	{1, kAnim61FrameIndices, kAnim61FrameTicks, kAnim61FrameRects},
	{1, kAnim62FrameIndices, kAnim62FrameTicks, kAnim62FrameRects},
	{1, kAnim63FrameIndices, kAnim63FrameTicks, kAnim63FrameRects},
	{1, kAnim64FrameIndices, kAnim64FrameTicks, kAnim64FrameRects},
	{1, kAnim65FrameIndices, kAnim65FrameTicks, kAnim65FrameRects},
	{1, kAnim66FrameIndices, kAnim66FrameTicks, kAnim66FrameRects},
	{1, kAnim67FrameIndices, kAnim67FrameTicks, kAnim67FrameRects},
	{1, kAnim68FrameIndices, kAnim68FrameTicks, kAnim68FrameRects},
	{1, kAnim69FrameIndices, kAnim69FrameTicks, kAnim69FrameRects},
	{1, kAnim70FrameIndices, kAnim70FrameTicks, kAnim70FrameRects},
	{1, kAnim71FrameIndices, kAnim71FrameTicks, kAnim71FrameRects},
	{3, kAnim72FrameIndices, kAnim72FrameTicks, kAnim72FrameRects},
	{10, kAnim73FrameIndices, kAnim73FrameTicks, kAnim73FrameRects},
	{10, kAnim74FrameIndices, kAnim74FrameTicks, kAnim74FrameRects},
	{5, kAnim75FrameIndices, kAnim75FrameTicks, kAnim75FrameRects},
	{8, kAnim76FrameIndices, kAnim76FrameTicks, kAnim76FrameRects},
	{8, kAnim77FrameIndices, kAnim77FrameTicks, kAnim77FrameRects},
	{1, kAnim78FrameIndices, kAnim78FrameTicks, kAnim78FrameRects},
	{1, kAnim79FrameIndices, kAnim79FrameTicks, kAnim79FrameRects},
	{1, kAnim80FrameIndices, kAnim80FrameTicks, kAnim80FrameRects},
	{1, kAnim81FrameIndices, kAnim81FrameTicks, kAnim81FrameRects},
	{1, kAnim82FrameIndices, kAnim82FrameTicks, kAnim82FrameRects},
	{2, kAnim83FrameIndices, kAnim83FrameTicks, kAnim83FrameRects},
	{2, kAnim84FrameIndices, kAnim84FrameTicks, kAnim84FrameRects},
	{1, kAnim85FrameIndices, kAnim85FrameTicks, kAnim85FrameRects},
	{1, kAnim86FrameIndices, kAnim86FrameTicks, kAnim86FrameRects},
	{2, kAnim87FrameIndices, kAnim87FrameTicks, kAnim87FrameRects},
	{2, kAnim88FrameIndices, kAnim88FrameTicks, kAnim88FrameRects},
	{1, kAnim89FrameIndices, kAnim89FrameTicks, kAnim89FrameRects},
	{1, kAnim90FrameIndices, kAnim90FrameTicks, kAnim90FrameRects},
	{4, kAnim91FrameIndices, kAnim91FrameTicks, kAnim91FrameRects},
	{4, kAnim92FrameIndices, kAnim92FrameTicks, kAnim92FrameRects},
	{5, kAnim93FrameIndices, kAnim93FrameTicks, kAnim93FrameRects},
	{5, kAnim94FrameIndices, kAnim94FrameTicks, kAnim94FrameRects},
	{5, kAnim95FrameIndices, kAnim95FrameTicks, kAnim95FrameRects},
	{5, kAnim96FrameIndices, kAnim96FrameTicks, kAnim96FrameRects},
	{8, kAnim97FrameIndices, kAnim97FrameTicks, kAnim97FrameRects},
	{8, kAnim98FrameIndices, kAnim98FrameTicks, kAnim98FrameRects},
	{6, kAnim99FrameIndices, kAnim99FrameTicks, kAnim99FrameRects},
	{6, kAnim100FrameIndices, kAnim100FrameTicks, kAnim100FrameRects},
	{1, kAnim101FrameIndices, kAnim101FrameTicks, kAnim101FrameRects},
	{1, kAnim102FrameIndices, kAnim102FrameTicks, kAnim102FrameRects},
	{1, kAnim103FrameIndices, kAnim103FrameTicks, kAnim103FrameRects},
	{1, kAnim104FrameIndices, kAnim104FrameTicks, kAnim104FrameRects},
	{20, kAnim105FrameIndices, kAnim105FrameTicks, kAnim105FrameRects},
	{18, kAnim106FrameIndices, kAnim106FrameTicks, kAnim106FrameRects},
	{6, kAnim107FrameIndices, kAnim107FrameTicks, kAnim107FrameRects},
	{6, kAnim108FrameIndices, kAnim108FrameTicks, kAnim108FrameRects},
	{1, kAnim109FrameIndices, kAnim109FrameTicks, kAnim109FrameRects},
	{1, kAnim110FrameIndices, kAnim110FrameTicks, kAnim110FrameRects},
	{1, kAnim111FrameIndices, kAnim111FrameTicks, kAnim111FrameRects},
	{1, kAnim112FrameIndices, kAnim112FrameTicks, kAnim112FrameRects},
	{1, kAnim113FrameIndices, kAnim113FrameTicks, kAnim113FrameRects},
	{1, kAnim114FrameIndices, kAnim114FrameTicks, kAnim114FrameRects},
	{1, kAnim115FrameIndices, kAnim115FrameTicks, kAnim115FrameRects},
	{1, kAnim116FrameIndices, kAnim116FrameTicks, kAnim116FrameRects},
	{1, kAnim117FrameIndices, kAnim117FrameTicks, kAnim117FrameRects},
	{1, kAnim118FrameIndices, kAnim118FrameTicks, kAnim118FrameRects},
	{1, kAnim119FrameIndices, kAnim119FrameTicks, kAnim119FrameRects},
	{1, kAnim120FrameIndices, kAnim120FrameTicks, kAnim120FrameRects},
	{1, kAnim121FrameIndices, kAnim121FrameTicks, kAnim121FrameRects},
	{1, kAnim122FrameIndices, kAnim122FrameTicks, kAnim122FrameRects},
	{1, kAnim123FrameIndices, kAnim123FrameTicks, kAnim123FrameRects}
};

static const BBRect * const kHitFrameRects[] = {
	kAnim0HitFrameRects,
	kAnim1HitFrameRects,
	kAnim2HitFrameRects,
	kAnim3HitFrameRects,
	kAnim4HitFrameRects,
	kAnim5HitFrameRects,
	kAnim6HitFrameRects,
	kAnim7HitFrameRects,
	kAnim8HitFrameRects,
	kAnim9HitFrameRects,
	kAnim10HitFrameRects,
	kAnim11HitFrameRects,
	kAnim12HitFrameRects,
	kAnim13HitFrameRects,
	kAnim14HitFrameRects,
	kAnim15HitFrameRects,
	kAnim16HitFrameRects,
	kAnim17HitFrameRects,
	kAnim18HitFrameRects,
	kAnim19HitFrameRects,
	kAnim20HitFrameRects,
	kAnim21HitFrameRects,
	kAnim22HitFrameRects,
	kAnim23HitFrameRects,
	kAnim24HitFrameRects,
	kAnim25HitFrameRects,
	kAnim26HitFrameRects,
	kAnim27HitFrameRects,
	kAnim28HitFrameRects,
	kAnim29HitFrameRects,
	kAnim30HitFrameRects,
	kAnim31HitFrameRects,
	kAnim32HitFrameRects,
	kAnim33HitFrameRects,
	kAnim34HitFrameRects,
	kAnim35HitFrameRects,
	kAnim36HitFrameRects,
	kAnim37HitFrameRects,
	kAnim38HitFrameRects,
	kAnim39HitFrameRects,
	kAnim40HitFrameRects,
	kAnim41HitFrameRects,
	kAnim42HitFrameRects,
	kAnim43HitFrameRects,
	kAnim44HitFrameRects,
	kAnim45HitFrameRects,
	kAnim46HitFrameRects,
	kAnim47HitFrameRects,
	kAnim48HitFrameRects,
	kAnim49HitFrameRects,
	kAnim50HitFrameRects,
	kAnim51HitFrameRects,
	kAnim52HitFrameRects,
	kAnim53HitFrameRects,
	kAnim54HitFrameRects,
	kAnim55HitFrameRects,
	kAnim56HitFrameRects,
	kAnim57HitFrameRects,
	kAnim58HitFrameRects,
	kAnim59HitFrameRects,
	kAnim60HitFrameRects,
	kAnim61HitFrameRects,
	kAnim62HitFrameRects,
	kAnim63HitFrameRects,
	kAnim64HitFrameRects,
	kAnim65HitFrameRects,
	kAnim66HitFrameRects,
	kAnim67HitFrameRects,
	kAnim68HitFrameRects,
	kAnim69HitFrameRects,
	kAnim70HitFrameRects,
	kAnim71HitFrameRects,
	kAnim72HitFrameRects,
	kAnim73HitFrameRects,
	kAnim74HitFrameRects,
	kAnim75HitFrameRects,
	kAnim76HitFrameRects,
	kAnim77HitFrameRects,
	kAnim78HitFrameRects,
	kAnim79HitFrameRects,
	kAnim80HitFrameRects,
	kAnim81HitFrameRects,
	kAnim82HitFrameRects,
	kAnim83HitFrameRects,
	kAnim84HitFrameRects,
	kAnim85HitFrameRects,
	kAnim86HitFrameRects,
	kAnim87HitFrameRects,
	kAnim88HitFrameRects,
	kAnim89HitFrameRects,
	kAnim90HitFrameRects,
	kAnim91HitFrameRects,
	kAnim92HitFrameRects,
	kAnim93HitFrameRects,
	kAnim94HitFrameRects,
	kAnim95HitFrameRects,
	kAnim96HitFrameRects,
	kAnim97HitFrameRects,
	kAnim98HitFrameRects,
	kAnim99HitFrameRects,
	kAnim100HitFrameRects,
	kAnim101HitFrameRects,
	kAnim102HitFrameRects,
	kAnim103HitFrameRects,
	kAnim104HitFrameRects,
	kAnim105HitFrameRects,
	kAnim106HitFrameRects,
	kAnim107HitFrameRects,
	kAnim108HitFrameRects,
	kAnim109HitFrameRects,
	kAnim110HitFrameRects,
	kAnim111HitFrameRects,
	kAnim112HitFrameRects,
	kAnim113HitFrameRects,
	kAnim114HitFrameRects,
	kAnim115HitFrameRects,
	kAnim116HitFrameRects,
	kAnim117HitFrameRects,
	kAnim118HitFrameRects,
	kAnim119HitFrameRects,
	kAnim120HitFrameRects,
	kAnim121HitFrameRects,
	kAnim122HitFrameRects,
	kAnim123HitFrameRects
};

const ObjAnimation *MinigameBbNacho::getAnimation(int animIndex) {
	assert(animIndex >= 0 && animIndex < (int)ARRAYSIZE(kAnimations));
	return &kAnimations[animIndex];
}

const BBRect *MinigameBbNacho::getHitFrameRects(int animIndex) {
	return kHitFrameRects[animIndex];
}

} // End of namespace Bbvs
