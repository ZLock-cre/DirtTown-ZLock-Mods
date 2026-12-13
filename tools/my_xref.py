"""Read-only helper for mapping the Dirt Town exe (my-loader branch).

  python -I tools/my_xref.py <dirttown.exe> info
  python -I tools/my_xref.py <dirttown.exe> fn <rva> [<rva> ...]     strings + calls used by each function
  python -I tools/my_xref.py <dirttown.exe> str <text>                 functions that reference a string
  python -I tools/my_xref.py <dirttown.exe> dis <rva> [count]          disassemble from an rva

It never writes to the exe. Function bounds come from the exe's .pdata (x64 unwind table).
"""
import bisect
import hashlib
import site
import struct
import sys

sys.path.append(site.getusersitepackages())
import capstone  # noqa: E402
import pefile  # noqa: E402


class Exe:
    def __init__(self, path):
        self.raw = open(path, "rb").read()
        self.pe = pefile.PE(data=self.raw, fast_load=True)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.secs = [(s.Name.rstrip(b"\0").decode(), s.VirtualAddress, max(s.Misc_VirtualSize, s.SizeOfRawData),
                      s.PointerToRawData, s.SizeOfRawData) for s in self.pe.sections]
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.md.detail = False
        self._funcs = None

    def sec(self, name):
        return next(s for s in self.secs if s[0] == name)

    def read(self, rva, n):
        for _, va, vs, ro, rs in self.secs:
            if va <= rva < va + vs:
                o = rva - va
                return self.raw[ro + o: ro + min(o + n, rs)]
        return b""

    def funcs(self):
        if self._funcs is None:
            d = self.pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]  # exception directory (.pdata)
            data = self.read(d.VirtualAddress, d.Size)
            f = {}
            for i in range(0, len(data) - 11, 12):
                b, e, u = struct.unpack_from("<3I", data, i)
                if b and e > b:
                    f[b] = max(f.get(b, 0), e)
            self._funcs = sorted(f.items())
            self._starts = [b for b, _ in self._funcs]
        return self._funcs

    def func_of(self, rva):
        fs = self.funcs()
        i = bisect.bisect_right(self._starts, rva) - 1
        if i >= 0 and fs[i][0] <= rva < fs[i][1]:
            return fs[i]
        return None

    def cstr(self, rva, maxn=160):
        b = self.read(rva, maxn)
        z = b.find(b"\0")
        s = b[: z if z >= 0 else maxn]
        if len(s) >= 3 and all(32 <= c < 127 or c in (9, 10) for c in s):
            return s.decode()
        return None

    def refs(self, begin, end):
        """rip-relative targets and direct call targets inside [begin, end)."""
        code = self.read(begin, end - begin)
        out = []
        for ins in self.md.disasm(code, self.base + begin):
            rva = ins.address - self.base
            op = ins.op_str
            if "rip +" in op or "rip -" in op:
                try:
                    disp = int(op.split("rip ")[1].split("]")[0].replace(" ", ""), 16)
                except ValueError:
                    continue
                tgt = rva + ins.size + disp
                out.append((rva, ins.mnemonic, "data", tgt))
            elif ins.mnemonic in ("call", "jmp") and op.startswith("0x"):
                out.append((rva, ins.mnemonic, "code", int(op, 16) - self.base))
        return out


def main():
    exe = Exe(sys.argv[1])
    cmd = sys.argv[2]
    if cmd == "info":
        print("sha256", hashlib.sha256(exe.raw).hexdigest())
        print("image base %#x, %d functions" % (exe.base, len(exe.funcs())))
        for s in exe.secs:
            print("%-8s rva %#9x size %#9x" % (s[0], s[1], s[2]))
    elif cmd == "fn":
        for a in sys.argv[3:]:
            rva = int(a, 16)
            f = exe.func_of(rva)
            if not f:
                print("%#x: not inside a known function" % rva)
                continue
            b, e = f
            strs, calls = [], []
            for at, mn, kind, tgt in exe.refs(b, e):
                if kind == "data":
                    s = exe.cstr(tgt)
                    if s:
                        strs.append(s)
                elif mn == "call":
                    calls.append(tgt)
            print("== fn %#x..%#x (%d bytes)%s, %d calls" % (b, e, e - b, "" if b == rva else " [contains %#x]" % rva, len(calls)))
            for s in dict.fromkeys(strs):
                print("   str:", s[:140].replace("\n", "\\n"))
    elif cmd == "str":
        needle = sys.argv[3].encode()
        rd = exe.sec(".rdata")
        blob = exe.read(rd[1], rd[2])
        hits = []
        i = blob.find(needle)
        while i >= 0:
            j = blob.rfind(b"\0", 0, i) + 1
            hits.append(rd[1] + j)
            i = blob.find(needle, i + 1)
        targets = set(hits)
        tx = exe.sec(".text")
        print("string starts:", [hex(h) for h in hits][:10])
        found = set()
        for b, e in exe.funcs():
            if not (tx[1] <= b < tx[1] + tx[2]):
                continue
            for at, mn, kind, tgt in exe.refs(b, e):
                if kind == "data" and tgt in targets:
                    found.add((b, at, exe.cstr(tgt)))
        for b, at, s in sorted(found):
            print("fn %#x  at %#x  %s" % (b, at, (s or "")[:120]))
    elif cmd == "dis":
        rva = int(sys.argv[3], 16)
        n = int(sys.argv[4]) if len(sys.argv) > 4 else 30
        for k, ins in enumerate(exe.md.disasm(exe.read(rva, n * 15), exe.base + rva)):
            if k >= n:
                break
            extra = ""
            if "rip +" in ins.op_str:
                try:
                    tgt = ins.address - exe.base + ins.size + int(ins.op_str.split("rip + ")[1].split("]")[0], 16)
                    s = exe.cstr(tgt)
                    extra = "  ; %#x %s" % (tgt, repr(s[:60]) if s else "")
                except ValueError:
                    pass
            print("%#9x  %-24s %s %s%s" % (ins.address - exe.base, ins.bytes.hex(), ins.mnemonic, ins.op_str, extra))


if __name__ == "__main__":
    main()
