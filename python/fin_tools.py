# The MIT License (MIT)
#
# Copyright (c) 2026 Andrey Gorbachev
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""The financial calendars of fin-calendar's static data (https://github.com/andreygorbachev/fin-calendar) from Python,
named by their FpML business center codes (e.g. GBLO for London) or, for a calendar which has none, by a name of our own (e.g. US/SOFR).

It calls the C API of fin-tools (the fin-tools_c-api library, as the Excel add-in does) through ctypes,
so it needs nothing but Python itself and the library, which it looks for in its own folder (where the build puts both).
(ctypes rather than a generator such as SWIG or a binding library such as nanobind or pybind11:
no dependency, nothing to compile for Python, and the same C API as the Excel add-in;
nanobind may come later, e.g. for a package to install with pip)

Each calendar is the one known on the as-of date (today in UTC, unless set_as_of_date gives another),
which is one setting for all the calls (as in the C API).

A call which fails raises CalendarError with the reason from the C API (e.g. "unknown calendar: Europe/Nowhere").
"""

import ctypes
import datetime
import pathlib
import sys
import threading


def _library_name() -> str:
    if sys.platform == "win32":
        return "fin-tools_c-api.dll"
    if sys.platform == "darwin":
        return "libfin-tools_c-api.dylib"
    return "libfin-tools_c-api.so"


_library = ctypes.CDLL(str(pathlib.Path(__file__).with_name(_library_name())))

# the functions return 0 on success and -1 on a failure (error_codes.h), with the result through the last parameter

_library.SetAsOfDate.argtypes = [ctypes.c_char_p]
_library.SetAsOfDate.restype = ctypes.c_int

_library.IsBusinessDay.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
_library.IsBusinessDay.restype = ctypes.c_int

_library.CountBusinessDays.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
_library.CountBusinessDays.restype = ctypes.c_int

_library.GetLastErrorMessage.argtypes = [ctypes.c_char_p, ctypes.c_int]
_library.GetLastErrorMessage.restype = ctypes.c_int

_SUCCESS = 0


class CalendarError(ValueError):
    """A call to the C API failed, e.g. an unknown calendar or a day outside the calendar; the message says which."""


# ctypes lets other Python threads run while a C function runs, so a call and the fetch of its message are made one step
# (the C API also keeps the message for each thread separately, so either is enough on its own)
_lock = threading.Lock()


def _call(function, *args) -> None:
    with _lock:
        if function(*args) == _SUCCESS:
            return
        buffer = ctypes.create_string_buffer(1024)
        _library.GetLastErrorMessage(buffer, len(buffer))
    raise CalendarError(buffer.value.decode("utf-8", errors="replace"))


def _to_text(day: datetime.date) -> bytes:
    # yyyy-mm-dd, as the C API takes it; a datetime is not taken, as which day it is depends on its time zone
    if not isinstance(day, datetime.date) or isinstance(day, datetime.datetime):
        raise TypeError(f"a datetime.date is needed, not {type(day).__name__}")
    return day.isoformat().encode("ascii")


def set_as_of_date(day: datetime.date) -> None:
    """Use each calendar as it was known on this day (e.g. without a bank holiday announced after it)."""
    _call(_library.SetAsOfDate, _to_text(day))


def is_business_day(day: datetime.date, calendar: str) -> bool:
    """Whether the day is a business day in the calendar (e.g. "GBLO", London)."""
    result = ctypes.c_int()
    _call(_library.IsBusinessDay, _to_text(day), calendar.encode("utf-8"), ctypes.byref(result))
    return bool(result.value)


def count_business_days(from_: datetime.date, until: datetime.date, calendar: str) -> int:
    """The number of business days in the calendar from from_ to until, both included."""
    result = ctypes.c_int()
    _call(_library.CountBusinessDays, _to_text(from_), _to_text(until), calendar.encode("utf-8"), ctypes.byref(result))
    return result.value
