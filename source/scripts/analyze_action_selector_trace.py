#!/usr/bin/env python3
"""Pair action-selector entries with their candidate results and aggregate them.

An index alone does not identify a selector target: the same index exists in the
21-, 8- and 6-entry tables. This tool pairs every `action_candidate_result`
with the `action_selector_entry` of the same actor, stored index and frame, in
invocation order, and aggregates the winning candidates by player and table.

The trace has no invocation id. To avoid pairing a late result with an old
pending entry, the analyzer enforces:

- at most one pending entry per actor; a second entry without its result is a
  corrupt trace;
- the result must have the same frame and stored index as the pending entry;
- only the single result already in flight when the trace starts may lack an
  entry; it is reported explicitly. Any other result without an entry is an
  error.

Leftover entries at the end (a truncated trace) are reported, never guessed.
"""
import argparse
import json
from collections import defaultdict
from pathlib import Path


def player_map(events_path):
    mapping = {}
    if events_path is None:
        return mapping
    with Path(events_path).open() as stream:
        for line in stream:
            line = line.strip()
            if not line:
                continue
            event = json.loads(line)
            if event.get("kind") == "sample":
                for player in event.get("players", []):
                    mapping[player["object"]] = player["player"]
    return mapping


def analyze(trace_path, events_path=None):
    """Return the pairing report; raise ValueError on an ambiguous/corrupt trace."""
    players = player_map(events_path)
    pending = {}
    seen_entries = set()
    initial_seen = set()
    initial_results = []
    pairs = []

    with Path(trace_path).open() as stream:
        for number, line in enumerate(stream, 1):
            line = line.strip()
            if not line:
                continue
            try:
                event = json.loads(line)
            except ValueError:
                raise ValueError(f"{trace_path}:{number}: linea no parseable")
            kind = event.get("kind")
            actor = event.get("actor")
            if kind == "action_selector_entry":
                if actor in pending:
                    previous = pending[actor]
                    raise ValueError(
                        f"{trace_path}:{number}: entry actor={actor} frame={event.get('frame')} "
                        f"mientras sigue pendiente la entry frame={previous.get('frame')} "
                        f"index={previous.get('stored_index')}; el result se perdio")
                pending[actor] = event
                seen_entries.add(actor)
            elif kind == "action_candidate_result":
                if actor in pending:
                    entry = pending[actor]
                    if entry["frame"] != event.get("frame"):
                        raise ValueError(
                            f"{trace_path}:{number}: result actor={actor} frame={event.get('frame')} "
                            f"no coincide con la entry pendiente frame={entry['frame']}; "
                            "no se atribuye a una invocacion vieja")
                    if entry["stored_index"] != event.get("stored_index"):
                        raise ValueError(
                            f"{trace_path}:{number}: result actor={actor} index={event.get('stored_index')} "
                            f"no coincide con la entry index={entry['stored_index']}")
                    del pending[actor]
                    pairs.append((entry, event))
                elif actor not in seen_entries:
                    if actor in initial_seen:
                        raise ValueError(
                            f"{trace_path}:{number}: segundo result actor={actor} sin entry inicial")
                    initial_seen.add(actor)
                    initial_results.append({
                        "frame": event.get("frame"),
                        "cycles": event.get("cycles"),
                        "actor": actor,
                        "stored_index": event.get("stored_index"),
                        "status": event.get("status"),
                    })
                else:
                    raise ValueError(
                        f"{trace_path}:{number}: result actor={actor} index={event.get('stored_index')} "
                        "sin entry correspondiente")

    aggregate = defaultdict(lambda: defaultdict(lambda: defaultdict(lambda: defaultdict(int))))
    for entry, result in pairs:
        status = result["status"] & 0xFFFF
        if status == 0xFFFF:
            continue
        actor = result["actor"]
        player = players.get(actor, f"0x{actor:08x}")
        table = entry["candidate_table_size"]
        aggregate[player][table][entry["stored_index"]][status] += 1

    leftovers = [
        {
            "frame": entry.get("frame"),
            "cycles": entry.get("cycles"),
            "actor": entry.get("actor"),
            "candidate_table_size": entry.get("candidate_table_size"),
            "stored_index": entry.get("stored_index"),
        }
        for entry in pending.values()
    ]

    return {
        "trace": str(trace_path),
        "pairs": len(pairs),
        "initial_results_without_entry": initial_results,
        "unpaired_entries": leftovers,
        "winning_candidates": {
            str(player): {
                str(table): {
                    str(index): {str(status): count for status, count in sorted(statuses.items())}
                    for index, statuses in sorted(indices.items())
                }
                for table, indices in sorted(tables.items())
            }
            for player, tables in sorted(aggregate.items(), key=lambda item: str(item[0]))
        },
        "limits": [
            "Solo agrega resultados con status distinto de 0xFFFF.",
            "El mapeo actor -> player viene del events.ndjson indicado; sin el, usa la direccion.",
            "Sin invocation id: una entry pendiente cruzada de frame o una segunda entry sin result es error.",
            "No declara equivalencia de IA, CPU, RAM, IRQ ni ciclos.",
        ],
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="action-selector-trace.ndjson")
    parser.add_argument("--events", type=Path, help="events.ndjson para mapear actor -> player")
    parser.add_argument("--out", type=Path, help="escribir el informe JSON")
    args = parser.parse_args()
    try:
        report = analyze(args.trace, args.events)
    except ValueError as error:
        raise SystemExit(f"Error: {error}")
    text = json.dumps(report, indent=2, ensure_ascii=False) + "\n"
    if args.out:
        args.out.write_text(text)
    print(text, end="")


if __name__ == "__main__":
    main()
