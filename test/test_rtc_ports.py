import unittest
from types import SimpleNamespace
from unittest.mock import call, patch

import test_rtc


class SeleccionPuertoTest(unittest.TestCase):
    @patch("test_rtc.serial.tools.list_ports.comports")
    def test_selecciona_puerto_usb(self, comports):
        comports.return_value = [
            SimpleNamespace(device="/dev/ttyUSB0"),
            SimpleNamespace(device="/dev/ttyACM0"),
        ]
        with patch("builtins.input", return_value="2"), patch("builtins.print") as imprimir:
            self.assertEqual(test_rtc.seleccionar_puerto(), "/dev/ttyUSB0")
        imprimir.assert_any_call("1: /dev/ttyACM0")
        imprimir.assert_any_call("2: /dev/ttyUSB0")

    @patch("test_rtc.serial.tools.list_ports.comports")
    def test_repite_seleccion_invalida(self, comports):
        comports.return_value = [SimpleNamespace(device="COM5")]
        with patch("builtins.input", side_effect=["texto", "0", "2", "1"]), \
                patch("builtins.print") as imprimir:
            self.assertEqual(test_rtc.seleccionar_puerto(), "COM5")
        self.assertEqual(imprimir.call_args_list.count(call("Selección inválida.")), 3)

    @patch("test_rtc.serial.tools.list_ports.comports", return_value=[])
    def test_sin_puertos(self, comports):
        with self.assertRaisesRegex(RuntimeError, "No se encontraron puertos serie"):
            test_rtc.seleccionar_puerto()

    @patch("test_rtc.time.sleep")
    @patch("test_rtc.serial.Serial")
    @patch("test_rtc.seleccionar_puerto", return_value="/dev/ttyUSB0")
    def test_puerto_interactivo(self, seleccionar, serial, sleep):
        with patch.dict("os.environ", {"RTC_PORT": ""}):
            test_rtc.RTCTest.setUpClass()
        seleccionar.assert_called_once_with()
        serial.assert_called_once_with("/dev/ttyUSB0", 115200, timeout=1)
        test_rtc.RTCTest.tearDownClass()

    @patch("test_rtc.time.sleep")
    @patch("test_rtc.serial.Serial")
    @patch("test_rtc.seleccionar_puerto")
    def test_puerto_de_entorno(self, seleccionar, serial, sleep):
        with patch.dict("os.environ", {"RTC_PORT": "/dev/ttyUSB3"}):
            test_rtc.RTCTest.setUpClass()
        seleccionar.assert_not_called()
        serial.assert_called_once_with("/dev/ttyUSB3", 115200, timeout=1)
        serial.return_value.reset_input_buffer.assert_called_once_with()
        test_rtc.RTCTest.tearDownClass()
        serial.return_value.close.assert_called_once_with()


if __name__ == "__main__":
    unittest.main()
