// The MIT License (MIT)
//
// Copyright (c) 2026 Andrey Gorbachev
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma once

// the C API of the fin-tools_c-api library (used by the Excel add-in, through its Declare statements, by the Python bindings, through ctypes, and by the unit tests)

// CMake defines fin_tools_c_api_EXPORTS when it builds the fin-tools_c-api library itself (the default DEFINE_SYMBOL of a shared library),
// so the functions are exported when the library is built and imported when it is used
#if defined(_WIN32)
	#if defined(fin_tools_c_api_EXPORTS)
		#define FIN_TOOLS_API __declspec(dllexport)
	#else
		#define FIN_TOOLS_API __declspec(dllimport)
	#endif
#else
	#define FIN_TOOLS_API __attribute__((visibility("default")))
#endif



// dates are passed as text in the ISO 8601 format yyyy-mm-dd (e.g. "2023-05-01")

extern "C" FIN_TOOLS_API int SetAsOfDate(const char* date) noexcept;

extern "C" FIN_TOOLS_API int IsBusinessDay(
	const char* date,
	const char* calendar,
	int* result
) noexcept;

extern "C" FIN_TOOLS_API int CountBusinessDays(
	const char* from,
	const char* until,
	const char* calendar,
	int* result
) noexcept;


// the message of the last call which failed on this thread (each thread keeps its own, as errno does), copied into buffer
// (at most size - 1 characters and a terminating '\0', so a longer message is cut short); an empty string if no call failed yet;
// returns Failure if there is no buffer to copy into (buffer is null or size is not positive)
extern "C" FIN_TOOLS_API int GetLastErrorMessage(
	char* buffer,
	int size
) noexcept;
