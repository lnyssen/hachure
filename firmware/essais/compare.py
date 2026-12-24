# Compare deux partitions, note par note, à 2 millionièmes près (arrondis d’affichage).
import sys
a, b = ([tuple(map(float, l.split())) for l in open(f)] for f in sys.argv[1:3])
cle = lambda n: (round(n[1], 4), n[0], round(n[2], 2), round(n[3], 4), n[5]); a.sort(key=cle); b.sort(key=cle)
bad = [(x, y) for x, y in zip(a, b) if any(abs(p - q) > max(2e-6, 1e-4 * (i == 2)) for i, (p, q) in enumerate(zip(x, y)))]
print(f'{len(a)} notes sur la carte, {len(b)} sur la page, {len(bad)} différentes'); [print(*p, sep='\n  ') for p in bad[:3]]; sys.exit(bool(bad) or len(a) != len(b))
