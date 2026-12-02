#!/usr/bin/env python3
"""
Analyze anim_log.ndjson to build action → frame index mapping.

Then correlate with Section 10 of the UNI file to extract actual frame data.
This gives us the REAL animations the game uses, not heuristics.
"""
import sys, os, json, struct
from collections import defaultdict, Counter

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'src'))
from pal_uni_parser import UNIFile, parse_frame_table

# =========================================================================
# 1. Parse anim_log.ndjson
# =========================================================================

anim_log_path = r'C:\Users\Tortita\Documents\GitHub\kofxi_aw_modding\memorysnapshots\sessions\anim_20260408_192027\anim_log.ndjson'
with open(anim_log_path) as f:
    anim_frames = [json.loads(line) for line in f]

print(f"Loaded {len(anim_frames)} animation frames")

# Group by action
action_sequences = defaultdict(list)
for fr in anim_frames:
    action_sequences[fr['action']].append(fr)

print(f"\nUnique actions observed: {len(action_sequences)}")
for action_id in sorted(action_sequences.keys()):
    seq = action_sequences[action_id]
    unique_anim_frames = sorted(set(fr['animFrame'] for fr in seq))
    print(f"  Action {action_id:3d}: {len(seq)} game frames, animFrame range={unique_anim_frames[0]}-{unique_anim_frames[-1]} ({len(unique_anim_frames)} unique values)")

# =========================================================================
# 2. Try to find matching UNI file (Oswald = 0x01)
# =========================================================================

# From the analysis markdown, this is Oswald (char 0x01)
# Find his UNI file
fs_dir = r'C:\Users\Tortita\Documents\GitHub\kofxi_aw_modding\fs_extracted'
import glob
pals = sorted(glob.glob(os.path.join(fs_dir, '*_0001.PAL')))
if pals:
    pal_path = pals[0]
    parts = os.path.basename(pal_path).replace('.PAL', '').split('_')
    idx = int(parts[0])
    uni_name = f'{idx+1:04d}_0001.UNI'
    uni_path = os.path.join(fs_dir, uni_name)
    
    if os.path.exists(uni_path):
        print(f"\nLoading UNI file: {uni_path}")
        with open(uni_path, 'rb') as f:
            uni = UNIFile.parse(f.read())
        
        # Parse Section 10
        frames = parse_frame_table(uni.sections[10].data, len(uni.tile_descriptors))
        print(f"Section 10: {len(frames)} frames parsed")
        
        # For each action, fetch the frame data from Section 10
        print(f"\n{'='*80}")
        print(f"ACTION → FRAME DATA MAPPING")
        print(f"{'='*80}")
        
        for action_id in sorted(action_sequences.keys()):
            seq = action_sequences[action_id]
            unique_anim_frames = sorted(set(fr['animFrame'] for fr in seq))
            
            print(f"\nAction {action_id}: {len(seq)} game frames, {len(unique_anim_frames)} unique animFrame indices")
            
            # Sample one frame to get additional data
            sample = seq[0]
            print(f"  spriteOffset: ({sample.get('spriteOffsetX', '?')}, {sample.get('spriteOffsetY', '?')})")
            print(f"  hitboxesActive: 0x{sample.get('hitboxesActive', 0):02X}")
            print(f"  animProperty: ({sample.get('animPropertyA', '?')}, {sample.get('animPropertyB', '?')})")
            
            # Map animFrame indices to Section 10 frame data
            for afi in unique_anim_frames[:10]:  # Show first 10
                if afi < len(frames):
                    fr = frames[afi]
                    print(f"    animFrame[{afi}] → Sec10 frame: dur={fr.frame_type} flags=0x{fr.flags:02X} st={fr.state_type} sprites={len(fr.td_indices)}")
                else:
                    print(f"    animFrame[{afi}] → OUT OF RANGE (Section 10 has {len(frames)} frames)")
        
        # =========================================================================
        # 3. Generate JSON output for viewer integration
        # =========================================================================
        
        output = {
            'character': '0x0001 (Oswald)',
            'source': 'anim_20260408_192027',
            'total_frames_captured': len(anim_frames),
            'actions': {}
        }
        
        for action_id in sorted(action_sequences.keys()):
            seq = action_sequences[action_id]
            unique_anim_frames = sorted(set(fr['animFrame'] for fr in seq))
            sample = seq[0]
            
            action_data = {
                'game_frames': len(seq),
                'animFrame_indices': unique_anim_frames,
                'spriteOffsetX': sample.get('spriteOffsetX'),
                'spriteOffsetY': sample.get('spriteOffsetY'),
                'hitboxesActive': sample.get('hitboxesActive'),
                'animPropertyA': sample.get('animPropertyA'),
                'animPropertyB': sample.get('animPropertyB'),
            }
            
            # Add Section 10 frame details
            s10_frames = []
            for afi in unique_anim_frames:
                if afi < len(frames):
                    fr = frames[afi]
                    s10_frames.append({
                        'animFrameIndex': afi,
                        'duration': fr.frame_type,
                        'flags': fr.flags,
                        'state_type': fr.state_type,
                        'td_indices': fr.td_indices,
                        'hitbox_flags': fr.hitbox_flags,
                    })
            action_data['section10_frames'] = s10_frames
            
            output['actions'][str(action_id)] = action_data
        
        # Save output
        out_path = r'C:\Users\Tortita\Documents\GitHub\kofxi_aw_modding\docs\oswald_anim_mapping.json'
        with open(out_path, 'w') as f:
            json.dump(output, f, indent=2)
        
        print(f"\n{'='*80}")
        print(f"Saved animation mapping to: {out_path}")
        print(f"Total actions: {len(output['actions'])}")
        
    else:
        print(f"\nUNI file not found: {uni_path}")
else:
    print("No PAL file found for Oswald (0x0001)")
