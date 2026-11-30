#!/usr/bin/env python3
"""Autocorrelation analysis to find the correct sprite width."""
import struct
from pal_uni_parser import PALFile, UNIFile

with open("fs_extracted/0004_0000.UNI", "rb") as f:
    uni = UNIFile.parse(f.read())

s22 = uni.sections[22].data

# Decode to nibbles (palette indices)
nibbles = []
for b in s22[:50000]:  # analyze first 50KB
    nibbles.append((b >> 4) & 0xF)
    nibbles.append(b & 0xF)

# For each candidate width, compute row-to-row similarity
print("Width autocorrelation (higher = more likely correct width):")
print("%-8s %-12s %-12s" % ("Width", "Similarity", "Score"))

best_scores = []
for width in range(16, 1025, 2):
    total = 0
    matches = 0
    rows = len(nibbles) // width
    for row in range(min(rows - 1, 200)):
        for col in range(width):
            a = nibbles[row * width + col]
            b = nibbles[(row + 1) * width + col]
            if a == b:
                matches += 1
            total += 1
    if total > 0:
        score = matches / total
        best_scores.append((width, score))

best_scores.sort(key=lambda x: -x[1])
for width, score in best_scores[:30]:
    bar = '#' * int(score * 80)
    print("  w=%4d  score=%.4f  %s" % (width, score, bar))

# Also try: what if there's a stride/alignment
print("\nChecking byte-level row duplication:")
for stride in [32, 40, 48, 64, 80, 96, 128, 160, 192, 256, 320, 384, 512, 640, 768, 1024]:
    total = 0
    matches = 0
    data_check = s22[1000:40000]  # skip leading zeros
    for i in range(min(len(data_check) - stride, 10000)):
        if data_check[i] == data_check[i + stride]:
            matches += 1
        total += 1
    score = matches / total if total > 0 else 0
    print("  stride=%4d  similarity=%.4f" % (stride, score))
