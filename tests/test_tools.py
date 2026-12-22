import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import bin2vmem  # noqa: E402
import new_app  # noqa: E402
import run  # noqa: E402

PASS_LOG = """\
boot noise
TEST hello BEGIN target=ibex_uart_soc
Hello from ibex_uart_soc
CHECK 1 PASS .data initialised\r
CHECK 2 SKIP no timer
TEST hello RESULT PASS 1/1
EXIT 0
"""

FAIL_LOG = """\
TEST dma BEGIN target=x
CHECK 1 PASS reset values
CHECK 2 FAIL done bit (main.c:40)
      got 0x0 expected 0x1
TEST dma RESULT FAIL 1/2
"""

TRAP_LOG = """\
TEST t BEGIN target=x
TRAP mcause=2 mepc=1a4
EXIT 99
"""


def test_parse_pass():
    (r,) = run.parse(PASS_LOG)
    assert r == {"name": "hello", "status": "PASS", "passed": 1, "total": 1, "skipped": 1, "failed_checks": []}


def test_parse_fail_and_trap():
    (f,) = run.parse(FAIL_LOG)
    assert f["status"] == "FAIL" and f["failed_checks"] == ["2: done bit (main.c:40)"]
    (t,) = run.parse(TRAP_LOG)
    assert t["status"] == "TRAP" and "mcause=2" in t["failed_checks"][0]


def test_parse_no_result_is_failure():
    res = run.parse("TEST x BEGIN target=y\nCHECK 1 PASS a\n")
    assert res[0]["status"] == "NO RESULT"
    assert run.verdict(res) == 1
    assert run.verdict([]) == 1


def test_parse_cli_table(tmp_path, capsys):
    a = tmp_path / "a.log"
    a.write_text(PASS_LOG)
    b = tmp_path / "b.log"
    b.write_text(FAIL_LOG)
    assert run.main(["parse", str(a)]) == 0
    assert run.main(["parse", str(a), str(b)]) == 1
    out = capsys.readouterr().out
    assert "| b.log | dma | FAIL | 1/2 | 0 | 2: done bit (main.c:40) |" in out


def test_cmd_mode_reads_stdout(tmp_path):
    log = tmp_path / "sim.log"
    rc = run.main(["cmd", "--log", str(log), "--", sys.executable, "-c", f"print({PASS_LOG!r})"])
    assert rc == 0 and "RESULT PASS" in log.read_text()
    assert run.main(["cmd", "--", sys.executable, "-c", "print('no tests here')"]) == 1


def test_cmd_mode_timeout():
    assert run.main(["cmd", "--timeout", "0.5", "--", sys.executable, "-c", "import time; time.sleep(5)"]) == 2


def test_bin2vmem_little_endian_and_padding():
    assert bin2vmem.convert(bytes([0x13, 0x00, 0x00, 0x00, 0xEF, 0xBE])) == "00000013\n0000beef\n"


def test_new_app(tmp_path):
    (tmp_path / "apps" / "_template").mkdir(parents=True)
    (tmp_path / "apps" / "_template" / "main.c").write_text('TEST_BEGIN("__NAME__");')
    d = new_app.new_app("dma_basic", tmp_path)
    assert (d / "main.c").read_text() == 'TEST_BEGIN("dma_basic");'
    with pytest.raises(FileExistsError):
        new_app.new_app("dma_basic", tmp_path)
    with pytest.raises(ValueError):
        new_app.new_app("../evil", tmp_path)
