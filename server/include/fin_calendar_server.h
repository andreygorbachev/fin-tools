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

// fin-calendar-server: is a day a business day in a calendar, and how many business days are there in a period, over HTTP
// (each financial calendar of fin-calendar, e.g. GBLO, as it is known today; the day itself is always given, there is no default)
//
//   GET /is-business-day?calendar=GBLO&date=2026-12-31
//   200 {"calendar":"GBLO","date":"2026-12-31","is_business_day":true}
//
//   GET /count-business-days?calendar=GBLO&from=2026-12-01&until=2026-12-31
//   200 {"calendar":"GBLO","from":"2026-12-01","until":"2026-12-31","count":21}
//
//   an error (a missing parameter, a date which is not yyyy-mm-dd, an unknown calendar, a day outside the calendar, ...):
//   400 {"error":"unknown calendar: Europe/London"} (a calendar by law, which is not here)

#include <parse.h>

#include <calendar.h>
#include <period.h>
#include <fin_calendar/static_data.h>

#include <httplib.h>

#include <chrono>
#include <string>
#include <string_view>
#include <optional>
#include <format>
#include <exception>
#include <cstddef>



// a response, apart from how it is sent (so the requests can be tested without a network)
struct server_response
{
	int status;
	std::string body; // JSON
};


// the JSON of the answers is written by hand, as they are a few small fixed objects;
// ToDo: a JSON library (e.g. nlohmann/json, header-only and the most used) once the server reads JSON (e.g. a POST with a list of dates),
// as reading it correctly by hand would not be worth it

// a string as a JSON string (with its quotes)
inline auto _json(const std::string_view s) -> std::string
{
	auto result = std::string{ "\"" };
	for (const auto c : s)
	{
		switch (c)
		{
		case '"': result += "\\\""; break;
		case '\\': result += "\\\\"; break;
		case '\n': result += "\\n"; break;
		case '\r': result += "\\r"; break;
		case '\t': result += "\\t"; break;
		default:
			if (static_cast<unsigned char>(c) < 0x20)
				result += std::format("\\u{:04x}", static_cast<unsigned>(static_cast<unsigned char>(c)));
			else
				result += c;
		}
	}
	return result + "\"";
}

inline auto _error(const std::string_view message) -> server_response
{
	return server_response{ 400, "{\"error\":" + _json(message) + "}" };
}


// a parameter which must be given
inline auto _required(const std::optional<std::string>& value, const std::string_view name) -> const std::string&
{
	if (!value)
		throw std::invalid_argument{ std::format("missing parameter: {}", name) };
	return *value;
}

inline auto _date(const std::optional<std::string>& value, const std::string_view name) -> std::chrono::year_month_day
{
	const auto& text = _required(value, name);
	try
	{
		return ToYearMonthDay(text.c_str());
	}
	catch (const std::exception&)
	{
		throw std::invalid_argument{ std::format("{}: not a date (yyyy-mm-dd): {}", name, text) };
	}
}

// the calendar as it is known today (in UTC)
inline auto _calendar(const std::string& name, const std::chrono::system_clock::time_point now) -> const gregorian::calendar*
{
	const auto today = std::chrono::year_month_day{ std::chrono::floor<std::chrono::days>(now) };
	return fin_calendar::static_data::locate_calendar(name, today);
}


// GET /is-business-day?calendar=...&date=...
inline auto is_business_day_request(
	const std::optional<std::string>& calendar,
	const std::optional<std::string>& date,
	const std::chrono::system_clock::time_point now
) -> server_response
{
	try
	{
		const auto& name = _required(calendar, "calendar");
		const auto day = _date(date, "date");
		const auto result = _calendar(name, now)->is_business_day(day);

		return server_response{ 200, std::format("{{\"calendar\":{},\"date\":\"{}\",\"is_business_day\":{}}}", _json(name), day, result) };
	}
	catch (const std::exception& e)
	{
		return _error(e.what());
	}
}

// GET /count-business-days?calendar=...&from=...&until=... (both days included)
inline auto count_business_days_request(
	const std::optional<std::string>& calendar,
	const std::optional<std::string>& from,
	const std::optional<std::string>& until,
	const std::chrono::system_clock::time_point now
) -> server_response
{
	try
	{
		const auto& name = _required(calendar, "calendar");
		const auto f = _date(from, "from");
		const auto u = _date(until, "until");
		const auto result = _calendar(name, now)->count_business_days(gregorian::util::days_period{ f, u });

		return server_response{ 200, std::format("{{\"calendar\":{},\"from\":\"{}\",\"until\":\"{}\",\"count\":{}}}", _json(name), f, u, result) };
	}
	catch (const std::exception& e)
	{
		return _error(e.what());
	}
}


// the routes of the server (also used by the test which runs it)
inline void add_routes(httplib::Server& server)
{
	const auto param = [](const httplib::Request& request, const char* name) -> std::optional<std::string> {
		if (!request.has_param(name))
			return std::nullopt;
		return request.get_param_value(name);
	};

	const auto send = [](httplib::Response& response, const server_response& r) {
		response.status = r.status;
		response.set_content(r.body, "application/json");
	};

	server.Get("/is-business-day", [param, send](const httplib::Request& request, httplib::Response& response) {
		send(response, is_business_day_request(param(request, "calendar"), param(request, "date"), std::chrono::system_clock::now()));
	});

	server.Get("/count-business-days", [param, send](const httplib::Request& request, httplib::Response& response) {
		send(response, count_business_days_request(param(request, "calendar"), param(request, "from"), param(request, "until"), std::chrono::system_clock::now()));
	});
}
