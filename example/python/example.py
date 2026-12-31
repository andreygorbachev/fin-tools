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

"""Is today a business day in London (GBLO)? (the same example as in calendar-tools, there with the calendar Europe/London)"""

import datetime
import zoneinfo

import fin_tools


def today_in(time_zone: str) -> datetime.date:
    # today is the date in the calendar's time zone (its name is a time zone name);
    # Windows has no time zone database of its own, so there Python needs the tzdata package (pip install tzdata), otherwise the date in UTC is used
    try:
        return datetime.datetime.now(zoneinfo.ZoneInfo(time_zone)).date()
    except zoneinfo.ZoneInfoNotFoundError:
        print(f"(no time zone database for {time_zone}, so today is the date in UTC)")
        return datetime.datetime.now(datetime.timezone.utc).date()


if __name__ == "__main__":
    today = today_in("Europe/London") # GBLO is not a time zone name, so London's
    print(f"Is today ({today}) a business day in London (GBLO)? {fin_tools.is_business_day(today, 'GBLO')}")
