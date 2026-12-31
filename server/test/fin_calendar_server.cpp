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

#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <optional>
#include <thread>

using namespace std;
using namespace std::chrono;



// the requests are answered with each calendar as it is known on this day
static const auto _now = sys_days{ 2026y / December / 31d } + 12h;


TEST(is_business_day_request, business_day)
{
	const auto r = is_business_day_request("GBLO", "2026-12-31", _now);

	EXPECT_EQ(200, r.status);
	EXPECT_EQ(R"({"calendar":"GBLO","date":"2026-12-31","is_business_day":true})", r.body);
}

TEST(is_business_day_request, not_a_business_day)
{
	EXPECT_EQ(R"({"calendar":"GBLO","date":"2026-12-25","is_business_day":false})", is_business_day_request("GBLO", "2026-12-25", _now).body); // Christmas Day
	EXPECT_EQ(R"({"calendar":"GBLO","date":"2026-12-26","is_business_day":false})", is_business_day_request("GBLO", "2026-12-26", _now).body); // Saturday
	EXPECT_EQ(R"({"calendar":"EUTA","date":"2026-05-01","is_business_day":false})", is_business_day_request("EUTA", "2026-05-01", _now).body); // TARGET is closed on 1 May
}

TEST(is_business_day_request, as_known_today)
{
	// the bank holiday for the State Funeral of Queen Elizabeth II (19 September 2022), announced on 10 September 2022
	EXPECT_EQ(R"({"calendar":"GBLO","date":"2022-09-19","is_business_day":false})", is_business_day_request("GBLO", "2022-09-19", _now).body);
	EXPECT_EQ(R"({"calendar":"GBLO","date":"2022-09-19","is_business_day":true})", is_business_day_request("GBLO", "2022-09-19", sys_days{ 2022y / September / 9d }).body);
}

TEST(is_business_day_request, errors)
{
	const auto check = [](const server_response& r, const string& message) {
		EXPECT_EQ(400, r.status);
		EXPECT_EQ(R"({"error":")" + message + R"("})", r.body);
	};

	check(is_business_day_request(nullopt, "2026-12-31", _now), "missing parameter: calendar");
	check(is_business_day_request("GBLO", nullopt, _now), "missing parameter: date");
	check(is_business_day_request("GBLO", "2026-02-30", _now), "date: not a date (yyyy-mm-dd): 2026-02-30");
	check(is_business_day_request("GBLO", "31/12/2026", _now), "date: not a date (yyyy-mm-dd): 31/12/2026");
	check(is_business_day_request("Europe/Nowhere", "2026-12-31", _now), "unknown calendar: Europe/Nowhere");
	check(is_business_day_request("Europe/London", "2026-12-31", _now), "unknown calendar: Europe/London"); // a calendar by law, not a financial one
	check(is_business_day_request("GBLO", "1900-01-02", _now), "1900-01-02 is not between 1997-01-01 and 2112-12-31");
	check(is_business_day_request("GBLO", "2026-12-31", sys_days{ 1900y / January / 1d }), "no version of the calendar GBLO as of 1900-01-01");
}

TEST(is_business_day_request, json)
{
	// what comes from the request is escaped in the answer
	EXPECT_EQ(R"({"error":"unknown calendar: a\"b\\c"})", is_business_day_request("a\"b\\c", "2026-12-31", _now).body);
}


TEST(count_business_days_request, count)
{
	const auto r = count_business_days_request("GBLO", "2026-12-01", "2026-12-31", _now);

	EXPECT_EQ(200, r.status);
	EXPECT_EQ(R"({"calendar":"GBLO","from":"2026-12-01","until":"2026-12-31","count":21})", r.body);
}

TEST(count_business_days_request, errors)
{
	const auto check = [](const server_response& r, const string& message) {
		EXPECT_EQ(400, r.status);
		EXPECT_EQ(R"({"error":")" + message + R"("})", r.body);
	};

	check(count_business_days_request("GBLO", nullopt, "2026-12-31", _now), "missing parameter: from");
	check(count_business_days_request("GBLO", "2026-12-01", nullopt, _now), "missing parameter: until");
	check(count_business_days_request("GBLO", "2026-12-31", "2026-12-01", _now), "2026-12-31 is after 2026-12-01");
	check(count_business_days_request("GBLO", "2026-12-01", "2026-13-01", _now), "until: not a date (yyyy-mm-dd): 2026-13-01");
}


TEST(fin_calendar_server, http)
{
	// the server itself, on a free port of this machine, asked by cpp-httplib's own client
	auto server = httplib::Server{};
	add_routes(server);

	const auto port = server.bind_to_any_port("127.0.0.1");
	ASSERT_GT(port, 0);

	auto thread = std::thread{ [&server]() { server.listen_after_bind(); } };
	server.wait_until_ready();

	auto client = httplib::Client{ "127.0.0.1", port };

	const auto r1 = client.Get("/is-business-day?calendar=GBLO&date=2026-12-25");
	ASSERT_TRUE(r1);
	EXPECT_EQ(200, r1->status);
	EXPECT_EQ("application/json", r1->get_header_value("Content-Type"));
	EXPECT_EQ(R"({"calendar":"GBLO","date":"2026-12-25","is_business_day":false})", r1->body);

	const auto r2 = client.Get("/count-business-days?calendar=US%2FSOFR&from=2026-12-01&until=2026-12-31"); // a / in a parameter may come encoded
	ASSERT_TRUE(r2);
	EXPECT_EQ(R"({"calendar":"US/SOFR","from":"2026-12-01","until":"2026-12-31","count":22})", r2->body);

	const auto r3 = client.Get("/is-business-day?calendar=Europe/Nowhere&date=2026-12-25");
	ASSERT_TRUE(r3);
	EXPECT_EQ(400, r3->status);
	EXPECT_EQ(R"({"error":"unknown calendar: Europe/Nowhere"})", r3->body);

	const auto r4 = client.Get("/nothing-here");
	ASSERT_TRUE(r4);
	EXPECT_EQ(404, r4->status);

	server.stop();
	thread.join();
}
