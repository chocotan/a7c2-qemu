"""Idle OFF/export must not recursively acquire the recorder's ordinary lock."""
from pathlib import Path
import subprocess
import sys
import threading

from video_recorder import VideoRecordManager


def test_idle_started_recorder_can_stop_and_close():
    result = subprocess.run([sys.executable, '-B', str(Path(__file__)), '--idle-stop'],
                            capture_output=True, text=True, timeout=3)
    assert result.returncode == 0, result.stderr
    assert result.stdout.strip() == 'IDLE_RECORDER_STOPPED'


if __name__ == '__main__':
    assert sys.argv[1:] == ['--idle-stop']

    class IdleShm:
        _closed = False

        def video_ctrl_ready(self):
            return True

        def video_state(self):
            return 0, 0, 0, 1

        def set_video_status(self, **unused):
            pass

    recorder = VideoRecordManager(IdleShm(), None).start()
    worker = recorder._thread
    state = recorder.stop_if_recording()
    assert not state['active'] and not state['saving'] and state['frames'] == 0
    assert not recorder._stop_req.is_set()
    recorder.close()
    assert worker is not threading.current_thread() and not worker.is_alive()
    print('IDLE_RECORDER_STOPPED')
