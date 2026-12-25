"""Shows what the firmware measures, read over the debug wires while it runs.

The processor is not stopped, so the motor and the watchdog carry on as normal.
Asleep, the chip can't be read; the script waits until it wakes.

  pip install -r tools/requirements.txt
  python tools/bench_read.py build-arm/firmware.elf

Use the .elf of exactly the firmware that is on the chip. NOT YET TRIED WITH A
REAL PROBE: only the decoding is tested, in tests/emulate.py.
"""
import sys, time
from elftools.elf.elffile import ELFFile

STATES = ["boot", "idle", "run", "charge", "fault", "sleep"]
CHARGER = ["off dock", "charging", "done", "idle"]


class Variables:
    """Finds the firmware's variables through the debug information."""

    def __init__(self, elf):
        with open(elf, "rb") as f:
            self.vars = {}
            for cu in ELFFile(f).get_dwarf_info().iter_CUs():
                for die in cu.iter_DIEs():
                    loc = die.attributes.get("DW_AT_location")
                    if die.tag != "DW_TAG_variable" or not loc or not isinstance(loc.value, list): continue
                    if len(loc.value) != 5 or loc.value[0] != 3: continue   # a fixed address
                    if "DW_AT_name" not in die.attributes: continue
                    name = die.attributes["DW_AT_name"].value.decode()
                    if name in ("app", "in", "hall", "charger"):
                        self.vars[name] = int.from_bytes(bytes(loc.value[1:]), "little"), self.layout(die)
        assert len(self.vars) == 4, "variables not found: %s" % sorted(self.vars)

    def layout(self, die):
        """(size, signed) for a number, or {member: (offset, layout)} for a struct."""
        t = die.get_DIE_from_attribute("DW_AT_type")
        while t.tag in ("DW_TAG_typedef", "DW_TAG_volatile_type", "DW_TAG_const_type"):
            t = t.get_DIE_from_attribute("DW_AT_type")
        if t.tag == "DW_TAG_structure_type":
            return {m.attributes["DW_AT_name"].value.decode():
                    (m.attributes["DW_AT_data_member_location"].value, self.layout(m))
                    for m in t.iter_children() if m.tag == "DW_TAG_member"}
        size = t.attributes["DW_AT_byte_size"].value
        return size, t.tag == "DW_TAG_base_type" and t.attributes["DW_AT_encoding"].value in (5, 6)

    def read(self, memory, name, member=None):
        address, layout = self.vars[name]
        if member:
            offset, layout = layout[member]
            address += offset
        return int.from_bytes(bytes(memory(address, layout[0])), "little", signed=layout[1])


def snapshot(v, memory):
    """memory(address, length) returns bytes."""
    def app(m): return v.read(memory, "app", m)
    return {"state": STATES[app("state")], "fault": app("fault"), "cell_mv": app("batt_mv"),
            "temp_c": app("temp_c"), "motor_ma": app("i_ma"), "duty": app("duty_pm") / 1000,
            "zero": app("i_zero"), "id": v.read(memory, "in", "id_code"),
            "hall_mv": v.read(memory, "hall", "mv"), "hall_rest": v.read(memory, "hall", "rest_x64") // 64,
            "pressed": v.read(memory, "hall", "pressed"), "charger": CHARGER[v.read(memory, "charger")]}


def main():
    from pyocd.core import exceptions
    from pyocd.core.helpers import ConnectHelper
    v = Variables(sys.argv[1])
    waiting = False
    while True:
        try:
            with ConnectHelper.session_with_chosen_probe(
                    target_override="cortex_m", connect_mode="attach", resume_on_disconnect=False) as session:
                while True:
                    s = snapshot(v, session.target.read_memory_block8)
                    waiting = False
                    print("  ".join("%s=%s" % kv for kv in s.items()), flush=True)
                    time.sleep(0.2)
        except (exceptions.Error, IndexError):   # asleep, in reset, or without power
            if not waiting: print("no answer, probably asleep. Waiting...", flush=True)
            waiting = True
            time.sleep(0.2)


if __name__ == "__main__":
    main()
