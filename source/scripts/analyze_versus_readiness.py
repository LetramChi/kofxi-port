#!/usr/bin/env python3
"""Summarize versus boot evidence without treating missing diagnostics as success."""
import argparse
import json
from pathlib import Path


def analyze(events):
    result = {"ready": False, "errors": [], "readiness_samples": 0,
              "last_scene": None, "players": {}, "status": "insufficient_evidence"}
    for event in events:
        kind = event.get("kind")
        if kind == "ready":
            result["ready"] = True
            result["ready_frame"] = event["frame"]
        elif kind == "error":
            result["errors"].append(event.get("message", "unspecified error"))
        elif kind == "boot":
            result["last_scene"] = event.get("scene")
        elif kind == "readiness":
            result["readiness_samples"] += 1
            result["last_frame"] = event["frame"]
            result["last_stable"] = event["stable"]
            for player in event["players"]:
                side = player["player"]
                reasons = []
                if not player["order_verified"]:
                    reasons.append("order_not_verified")
                if not player["selected_object"]:
                    reasons.append("selected_actor_absent")
                if player["human"] != 1:
                    reasons.append("human_flag_not_one")
                if player["selected_object"]:
                    if player["selected_char"] != player["expected_char"]:
                        reasons.append("selected_character_differs")
                    if player["selected_action"] != 0:
                        reasons.append("selected_action_not_zero")
                candidates = [actor for actor in event["actors"]
                              if actor["side"] == side
                              and actor["char_id"] == player["expected_char"]]
                result["players"][str(side)] = {
                    "last_observation": player, "unmet_conditions": reasons,
                    "expected_character_candidates": candidates,
                    "investigate_actor_selection": bool(candidates) and
                        (not player["selected_object"] or
                         player["selected_char"] != player["expected_char"]),
                }
    if result["errors"]:
        result["status"] = "error_recorded"
    elif result["ready"]:
        result["status"] = "driver_ready_observed"
    elif result["readiness_samples"]:
        result["status"] = "not_ready_in_observed_trace"
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("events", type=Path, nargs="+")
    args = parser.parse_args()
    reports = []
    for path in args.events:
        with path.open(encoding="utf-8") as stream:
            def events():
                for line_number, line in enumerate(stream, 1):
                    if not line.strip():
                        continue
                    try:
                        event = json.loads(line)
                        if not isinstance(event, dict):
                            raise ValueError("event must be an object")
                        yield event
                    except (ValueError, TypeError) as error:
                        raise ValueError(f"{path}:{line_number}: {error}") from error
            reports.append({"source": str(path), **analyze(events())})
    print(json.dumps(reports, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
