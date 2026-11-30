"""Summarize a bounded KOFXI_TA_LIST_TRACE (diagnostic, not acceptance)."""
import argparse
import json
from pathlib import Path


def summarize(events):
    lists = {}
    linked, unlinked = [], []
    headers, invalid, truncated = 0, [], False
    bindings = []
    resolve_returns, resolve_failures = 0, []
    for event in events:
        if event["kind"] == "truncated":
            truncated = True
        elif event["kind"] == "resolve_return":
            resolve_returns += 1
            if event["result"] == 0xFFFFFFFF:
                resolve_failures.append(event)
        elif event["kind"] == "sq_header":
            headers += 1
            if event["words"][3] == 0xFFFFFFFF:
                invalid.append(event)
        elif event["kind"] == "bind_texture":
            ptr = event["header"]
            if ptr & 0xE0000000 == 0xE0000000 or ptr & 0x1C000000 != 0x0C000000:
                bindings.append(dict(event, out_of_range=(event["index"] >= event["count"])
                                     if "count" in event else None))
        elif event["kind"] == "list":
            lists[event["descriptor"]] = event
        elif event["kind"] == "sentinel":
            matches = [item for item in lists.values()
                       if item["list"] <= event["address"] <
                       item["list"] + 4 * len(item["words"])]
            if matches:
                item = max(matches, key=lambda value: value["frame"])
                linked.append(dict(event, descriptor=item["descriptor"],
                                   offset=event["address"] - item["list"]))
            else:
                unlinked.append(event)
    return {"sentinel_count": len(linked) + len(unlinked),
            "linked": linked, "unlinked": unlinked, "sq_headers": headers,
            "invalid_headers": invalid, "truncated": truncated,
            "invalid_bindings": bindings, "resolve_returns": resolve_returns,
            "resolve_failures": resolve_failures}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    args = parser.parse_args()
    with args.trace.open() as stream:
        print(json.dumps(summarize(json.loads(line) for line in stream), indent=2))


if __name__ == "__main__":
    main()
