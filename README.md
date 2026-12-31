# fin-tools

Tools for using the financial calendars of [fin-calendar](https://github.com/andreygorbachev/fin-calendar) outside C++: an Excel add-in, Python bindings and an HTTP server.

The calendars are named as in fin-calendar: by their FpML business center codes (e.g. `GBLO` for London, `EUTA` for TARGET, `USGS` for the US government securities market) or, for a calendar which has no FpML code, by a name of our own (e.g. `US/SOFR`). Each calendar is used as it was known on a given date (the as-of date), as fin-calendar keeps every version of it.

The calendars of places by law (e.g. `Europe/London`) are not here: they are in [calendar-tools](https://github.com/andreygorbachev/calendar-tools), which is the same kind of project for [calendar](https://github.com/andreygorbachev/calendar). fin-tools is for financial users, and will also have more of fin-calendar later (e.g. business day conventions and day counts).

## Excel

`excel/fin-calendar.xlam` is an add-in with worksheet functions on the C API (the `fin-tools_c-api` DLL). To try it with its example (example/excel/example.xlsx, is today a business day in London), run `run-example-Debug.cmd` (or `-Release.cmd`) from the `example\excel` folder of the build: it puts the DLL from the build on the PATH of a new Excel only, and opens fin-calendar.xlam and example.xlsx in it.

## Python

`python/fin_tools.py` calls the same C API through ctypes, so it needs nothing but Python itself and the library, which it looks for in its own folder: the build puts both in the `python` folder of the build. For example, is today a business day in London:

```python
import datetime, zoneinfo
import fin_tools

today = datetime.datetime.now(zoneinfo.ZoneInfo("Europe/London")).date()
print(fin_tools.is_business_day(today, "GBLO"))
```

(example/python/example.py does the same: run `python example.py` in the `example/python` folder of the build. On Windows, `zoneinfo` needs the tzdata package: `pip install tzdata`.)

The functions are `is_business_day(day, calendar)`, `count_business_days(from_, until, calendar)` (both days included) and `set_as_of_date(day)`, which sets the date the calendars are known on for all the calls that follow (today in UTC until it is set). The days are `datetime.date`s; an error (e.g. an unknown calendar, or a day outside the calendar) raises `fin_tools.CalendarError` (a `ValueError`) with the reason, e.g. `unknown calendar: Europe/London`.

## HTTP server

`fin-calendar-server` answers the same questions over HTTP, with each calendar as it is known today (the days are always given; there is no default):

```
fin-calendar-server --port 8080
curl "http://127.0.0.1:8080/is-business-day?calendar=GBLO&date=2026-12-31"
{"calendar":"GBLO","date":"2026-12-31","is_business_day":true}
curl "http://127.0.0.1:8080/count-business-days?calendar=US%2FSOFR&from=2026-12-01&until=2026-12-31"
{"calendar":"US/SOFR","from":"2026-12-01","until":"2026-12-31","count":22}
```

An error (e.g. a missing parameter, a date which is not yyyy-mm-dd, an unknown calendar, or a day outside the calendar) is `400` with the reason, e.g. `{"error":"unknown calendar: Europe/London"}`. The server listens on `127.0.0.1` unless `--host` says otherwise (e.g. `--host 0.0.0.0` for every address of the machine), and on port 8080 unless `--port` does. It is built on [cpp-httplib](https://github.com/yhirose/cpp-httplib) (HTTP only, no HTTPS).

The example (example/server) is a client in C++: it works out today in London itself (the server always needs the day) and asks a running fin-calendar-server whether it is a business day in GBLO, e.g. `fin-tools_example_server 127.0.0.1 8080`.

## Building

CMake (3.28 or later) and a C++23 compiler with `<flat_set>`; fin-calendar, calendar, cpp-httplib and GoogleTest are fetched by CMake. CI builds and tests on Windows, Ubuntu and macOS.
