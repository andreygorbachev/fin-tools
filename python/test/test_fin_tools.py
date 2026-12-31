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

import datetime
import unittest

import fin_tools


class fin_tools_test(unittest.TestCase):

    def tearDown(self):
        # the as-of date is one setting for all the calls, so back to its default after each test
        fin_tools.set_as_of_date(datetime.datetime.now(datetime.timezone.utc).date())

    def test_is_business_day(self):
        self.assertFalse(fin_tools.is_business_day(datetime.date(2023, 5, 1), "GBLO")) # Early May bank holiday
        self.assertTrue(fin_tools.is_business_day(datetime.date(2023, 5, 2), "GBLO"))
        self.assertFalse(fin_tools.is_business_day(datetime.date(2023, 5, 6), "GBLO")) # Saturday

        self.assertTrue(fin_tools.is_business_day(datetime.date(2026, 5, 1), "GBLO"))
        self.assertFalse(fin_tools.is_business_day(datetime.date(2026, 5, 1), "EUTA")) # TARGET is closed on 1 May

    def test_is_business_day_errors(self):
        with self.assertRaisesRegex(fin_tools.CalendarError, "^0001-05-01 is not between "):
            fin_tools.is_business_day(datetime.date(1, 5, 1), "GBLO") # outside the calendar
        with self.assertRaisesRegex(fin_tools.CalendarError, "^9999-05-01 is not between "):
            fin_tools.is_business_day(datetime.date(9999, 5, 1), "GBLO")
        with self.assertRaisesRegex(fin_tools.CalendarError, "^unknown calendar: Europe/Nowhere$"):
            fin_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/Nowhere")
        with self.assertRaisesRegex(fin_tools.CalendarError, "^unknown calendar: Europe/London$"):
            fin_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/London") # a calendar by law, not a financial one

    def test_calendar_error(self):
        # a ValueError, as every failure is from a wrong argument
        with self.assertRaises(ValueError):
            fin_tools.is_business_day(datetime.date(2023, 5, 2), "Europe/Nowhere")

    def test_calendar_error_threads(self):
        # each thread gets the message of its own call
        import threading
        messages = {}
        def fail(name):
            for _ in range(100):
                try:
                    fin_tools.is_business_day(datetime.date(2023, 5, 2), name)
                except fin_tools.CalendarError as e:
                    if str(e) != f"unknown calendar: {name}":
                        messages[name] = str(e)
        threads = [threading.Thread(target=fail, args=(f"Europe/Nowhere{i}",)) for i in range(8)]
        for t in threads:
            t.start()
        for t in threads:
            t.join()
        self.assertEqual({}, messages)

    def test_count_business_days(self):
        self.assertEqual(0, fin_tools.count_business_days(datetime.date(2023, 5, 1), datetime.date(2023, 5, 1), "GBLO"))
        self.assertEqual(1, fin_tools.count_business_days(datetime.date(2023, 5, 31), datetime.date(2023, 5, 31), "GBLO"))
        self.assertEqual(21, fin_tools.count_business_days(datetime.date(2023, 4, 28), datetime.date(2023, 5, 31), "GBLO"))

        with self.assertRaises(fin_tools.CalendarError):
            fin_tools.count_business_days(datetime.date(2023, 5, 31), datetime.date(2023, 4, 28), "GBLO") # until before from_

    def test_set_as_of_date(self):
        # the bank holiday for the State Funeral of Queen Elizabeth II (19 September 2022) was announced on 10 September 2022
        fin_tools.set_as_of_date(datetime.date(2022, 9, 9))
        self.assertTrue(fin_tools.is_business_day(datetime.date(2022, 9, 19), "GBLO"))

        fin_tools.set_as_of_date(datetime.date(2022, 9, 10))
        self.assertFalse(fin_tools.is_business_day(datetime.date(2022, 9, 19), "GBLO"))

    def test_set_as_of_date_before_the_calendar(self):
        fin_tools.set_as_of_date(datetime.date(1900, 1, 1))
        with self.assertRaisesRegex(fin_tools.CalendarError, "^no version of the calendar GBLO as of 1900-01-01$"):
            fin_tools.is_business_day(datetime.date(2023, 5, 2), "GBLO")

    def test_not_a_date(self):
        with self.assertRaises(TypeError):
            fin_tools.is_business_day("2023-05-02", "GBLO")
        with self.assertRaises(TypeError):
            fin_tools.is_business_day(datetime.datetime(2023, 5, 2, 12), "GBLO") # which day depends on the time zone
        with self.assertRaises(TypeError):
            fin_tools.set_as_of_date(None)


if __name__ == "__main__":
    unittest.main()
