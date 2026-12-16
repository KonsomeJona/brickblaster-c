"""Execute the original calc_random/get_random instructions and compare C.

The small interpreter intentionally supports only the instructions in those
two routines; an unrecognized instruction fails instead of being skipped.
Run: python3 tests/asm_random_parity.py (requires a C compiler).
"""
import ctypes
import pathlib
import re
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
source = (ROOT / "reference/MAIN.ASM").read_text(encoding="latin-1")


def routine(name, end):
    body = source.split("\n" + name + ":", 1)[1].split(end, 1)[0]
    code, labels = [], {}
    for line in body.splitlines():
        line = line.split(";", 1)[0].strip().lower()
        if not line:
            continue
        if line.endswith(":"):
            labels[line[:-1]] = len(code)
        else:
            code.append(re.split(r"[ ,]+", line))
    return code, labels


PROGRAM = {
    "calc_random": routine("calc_random", ".data"),
    "get_random": routine("get_random", "demo_move_x_player_1:"),
}


class Machine:
    def __init__(self):
        self.values = dict.fromkeys(("eax", "ebx", "ecx", "alea1", "alea2", "alea3", "alea4"), 0)
        self.carry = self.zero = 0
        self.stack = []

    def width(self, name):
        return 16 if name == "ax" or name.startswith("alea") else 32

    def get(self, name):
        if name == "ax":
            return self.values["eax"] & 65535
        return self.values[name] if name in self.values else int(name)

    def put(self, name, value):
        value &= (1 << self.width(name)) - 1
        if name == "ax":
            self.values["eax"] = (self.values["eax"] & 0xffff0000) | value
        else:
            self.values[name] = value

    def run(self, name):
        code, labels = PROGRAM[name]
        pc = 0
        while True:
            op, *args = code[pc]
            pc += 1
            if op == "ret":
                return self.values["eax"]
            if op in ("jmp", "jz", "ja"):
                if op == "jmp" or (op == "jz" and self.zero) or (op == "ja" and not self.carry and not self.zero):
                    pc = labels[args[0]]
                continue
            if op == "call":
                self.run(args[0])
                continue
            if op == "push":
                self.stack.append(self.get(args[0]))
                continue
            if op == "pop":
                self.put(args[0], self.stack.pop())
                continue
            if op == "stc":
                self.carry = 1
                continue
            dst, src = args
            a, b = self.get(dst), self.get(src)
            bits = self.width(dst)
            if op == "mov":
                value = b
            elif op in ("add", "adc"):
                value = a + b + (self.carry if op == "adc" else 0)
                self.carry = int(value >= 1 << bits)
                self.zero = int((value & ((1 << bits) - 1)) == 0)
            elif op in ("xor", "and", "or"):
                value = {"xor": a ^ b, "and": a & b, "or": a | b}[op]
                self.carry, self.zero = 0, int(value == 0)
            elif op == "cmp":
                self.carry, self.zero = int(a < b), int(a == b)
                continue
            elif op in ("shr", "rcl", "rcr"):
                assert b == 1
                if op == "rcl":
                    value = (a << 1) | self.carry
                    self.carry = a >> (bits - 1)
                elif op == "rcr":
                    value = (a >> 1) | (self.carry << (bits - 1))
                    self.carry = a & 1
                else:
                    value, self.carry = a >> 1, a & 1
                    self.zero = int(value == 0)
            else:
                raise AssertionError((op, args))
            self.put(dst, value)


with tempfile.TemporaryDirectory(prefix="blaster-asm-parity-") as tmp:
    library = pathlib.Path(tmp) / "random.so"
    subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", str(ROOT / "engine/asm_random.c"), "-o", str(library)], check=True)
    port = ctypes.CDLL(str(library))
    port.asm_calc_random.restype = ctypes.c_uint32
    port.asm_get_random.argtypes = [ctypes.c_int]
    for bounded in (False, True):
        machine = Machine()
        machine.run("calc_random")
        machine.run("calc_random")
        port.asm_random_reset()
        for i in range(100000):
            if bounded:
                limit = (0, 1, 2, 3, 5, 13, 23, 31, 127, 255, 390, 1023, 4095, 65535)[i % 14]
                machine.put("eax", limit)
                expected = machine.run("get_random")
                actual = port.asm_get_random(limit)
            else:
                expected = machine.run("calc_random")
                actual = port.asm_calc_random()
            assert actual == expected, (bounded, i, actual, expected)
    print("PASS: 200000 random results match interpreted original ASM, including rejection and carry flags.")
