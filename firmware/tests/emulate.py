"""Runs the compiled ARM firmware in an emulator with a small model of the chip.

It checks that the hardware layer boots, sleeps, wakes, reads the ADC and drives
the bridge through the registers it is meant to use. The register behaviour is
modelled from Puya's header and STM32-style manuals, so this cannot show that a
real PY32F002A behaves the same way.

  pip install -r tests/requirements.txt
  python tests/emulate.py build-arm/firmware.elf
"""
import math, os, struct, sys
from concurrent.futures import ProcessPoolExecutor
from elftools.elf.elffile import ELFFile
from unicorn import Uc, UcError, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.arm_const import *
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
import bench_read

RCC, PWR, IWDG, EXTI = 0x40021000, 0x40007000, 0x40003000, 0x40021800
PA, PB, PF, T1, T16, ADC, LPT = 0x50000000, 0x50000400, 0x50001400, 0x40012C00, 0x40014400, 0x40012400, 0x40007C00
STOP = 0x0800FFF0
REGS = [UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_R12, UC_ARM_REG_LR, UC_ARM_REG_XPSR]


class Reset(Exception): pass
class Done(Exception): pass


def uc_ram(chip): return chip.uc.mem_read(0x20000000, 0x1000)


class Chip:
    def __init__(self, elf):
        f = ELFFile(open(elf, "rb"))
        self.sym = {s.name: s["st_value"] for s in f.get_section_by_name(".symtab").iter_symbols()}
        self.image = b"".join(s.data() for s in f.iter_segments() if s["p_type"] == "PT_LOAD" and s["p_filesz"])
        self.wfi = set()
        for i in range(0, len(self.image), 2):
            if self.image[i:i + 2] == b"\x30\xbf":
                self.wfi.add(0x08000000 + i)
        self.button = self.dock = False
        self.stat = 3.0                # charger level on the dock, volts
        self.hall_rest, self.hall_press = 1000, 110
        self.looks = 0
        self.cell, self.temp, self.idr = 3300, 25, 2048
        self.load_ma = 300
        self.ms = 0
        self.flags = 1 << 27           # power-on reset
        self.resets, self.max_wdog = [], 0
        self.log, self.script, self.end = [], [], 0
        self.freeze_main = False
        self.ram = b"\xA5" * 0x1000     # rubbish at power-on

    # --- memory-mapped registers ---
    def rd(self, a): return struct.unpack("<I", self.uc.mem_read(a, 4))[0]
    def wr(self, a, v): self.uc.mem_write(a, struct.pack("<I", v & 0xFFFFFFFF))

    def pins(self):
        """Input levels of port A and port B."""
        return 0, (0 if self.dock else 1 << 1)

    def driven(self, port, n):
        """Output level of a pin, or None if the firmware is not driving it."""
        return self.rd(port + 0x14) >> n & 1 if self.rd(port) >> 2 * n & 3 == 1 else None

    def adc_value(self, ch):
        def volts(mv): return min(4095, int(mv * 4095 / self.cell))
        assert self.rd(PA) >> 2 * ch & 3 == 3 or ch == 12, "ADC pin %d not in analog mode" % ch
        if ch == 4:                    # filtered, so the average over whole cycles
            on, duty = self.bridge()
            return 5 + volts(self.load_ma * abs(duty) * 0.080 if on else 0)
        if ch == 12:
            assert self.rd(ADC + 0x308) >> 22 & 1, "reference off"
            return volts(1200)
        if ch == 2: return volts(self.stat * 1000 if self.dock else 0)
        if self.driven(PA, 0) != 0: return 0   # sensor supply off
        if ch == 5: return self.idr
        if ch == 6: return volts(self.hall_rest + self.hall_press * self.button)
        assert ch == 7, ch
        r = 10000 * math.exp(3950 * (1 / (self.temp + 273.15) - 1 / 298.15))
        return int(4095 * r / (r + 10000))

    def bridge(self):
        """(driving, signed duty) as the DRV8837 would see it."""
        en = self.driven(PB, 0)
        moe = self.rd(T1 + 0x44) >> 15 & 1
        if not en or not moe or not self.rd(T1) & 1: return False, 0.0
        af = self.rd(PA + 0x20) & 0xF0F0
        assert af == 0xD0D0 and self.rd(PA) & 0xCC == 0x88, "motor pins not on the timer"
        n = self.rd(T1 + 0x2C) + 1
        i1, i2 = min(self.rd(T1 + 0x34), n), min(self.rd(T1 + 0x40), n)
        return i1 != i2, (i1 - i2) / n

    def on_read(self, uc, _t, a, _n, _v, _d):
        if a == RCC + 0x60: self.wr(a, self.flags | self.rd(a) & 1 | 2)
        elif a == RCC: self.wr(a, 1 << 8 | 1 << 10)
        elif a == IWDG + 0x0C: self.wr(a, 0)
        elif a in (PA + 0x10, PB + 0x10): self.wr(a, self.pins()[a == PB + 0x10])

    def on_write(self, uc, _t, a, _n, v, _d):
        if a == 0xE000ED0C and v == 0x05FA0004: self.why = "soft"; uc.emu_stop()
        elif a in (PA + 0x18, PB + 0x18, PF + 0x18):
            odr = a - 4
            self.wr(odr, self.rd(odr) & ~(v >> 16) | v & 0xFFFF)
        elif a == RCC + 0x60 and v & 1 << 23: self.flags = 0
        elif a == IWDG:
            if v == 0xCCCC: self.wdog = 0
            if v == 0xAAAA and self.wdog is not None: self.wdog = 0
        elif a == LPT + 0x10:
            assert not v & 2 or v & 1 and self.rd(LPT + 0x18), "sleep timer started before it was set up"
            self.lpt = self.rd(LPT + 0x18) * 32 / 32.768 if v & 2 else None
        elif a == ADC + 8: self.pending_adc = v
        elif a == ADC: self.isr_clear = v

    def settle(self):
        """Side effects that must land after the write itself."""
        if self.isr_clear is not None:
            self.adc_isr &= ~self.isr_clear; self.wr(ADC, self.adc_isr); self.isr_clear = None
        if self.pending_adc is not None:
            v, self.pending_adc = self.pending_adc, None
            v &= ~(1 << 31)
            if v & 1 << 4: v &= ~(1 << 4 | 1 << 2)
            self.wr(ADC + 8, v)
            # asleep, the firmware waits for the result instead of for a tick
            if v & 4 and not self.rd(0xE000E010) & 1:
                assert v & 1, "ADC not enabled"
                self.looks += self.rd(ADC + 0x28) == 1 << 6
                self.convert()

    def convert(self):
        if not self.rd(ADC + 8) & 4: return
        sel = self.rd(ADC + 0x28)
        assert sel and sel & sel - 1 == 0, "one channel at a time"
        hw = self.rd(ADC + 0x0C) >> 10 & 3
        if hw:
            assert self.rd(T1) & 1 and self.rd(T1 + 4) >> 4 & 7 == 5, "no ADC trigger"
            assert 0 < self.rd(T1 + 0x38) <= self.rd(T1 + 0x2C), "trigger never fires"
        else: self.wr(ADC + 8, self.rd(ADC + 8) & ~4)
        self.wr(ADC + 0x40, self.adc_value(sel.bit_length() - 1))
        self.adc_isr |= 4; self.wr(ADC, self.adc_isr)

    # --- processor ---
    def call(self, name):
        saved = [self.uc.reg_read(r) for r in REGS]
        pc = self.uc.reg_read(UC_ARM_REG_PC)
        self.uc.reg_write(UC_ARM_REG_LR, STOP | 1)
        self.uc.emu_start(self.sym[name] | 1, STOP)
        for r, v in zip(REGS, saved): self.uc.reg_write(r, v)
        self.uc.reg_write(UC_ARM_REG_PC, pc)

    def on_code(self, uc, a, _n, _d):
        self.settle()
        if a in self.wfi:
            self.at_wfi = True
            uc.emu_stop()

    def boot(self):
        self.uc = uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        uc.mem_map(0x08000000, 0x10000); uc.mem_write(0x08000000, self.image)
        uc.mem_map(0x20000000, 0x1000)
        uc.mem_map(0x1FFF0000, 0x1000); self.wr(0x1FFF0F10, 0x1234)
        uc.mem_map(0x40000000, 0x30000); uc.mem_map(0x50000000, 0x2000); uc.mem_map(0xE000E000, 0x1000)
        for p in (PA, PB, PF): self.wr(p, 0xFFFFFFFF)
        for lo, hi in ((0x40000000, 0x4002FFFF), (0x50000000, 0x50001FFF), (0xE000E000, 0xE000EFFF)):
            uc.hook_add(UC_HOOK_MEM_READ, self.on_read, begin=lo, end=hi)
            uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write, begin=lo, end=hi)
        uc.hook_add(UC_HOOK_CODE, self.on_code)
        self.wdog = self.pending_adc = self.isr_clear = None
        self.adc_isr, self.at_wfi, self.why, self.t16 = 0, False, None, 0
        self.asleep = self.freeze_main = False
        self.lpt, self.slept_docked = None, self.dock
        if self.ram: uc.mem_write(0x20000000, self.ram)   # RAM survives a reset
        sp, pc = struct.unpack("<II", self.image[:8])
        uc.reg_write(UC_ARM_REG_SP, sp)
        self.pc = pc

    def power_or_watchdog(self):
        power = self.why == "power"
        self.flags = 1 << (27 if power else 29)
        self.ram = b"\xA5" * 0x1000 if power else bytes(uc_ram(self))

    def tick(self):
        """One millisecond passes. Returns False if the chip reset."""
        self.ms += 1
        before = self.pins()
        for t, fn in [e for e in self.script if e[0] == self.ms]: fn(self)
        if self.why: return False      # power cut
        now = self.pins()
        if self.rd(0xE000ED10) & 4:                       # Stop mode
            self.asleep = True
            assert self.wdog is None, "asleep with the watchdog running"
            assert not self.bridge()[0] and self.driven(PB, 0) == 0, "motor driver awake in sleep"
            assert self.driven(PA, 0) == 1 and self.driven(PA, 8) is None, "current drawn in sleep"
            assert not self.rd(ADC + 8) & 1 and not self.rd(ADC + 0x308), "ADC on in sleep"
            assert self.driven(PA, 12) == (1 if self.slept_docked else None), "charger pin wrong in sleep"
            assert self.rd(0xE000E100) & (1 << 5 | 1 << 17) == 1 << 5 | 1 << 17, "wake interrupts off"
            assert self.rd(RCC + 0x54) >> 18 & 3 == 1 and self.rd(LPT + 8) == 2 and self.rd(LPT + 0xC) == 5 << 9, "sleep timer setup"
            pend = 0
            for line, port in ((1, 1),):
                was, new = before[port] >> line & 1, now[port] >> line & 1
                sel = self.rd(EXTI + 0x60 + line // 4 * 4) >> 8 * (line % 4) & 3
                if sel == port and self.rd(EXTI + 0x80) >> line & 1:
                    if new > was and self.rd(EXTI) >> line & 1: pend |= 1 << line
                    if new < was and self.rd(EXTI + 4) >> line & 1: pend |= 1 << line
            self.wr(EXTI + 0x0C, pend)
            timer = False
            if self.lpt is not None and self.rd(EXTI + 0x80) >> 29 & 1:
                self.lpt -= 1
                timer = self.lpt <= 0
            if timer: self.lpt = None
            return pend != 0 or timer
        self.asleep = False
        self.slept_docked = self.dock
        self.convert()
        if self.wdog is not None:
            self.wdog += 1
            self.max_wdog = max(self.max_wdog, self.wdog)
            if self.wdog > 500: self.why = "watchdog"; return False
        if self.rd(T16) & 1:
            self.t16 += 1000
            while self.t16 > self.rd(T16 + 0x2C):
                self.t16 -= self.rd(T16 + 0x2C) + 1
                self.call("TIM16_IRQHandler"); self.settle(); self.flips += 1
        if self.rd(0xE000E010) & 1: self.call("SysTick_Handler"); self.settle()
        return True

    def run(self, script, end):
        self.script, self.flips = script, 0
        self.log = []
        self.boot()
        pc = self.pc
        while self.ms < end:
            self.at_wfi = False
            if not self.freeze_main:
                self.uc.emu_start(pc | 1, 0xFFFFFFFE, count=5_000_000)
                self.settle()
                if self.why:
                    self.resets.append((self.ms, self.why)); self.flags = 1 << 28; self.ram = bytes(uc_ram(self)); self.boot(); pc = self.pc; continue
                assert self.at_wfi, "ran away at %#x" % self.uc.reg_read(UC_ARM_REG_PC)
                pc = self.uc.reg_read(UC_ARM_REG_PC)
            while self.ms < end and not self.tick():
                if self.why:
                    self.resets.append((self.ms, self.why)); self.power_or_watchdog(); self.boot(); pc = self.pc - 0; break
                self.note()
            else:
                self.note()
                pc += 2 if self.at_wfi and not self.freeze_main else 0
        return self

    def note(self):
        on, duty = self.bridge()
        led = self.driven(PA, 8)
        self.log.append((self.ms, on, duty, self.asleep, led == 0, led == 1))


def put(name, value): return lambda c: setattr(c, name, value)


def cartridge_a(elf):
    # Power on, self-test, sleep, wake by button, run, dock, charge.
    c = Chip(elf)
    c.run([(5000, put("button", True)), (5150, put("button", False)),
           (9000, put("dock", True)), (9000, put("stat", 1.3))], 12000)
    at = {r[0]: r for r in c.log}
    assert not any(r[1] for r in c.log if r[0] < 5000)
    assert at[4900][3], "should be asleep before the press"
    assert at[7000][1] and 0.6 < at[7000][2] < 0.85, at[7000]
    assert all(r[2] >= 0 for r in c.log), "cartridge A must not reverse"
    assert not any(r[1] for r in c.log if r[0] > 9001), "motor on while docked"
    assert any(r[4] for r in c.log if r[0] > 9500), "no charging light"
    assert c.driven(PA, 12) == 0, "charging not allowed"
    assert [w for _, w in c.resets] == ["soft"], c.resets
    return ("ok   A: sleep, wake, run, dock. duty %.2f, watchdog margin %d of 500 ms" % (at[7000][2], c.max_wdog))

def dock_and_undock_asleep(elf):
    # Docked while asleep, finished charge, taken off, then a button press.
    c = Chip(elf)
    c.run([(3000, put("dock", True)), (3000, put("stat", 1.3)), (6000, put("stat", 2.1)),
           (9000, put("dock", False)), (15000, put("button", True)), (15150, put("button", False))], 17500)
    at = {r[0]: r for r in c.log}
    assert at[2990][3] and at[14990][3], "should be asleep before the dock and before the press"
    assert any(r[4] for r in c.log if 3200 < r[0] < 5900), "no charging light"
    assert not any(r[1] for r in c.log if r[0] < 15000), "motor ran on its own"
    first = min(r[0] for r in c.log if r[1])
    assert first < 15400 and at[17000][1], first
    return "ok   docked and undocked while asleep; press to motor in %d ms, %d looks at the button" % (first - 15000, c.looks)

def bench_tool(elf):
    # The bench script must report what the chip model was given.
    v = bench_read.Variables(elf)
    def read(c): return bench_read.snapshot(v, c.uc.mem_read)
    c = Chip(elf)
    c.run([(500, put("button", True)), (650, put("button", False))], 1600)
    s = read(c)
    assert s["state"] == "run" and s["fault"] == 0 and abs(s["cell_mv"] - 3300) < 10, s
    assert abs(s["motor_ma"] - 300) < 20 and abs(s["duty"] - c.bridge()[1]) < 0.01 and s["zero"] == 5, s
    assert abs(s["temp_c"] - 25) <= 1 and s["id"] == 2048 and s["charger"] == "off dock", s
    assert abs(s["hall_mv"] - 1000) < 5 and abs(s["hall_rest"] - 1000) < 5 and not s["pressed"], s
    c = Chip(elf); c.idr, c.temp = 4095, -5
    c.run([(500, put("button", True)), (650, put("button", False))], 900)
    s = read(c)
    assert s["state"] == "fault" and s["fault"] in (2, 5) and abs(s["temp_c"] + 5) <= 1 and s["id"] == 4095, s
    return "ok   bench tool reads the right values"

def cartridge_b(elf):
    # Alternates at 260 Hz.
    c = Chip(elf); c.idr = 1016
    c.run([(500, put("button", True)), (650, put("button", False))], 2500)
    n = c.flips
    signs = {r[2] > 0 for r in c.log if r[1] and r[0] > 1500}
    assert signs == {True, False} and 900 < n < 1050, (signs, n)
    return "ok   B: %d reversals in about 1.95 s" % n

def power_cut_while_running(elf):
    # A jam trips the cell protection with a finger still on the button. The motor
    # must stay off until the button is released and pressed again.
    c = Chip(elf)
    c.run([(500, put("button", True)), (650, put("button", False)), (1900, put("button", True)),
           (1920, put("why", "power")), (4000, put("button", False)),
           (6000, put("button", True)), (6150, put("button", False))], 8000)
    at = {r[0]: r for r in c.log}
    assert at[1900][1] and ("power" in [w for _, w in c.resets]), "should be running before the cut"
    assert not any(r[1] for r in c.log if 1920 < r[0] < 6000), "motor restarted by itself"
    assert at[7500][1], "should run again on a new press"
    return "ok   power cut while running: motor stays off, runs again on a new press"

def hung_main_loop(elf):
    # Main loop hangs with the motor on: the guard cuts it, then the watchdog resets.
    c = Chip(elf)
    c.run([(500, put("button", True)), (650, put("button", False)), (1500, put("freeze_main", True))], 14000)
    on = [r[0] for r in c.log if r[1]]
    assert 1545 <= on[-1] <= 1555, on[-1]
    assert [w for _, w in c.resets] == ["watchdog", "soft"], c.resets
    assert any(r[5] for r in c.log if r[0] > 2100), "fault not shown"
    assert c.log[-1][3], "should sleep after showing the fault"
    return ("ok   hung main loop: motor off after %d ms, watchdog reset at %d ms, fault shown, asleep"
          % (on[-1] - 1500, c.resets[0][0] - 1500))


if __name__ == "__main__":
    with ProcessPoolExecutor() as pool:
        for job in [pool.submit(t, sys.argv[1]) for t in (bench_tool, cartridge_a, dock_and_undock_asleep, cartridge_b, power_cut_while_running, hung_main_loop)]:
            print(job.result())
