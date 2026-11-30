#!/usr/bin/env python3
"""
Extract animation runtime data from framecap dumps.

Reads frame_base.bin dumps and extracts:
- actionID (player+0x0EC)
- animFrameIndex (player+0x2A4)  
- actionCategory (player+0x204)
- health, state flags, etc.

Then correlates with Section 10 to build action → frame mappings.
"""
import sys, struct, os, json
from collections import defaultdict, Counter

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'memorysnapshots'))

# Constants (from PS2 analysis - should be similar in Atomiswave)
PLAYER_OFFSETS_KNOWN = [0x27CB50, 0x27CD48]  # Team P1/P2 bases from ram_watch.py
PLAYER_STRUCT_SIZE = 0x400  # Estimated size

# Offsets within player struct (from PS2 memory map)
OFF_actionID = 0x0EC
OFF_prevActionID = 0x0EE
OFF_actionSignal = 0x0F2
OFF_actionCategory = 0x204
OFF_animFrameIndex = 0x2A4
OFF_animPlayFlag = 0x2A5
OFF_spriteOffsetX = 0x2A8
OFF_spriteOffsetY = 0x2AA
OFF_superStateFlag = 0x2AE
OFF_animPropertyA = 0x2B2
OFF_animPropertyB = 0x2B3
OFF_animPhaseToggle = 0x2B4

def find_player_bases(data):
    """
    Scan RAM dump for player struct bases.
    Strategy: look for team pointers or scan for known patterns.
    """
    # From ram_watch.py, team pointers are at known addresses
    # In 16MB dump, addresses map directly
    candidates = []
    
    # Try known team base addresses
    for addr in [0x27CB50, 0x27CD48]:
        if addr + 0x100 < len(data):
            # Read char IDs from team struct to validate
            for i in range(3):
                offset = addr + i * 0x68 + 0x4  # teamPosition offset
                if offset + 4 < len(data):
                    val = struct.unpack_from('<I', data, offset)[0]
                    if val < 0x30:  # Valid char ID
                        candidates.append(addr)
                        break
    
    return list(set(candidates))


def extract_anim_frame(data, player_base):
    """Extract animation fields from a player struct."""
    if player_base + 0x300 > len(data):
        return None
    
    return {
        'actionID': data[player_base + OFF_actionID],
        'prevActionID': data[player_base + OFF_prevActionID],
        'actionSignal': struct.unpack_from('<h', data, player_base + OFF_actionSignal)[0],
        'actionCategory': data[player_base + OFF_actionCategory],
        'animFrameIndex': data[player_base + OFF_animFrameIndex],
        'animPlayFlag': data[player_base + OFF_animPlayFlag],
        'spriteOffsetX': struct.unpack_from('<h', data, player_base + OFF_spriteOffsetX)[0],
        'spriteOffsetY': struct.unpack_from('<h', data, player_base + OFF_spriteOffsetY)[0],
        'superStateFlag': data[player_base + OFF_superStateFlag],
        'animPropertyA': data[player_base + OFF_animPropertyA],
        'animPropertyB': data[player_base + OFF_animPropertyB],
        'animPhaseToggle': data[player_base + OFF_animPhaseToggle],
    }


def process_all_frames(framecap_dir):
    """Process all frames in a framecap session."""
    frame_base_path = os.path.join(framecap_dir, 'frame_base.bin')
    log_path = os.path.join(framecap_dir, 'framecap_log.ndjson')
    
    if not os.path.exists(frame_base_path):
        print(f"ERROR: frame_base.bin not found in {framecap_dir}")
        return None
    
    # Read base dump (first frame)
    with open(frame_base_path, 'rb') as f:
        base_data = f.read()
    
    print(f"Loaded {len(base_data)} bytes ({len(base_data)//1024//1024}MB)")
    
    # Find player bases
    player_bases = find_player_bases(base_data)
    print(f"Found player bases: {[hex(b) for b in player_bases]}")
    
    if not player_bases:
        print("WARNING: No valid player bases found. Trying brute force scan...")
        # Brute force: scan for plausible actionID values
        for addr in range(0x200000, 0x400000, 4):
            if addr + 0x300 > len(base_data):
                break
            aid = base_data[addr + OFF_actionID]
            cat = base_data[addr + OFF_actionCategory]
            afi = base_data[addr + OFF_animFrameIndex]
            # Plausible values?
            if aid < 0xC8 and cat < 0xC8 and afi < 0xC8:
                # Could be a player struct
                # Check if spriteOffset is negative (as expected)
                off_x = struct.unpack_from('<h', base_data, addr + OFF_spriteOffsetX)[0]
                if off_x < 0:
                    player_bases.append(addr)
                    print(f"  Brute force candidate: 0x{addr:X} actionID={aid} cat={cat} afi={afi} off_x={off_x}")
                    if len(player_bases) >= 4:
                        break
    
    if not player_bases:
        print("ERROR: Could not find any player struct bases")
        return None
    
    # Extract from first frame
    p1_base = player_bases[0]
    p1_data = extract_anim_frame(base_data, p1_base)
    print(f"\nP1 @ 0x{p1_base:X}:")
    for k, v in p1_data.items():
        print(f"  {k} = {v}")
    
    # For now, just process the first frame
    # TODO: Process deltas.bin to get all frames
    return {
        'player_base': p1_base,
        'first_frame': p1_data,
    }


if __name__ == '__main__':
    # Test with framecap session
    framecap_dir = r'C:\Users\Tortita\Documents\GitHub\kofxi_aw_modding\memorysnapshots\sessions\framecap_20260408_201428'
    
    result = process_all_frames(framecap_dir)
    if result:
        print("\n=== SUCCESS ===")
        print(f"Player base: 0x{result['player_base']:X}")
        print(f"First frame data: {json.dumps(result['first_frame'], indent=2)}")
