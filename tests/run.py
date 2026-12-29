"""Replay V6A test vectors on a host C compiler. No MCU timing simulation."""
import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

tests = Path(__file__).resolve().parent
fw = tests.parent / "firmware"
compiler = sys.argv[1:] or ["cc"]


def adapt_main():
    source = (fw / "main.c").read_text(encoding="ascii")
    regs = "EX1, TR1, TH1, TL1, TF1, EA, TMOD, TH0, TL0, TF0, IE1, IT1, PX1, PT0, ET1, ET0, TR0"
    source = source.replace("#include <REG52.H>", "static unsigned char " + regs + ";")
    source = re.sub(r"sbit (\w+) = P\d\^\d;", r"static unsigned char \1;", source)
    source = re.sub(r" interrupt \d using \d", "", source)
    return source.replace("void main(void)", "void firmware_main(void)")


with TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / "firmware_host.c").write_text(adapt_main(), encoding="ascii")
    cases = sorted(tests.glob("test_*.c"))
    if len(cases) < 8:
        raise RuntimeError("Missing regression tests")
    for case in cases:
        exe = work / (case.stem + ".exe")
        subprocess.run([*compiler, "-std=c99", "-DHOST_TEST", "-I", fw, "-I", work,
                        case, fw / "control.c", fw / "nec.c", "-o", exe],
                       cwd=work, check=True)
        subprocess.run([exe], cwd=work, check=True)
        print("PASS", case.name, flush=True)
    print(len(cases), "test programs passed")
