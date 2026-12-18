import os
import time
import unittest

import serial


class RTCTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        puerto = os.environ.get("RTC_PORT") or input("Puerto serie (COM5 o /dev/ttyACM0): ").strip()
        cls.ser = serial.Serial(puerto, 115200, timeout=1)
        time.sleep(2)
        cls.ser.reset_input_buffer()

    @classmethod
    def tearDownClass(cls):
        cls.ser.close()

    def enviar(self, comando, respuesta=True):
        self.ser.reset_input_buffer()
        self.ser.write(comando)
        self.assertEqual(self.ser.read(len(comando)), comando)
        linea = self.ser.readline()
        if not respuesta:
            self.assertEqual(linea, b"")
            return None
        self.assertRegex(linea, rb"^\{t[0-9]{6}\}\n$")
        hora, minuto, segundo = (int(linea[i:i + 2]) for i in (2, 4, 6))
        self.assertLess(hora, 24)
        self.assertLess(minuto, 60)
        self.assertLess(segundo, 60)
        return hora * 3600 + minuto * 60 + segundo

    def test_hora(self):
        ajustada = self.enviar(b"{ts123456}")
        self.assertLessEqual(abs(ajustada - (12 * 3600 + 34 * 60 + 56)), 2)
        leida = self.enviar(b"{tg}")
        self.assertGreaterEqual(leida, ajustada)
        self.assertLessEqual(leida - ajustada, 2)

        for comando in (b"{t}", b"{tg0}", b"{ts12345}", b"{ts1234567}",
                        b"{ts240000}", b"{ts126000}", b"{ts120060}",
                        b"{ts12x456}"):
            with self.subTest(comando=comando):
                self.enviar(comando, respuesta=False)

        self.assertGreaterEqual(self.enviar(b"{tg}"), leida)


if __name__ == "__main__":
    unittest.main()
