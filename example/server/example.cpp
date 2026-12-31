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

// is today a business day in London (GBLO)? - asked of a fin-calendar-server which is running (e.g. fin-calendar-server --port 8080)
// (the same example as for the other tools; the server always needs the day, so "today" is worked out here, by the one who asks)
//
// usage: fin-tools_example_server [HOST [PORT]] (127.0.0.1 and 8080 if not given)

#include <httplib.h>

#include <chrono>
#include <format>
#include <iostream>
#include <string>



// today in London (in UTC where the standard library has no time zone database yet, e.g. libc++ on macOS)
static auto _today_in_london() -> std::chrono::year_month_day
{
	const auto now = std::chrono::system_clock::now();
#if defined(__cpp_lib_chrono) && __cpp_lib_chrono >= 201907L
	const auto local = std::chrono::zoned_time{ "Europe/London", now }.get_local_time();
	return std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(local) };
#else
	return std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(now) };
#endif
}


int main(int argc, char* argv[])
{
	const auto host = std::string{ argc > 1 ? argv[1] : "127.0.0.1" };
	const auto port = argc > 2 ? std::stoi(argv[2]) : 8080;

	const auto today = _today_in_london();

	auto client = httplib::Client{ host, port };
	const auto response = client.Get(std::format("/is-business-day?calendar=GBLO&date={}", today));
	if (!response)
	{
		std::cerr << "no answer from a fin-calendar-server on " << host << ':' << port << " (is it running?)\n";
		return 1;
	}
	if (response->status != 200)
	{
		std::cerr << response->status << ' ' << response->body << '\n';
		return 1;
	}

	// the answer is small and fixed, so it is read without a JSON library (see the ToDo in fin_calendar_server.h)
	const auto is_business_day = response->body.find("\"is_business_day\":true") != std::string::npos;

	std::cout << std::boolalpha << "Is today (" << today << ") a business day in London (GBLO)? " << is_business_day << '\n';

	return 0;
}
