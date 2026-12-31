import importlib.util
from pathlib import Path
import sys
import unittest
from unittest.mock import MagicMock, call, patch


serial = MagicMock()
serial.SerialException = type("SerialException", (Exception,), {})
with patch.dict(sys.modules, {
    "serial": serial,
    "serial.tools": serial.tools,
    "serial.tools.list_ports": serial.tools.list_ports,
    "matplotlib": MagicMock(),
    "matplotlib.pyplot": MagicMock(),
    "matplotlib.backends": MagicMock(),
    "matplotlib.backends.backend_tkagg": MagicMock(),
}):
    spec = importlib.util.spec_from_file_location("gui_main", Path(__file__).resolve().parents[1] / "gui" / "main.py")
    gui_main = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(gui_main)


class SerialGUITest(unittest.TestCase):
    def setUp(self):
        self.app = gui_main.SerialGUI.__new__(gui_main.SerialGUI)
        self.app.root = MagicMock()
        self.app.root.after.return_value = "timer"
        self.app.serial_conn = MagicMock()
        self.app.ping_after_id = None
        self.app.input_entry = MagicMock()
        self.app.input_entry.get.return_value = "{test}"
        self.app.nrf_broadcast_var = MagicMock()
        self.app.nrf_broadcast_var.get.return_value = False
        self.app.ping_button = MagicMock()
        self.app.show_message = MagicMock()

    def test_remote_toggle_uses_new_protocol(self):
        self.app.send_remote_toggle()
        self.app.serial_conn.write.assert_called_once_with(b"{n/{ga0t}}\n")

    def test_ping_sends_captured_message_ten_times(self):
        self.app.nrf_broadcast_var.get.return_value = True
        self.app.start_ping()
        self.app.input_entry.get.return_value = "changed"
        self.app.nrf_broadcast_var.get.return_value = False
        for _ in range(9):
            delay, callback, data, remaining = self.app.root.after.call_args.args
            self.assertEqual(delay, 1000)
            callback(data, remaining)
        self.assertEqual(self.app.serial_conn.write.call_args_list, [call(b"{n/{test}}\n")] * 10)
        self.assertEqual(self.app.root.after.call_count, 9)
        self.assertIsNone(self.app.ping_after_id)
        self.app.ping_button.config.assert_called_with(state="normal")

    def test_ping_ignores_empty_input_and_repeated_start(self):
        self.app.input_entry.get.return_value = ""
        self.app.start_ping()
        self.app.serial_conn.write.assert_not_called()
        self.app.input_entry.get.return_value = "{test}"
        self.app.start_ping()
        self.app.start_ping()
        self.app.serial_conn.write.assert_called_once()

    def test_disconnect_cancels_pending_ping(self):
        self.app.connect_button = MagicMock()
        self.app.port_combobox = MagicMock()
        self.app.baud_combobox = MagicMock()
        self.app.send_button = MagicMock()
        self.app.remote_toggle_button = MagicMock()
        self.app.ptx_button = MagicMock()
        self.app.prx_button = MagicMock()
        self.app.start_ping()
        self.app.disconnect_serial()
        self.app.root.after_cancel.assert_called_once_with("timer")
        self.assertIsNone(self.app.ping_after_id)
        self.app.ping_button.config.assert_called_with(state="disabled")

    def test_ping_reports_write_error_and_disconnects(self):
        self.app.serial_conn.write.side_effect = serial.SerialException("write failed")
        self.app.disconnect_serial = MagicMock()
        self.app.start_ping()
        self.app.show_message.assert_called_once_with("Error: write failed")
        self.app.disconnect_serial.assert_called_once_with()
        self.app.root.after.assert_not_called()


if __name__ == "__main__":
    unittest.main()
