import runpy
import unittest
from unittest.mock import patch

import serial
import test_echo


class EchoTest(unittest.TestCase):
    @patch("test_echo.time.sleep")
    @patch("test_echo.serial.Serial")
    def test_sends_expected_message(self, serial_port, sleep):
        connection = serial_port.return_value.__enter__.return_value
        connection.read.return_value = b"This is an echo test"

        self.assertTrue(test_echo.test_echo())

        serial_port.assert_called_once_with("/dev/ttyUSB0", 115200, timeout=1)
        connection.write.assert_called_once_with(b"This is an echo test")
        connection.read.assert_called_once_with(len(b"This is an echo test"))

    @patch("test_echo.time.sleep")
    @patch("test_echo.serial.Serial")
    def test_mismatch_fails(self, serial_port, sleep):
        serial_port.return_value.__enter__.return_value.read.return_value = b"partial"

        self.assertFalse(test_echo.test_echo())

    @patch("test_echo.serial.Serial", side_effect=serial.SerialException("port unavailable"))
    def test_serial_error_fails(self, serial_port):
        self.assertFalse(test_echo.test_echo())

    @patch("serial.Serial", side_effect=serial.SerialException("port unavailable"))
    def test_command_returns_failure(self, serial_port):
        with self.assertRaises(SystemExit) as result:
            runpy.run_path(test_echo.__file__, run_name="__main__")

        self.assertEqual(result.exception.code, 1)

    @patch.dict("os.environ", {"UART_ECHO_PORT": "/dev/ttyUSB1"})
    @patch("serial.Serial", side_effect=serial.SerialException("port unavailable"))
    def test_command_uses_configured_port(self, serial_port):
        with self.assertRaises(SystemExit):
            runpy.run_path(test_echo.__file__, run_name="__main__")

        serial_port.assert_called_once_with("/dev/ttyUSB1", 115200, timeout=1)

    @patch("time.sleep")
    @patch("serial.Serial")
    def test_command_exit_status_matches_response(self, serial_port, sleep):
        connection = serial_port.return_value.__enter__.return_value
        for response, expected_status in [(b"This is an echo test", 0), (b"partial", 1)]:
            with self.subTest(response=response):
                connection.read.return_value = response
                with self.assertRaises(SystemExit) as result:
                    runpy.run_path(test_echo.__file__, run_name="__main__")
                self.assertEqual(result.exception.code, expected_status)


if __name__ == "__main__":
    unittest.main()
