"""Confere os vetores dos contratos no PC, sem usar o codigo do firmware.

  python contracts/conferir.py                          confere tudo
  python contracts/conferir.py nativo MAC [linha] [tentativa]   codigo do nativo de uma placa
"""
import struct
import sys
from pathlib import Path

M64 = 2**64 - 1
B32 = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"


def misturar(dados):
    h = 0xCBF29CE484222325
    for b in dados:
        h = ((h ^ b) * 0x100000001B3) & M64
    h ^= h >> 33
    h = h * 0xFF51AFD7ED558CCD & M64
    h ^= h >> 33
    h = h * 0xC4CEB9FE1A85EC53 & M64
    return h ^ (h >> 33)


def dobrar(h):
    return (h ^ (h >> 32)) & 0xFFFFFFFF


def codigo(dna):
    d = f"{dna:08X}"
    return f"AB-{d[:4]}-{d[4:]}-{B32[sum(int(c, 16) * (i + 1) for i, c in enumerate(d)) % 32]}"


def h_nativo(mac, linha=0, pacote=1, tentativa=0):
    return misturar(b"AB1N" + mac + bytes([linha, pacote, tentativa]))


def linhas(nome):
    arq = Path(__file__).parent / "vetores" / nome
    for t in arq.read_text(encoding="utf-8").splitlines():
        if t and not t.startswith("#"):
            yield t.split()


def conferir():
    falhas = total = 0

    def ver(nome, deu, esperado):
        nonlocal falhas, total
        total += 1
        if deu != esperado:
            falhas += 1
            print(f"FALHOU {nome}: deu {deu}, esperado {esperado}")

    for v in linhas("c1.txt"):
        mac = bytes.fromhex(v[1])
        if v[0] == "nativo":
            h = h_nativo(mac, int(v[2]), int(v[3]), int(v[4]))
            ver(" ".join(v[:5]), [f"{h:016X}", f"{dobrar(h):08X}", codigo(dobrar(h))], v[5:])
        elif v[0] == "aparelho":
            ver(" ".join(v[:2]), f"{dobrar(misturar(b'AB1A' + mac)):08X}", v[2])
        elif v[0] == "ovo":
            d = dobrar(misturar(b"AB1O" + mac + struct.pack("<BHQ", int(v[2]), int(v[3]), int(v[4], 16))))
            ver(" ".join(v[:5]), [f"{d:08X}", codigo(d)], v[5:])
        else:
            ver(v[0], "linha desconhecida", "")
    for v in linhas("c7.txt"):
        n = [int(x) for x in v[:7]]
        dna, pai_a, pai_b, origem = (int(v[i], 16) for i in (7, 9, 10, 11))
        b = struct.pack("<8B5I2H", 1, *n, dna, int(v[8]), pai_a, pai_b, origem, int(v[12]), 0)
        ver("registro " + v[7], b.hex().upper(), v[13])
    print(f"{total} vetores, {falhas} falhas")
    return 1 if falhas or not total else 0


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "nativo":
        mac = bytes.fromhex(sys.argv[2].replace(":", ""))
        if len(mac) != 6:
            sys.exit("O MAC precisa ter 6 bytes")
        extra = [int(x) for x in sys.argv[3:5]] + [0, 0]
        print(codigo(dobrar(h_nativo(mac, extra[0], 1, extra[1]))))
        sys.exit(0)
    sys.exit(conferir())
