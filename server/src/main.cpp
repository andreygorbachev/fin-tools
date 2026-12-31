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

#include "fin_calendar_server.h"

#include <httplib.h>

#include <iostream>
#include <string>
#include <string_view>
#include <charconv>
#include <chrono>
#include <exception>



static constexpr auto _usage = std::string_view{ "usage: fin-calendar-server [-h | --help] [--host HOST] [--port PORT]\n" };

static constexpr auto _help = std::string_view{
	"answers over HTTP whether a day is a business day in a financial calendar (e.g. GBLO), and how many business days there are in a period\n"
	"(each calendar as it is known today; the days are always given):\n"
	"\n"
	"  GET /is-business-day?calendar=GBLO&date=2026-12-31\n"
	"  GET /count-business-days?calendar=GBLO&from=2026-12-01&until=2026-12-31 (both days included)\n"
	"\n"
	"the answer is JSON, and an error is 400 with {\"error\": \"...\"}\n"
	"\n"
	"options:\n"
	"  --host HOST   the address to listen on (127.0.0.1 if not given, so only this machine; 0.0.0.0 for every address)\n"
	"  --port PORT   the port to listen on (8080 if not given)\n"
	"  -h, --help    this help\n"
};


int main(int argc, char* argv[])
{
	auto host = std::string{ "127.0.0.1" };
	auto port = 8080;

	for (auto i = 1; i < argc; ++i)
	{
		const auto arg = std::string_view{ argv[i] };

		if (arg == "-h" || arg == "--help")
		{
			std::cout << _usage << '\n' << _help;
			return 0;
		}
		else if (arg == "--host" && i + 1 < argc)
		{
			host = argv[++i];
		}
		else if (arg == "--port" && i + 1 < argc)
		{
			const auto value = std::string_view{ argv[++i] };
			const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), port);
			if (error != std::errc{} || end != value.data() + value.size() || port <= 0 || port > 65535)
			{
				std::cerr << "fin-calendar-server: not a port: " << value << '\n' << _usage;
				return 2;
			}
		}
		else
		{
			std::cerr << "fin-calendar-server: unknown option: " << arg << '\n' << _usage;
			return 2;
		}
	}

	// the calendars of static data are made on their first use, which takes a moment: done here, rather than on the first request
	// (a name which is not there, so that no calendar in particular is asked for: the lookup itself makes them all)
	try
	{
		static_cast<void>(fin_calendar::static_data::locate_calendar("", std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now()) }));
	}
	catch (const std::exception&)
	{
	}

	auto server = httplib::Server{};
	add_routes(server);

	std::cout << "fin-calendar-server: listening on http://" << host << ':' << port << std::endl;
	if (!server.listen(host, port))
	{
		std::cerr << "fin-calendar-server: can not listen on " << host << ':' << port << '\n';
		return 1;
	}

	return 0;
}
