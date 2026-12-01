"""Extract unique samples and other JSON events from a single monitor capture."""

import csv
import json
import sys
from pathlib import Path

SAMPLE_FIELDS = [
    "session", "seq", "ms", "flow_std", "total_std", "actual_flow",
    "temperature", "pressure", "high", "low", "delta", "counter_drop",
    "rtt_ms", "raw",
]


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python tools/export_csv.py serial_capture.txt")

    source = Path(sys.argv[1])
    seen = set()
    samples = []
    events = []

    with source.open(encoding="utf-8", errors="replace") as capture:
        for line in capture:
            start = line.find("{")
            end = line.rfind("}")
            if start < 0 or end < start:
                continue

            try:
                record = json.loads(line[start:end + 1])
            except ValueError:
                continue

            if not isinstance(record, dict):
                continue
            if record.get("event") != "sample":
                events.append(record)
                continue

            session = record.get("session")
            sequence = record.get("seq")
            if not isinstance(session, str) or type(sequence) is not int:
                continue
            key = (session, sequence)
            if key not in seen:
                seen.add(key)
                samples.append(record)

    with Path("gas_samples.csv").open("w", newline="", encoding="utf-8") as output:
        writer = csv.DictWriter(output, SAMPLE_FIELDS, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(samples)

    with Path("gas_events.ndjson").open("w", encoding="utf-8") as output:
        for event in events:
            output.write(json.dumps(event) + "\n")

    print(f"{len(samples)} unique samples, {len(events)} other events")


if __name__ == "__main__":
    main()
